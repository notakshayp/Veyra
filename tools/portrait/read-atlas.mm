// Offline extraction of mip zero from the horde's 2048-square ASTC 4x4 albedo maps.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cstring>

static constexpr NSUInteger size = 2048;

static bool unpack(NSString *path, id<MTLCommandQueue> queue, id<MTLComputePipelineState> pipeline) {
    NSData *src = [NSData dataWithContentsOfFile:path];
    if (src.length < 16 + size * size) return false;
    const auto *h = static_cast<const uint32_t *>(src.bytes);
    if (std::memcmp(h, "PIC1", 4) || h[1] != size || h[2] != size || !h[3]) return false;
    auto desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatASTC_4x4_LDR
                                                                  width:size height:size mipmapped:NO];
    desc.usage = MTLTextureUsageShaderRead;
    auto texture = [queue.device newTextureWithDescriptor:desc];
    auto dst = [queue.device newBufferWithLength:size * size * 4 options:MTLResourceStorageModeShared];
    if (!texture || !dst) return false;
    [texture replaceRegion:MTLRegionMake2D(0, 0, size, size) mipmapLevel:0
                 withBytes:h + 4 bytesPerRow:size * 4];
    auto cmd = [queue commandBuffer];
    auto enc = [cmd computeCommandEncoder];
    if (!enc) return false;
    [enc setComputePipelineState:pipeline];
    [enc setTexture:texture atIndex:0];
    [enc setBuffer:dst offset:0 atIndex:0];
    [enc dispatchThreads:MTLSizeMake(size, size, 1) threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
    [enc endEncoding];
    [cmd commit];
    [cmd waitUntilCompleted];
    if (cmd.status != MTLCommandBufferStatusCompleted) return false;
    auto output = [path.lastPathComponent stringByAppendingString:@".bin"];
    return [[NSData dataWithBytes:dst.contents length:dst.length] writeToFile:output atomically:YES];
}

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc < 2) return 1;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        auto queue = [device newCommandQueue];
        if (!queue) return 2;
        NSString *source = @"#include <metal_stdlib>\n"
            "using namespace metal;\n"
            "kernel void readMap(texture2d<float, access::read> s [[texture(0)]],\n"
            "                    device uchar4 *out [[buffer(0)]], uint2 p [[thread_position_in_grid]]) {\n"
            "    out[p.y * s.get_width() + p.x] = uchar4(s.read(p) * 255.0f + .5f);\n"
            "}";
        NSError *error = nil;
        auto lib = [device newLibraryWithSource:source options:nil error:&error];
        auto fn = [lib newFunctionWithName:@"readMap"];
        if (!fn) { NSLog(@"Missing kernel %@", error); return 2; }
        auto pipeline = [device newComputePipelineStateWithFunction:fn error:&error];
        if (!pipeline) { NSLog(@"Pipeline failed %@", error); return 2; }
        for (int i = 1; i < argc; ++i) {
            @autoreleasepool {
                if (!unpack(@(argv[i]), queue, pipeline)) {
                    NSLog(@"Cannot unpack %s", argv[i]);
                    return 3;
                }
            }
        }
    }
    return 0;
}
