#pragma once
// Included in namespace gpu after upload(). The source is already tone mapped,
// temporally resolved and anti-aliased. No history or motion is passed to MetalFX.
static bool spatialSupported(){
 if(!device)return false;
 static const bool ok=[MTLFXSpatialScalerDescriptor supportsDevice:device];
 return ok;
}
static U spatial(U source,int width,int height){
 static U output=0;
 static id<MTLFXSpatialScaler> scaler;
 static id<MTLFXSpatialScaler> active[flights];
 static int iw,ih,ow,oh;
 if(!spatialSupported())return source;
 if(!output)gen(texs,1,&output);
 Tex&in=texs[source];Tex&out=texs[output];
 if(in.w>=width||in.h>=height||!in.t||in.f!=MTLPixelFormatRGBA8Unorm)return source;
 endPass();
 if(iw!=in.w||ih!=in.h||ow!=width||oh!=height){
  iw=in.w;ih=in.h;ow=width;oh=height;
  auto d=[MTLFXSpatialScalerDescriptor new];
  d.inputWidth=iw;d.inputHeight=ih;d.outputWidth=ow;d.outputHeight=oh;
  d.colorTextureFormat=in.f;d.outputTextureFormat=in.f;
  d.colorProcessingMode=MTLFXSpatialScalerColorProcessingModePerceptual;
  scaler=[d newSpatialScalerWithDevice:device];
  if(out.t)[keep addObject:out.t];
  out=Tex();
  if(scaler){
   auto t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:in.f width:ow height:oh mipmapped:NO];
   t.storageMode=MTLStorageModePrivate;t.usage=scaler.outputTextureUsage|MTLTextureUsageShaderRead;
   out.t=[device newTextureWithDescriptor:t];out.w=ow;out.h=oh;
   out.f=in.f;out.target=GL_TEXTURE_2D;out.texel=4;
   out.mn=out.mg=GL_LINEAR;out.ws=out.wt=GL_CLAMP_TO_EDGE;
  }
 }
 if(!scaler||!out.t||(in.t.usage&scaler.colorTextureUsage)!=scaler.colorTextureUsage)return source;
 // Retain the previous scaler through GPU retirement when resizing the window.
 active[serial%flights]=scaler;
 op(Spatial,{ptr(scaler),ptr(in.t),ptr(out.t)});
 return output;
}
