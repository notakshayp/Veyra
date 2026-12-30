// Compile build/veyra.metal with the system compiler and list its errors.
#import <Metal/Metal.h>
int main(int c,char**v){@autoreleasepool{
 NSString*s=[NSString stringWithContentsOfFile:@(v[1]) encoding:NSUTF8StringEncoding error:nil];
 NSError*e=nil;auto d=MTLCreateSystemDefaultDevice();auto o=[MTLCompileOptions new];o.languageVersion=MTLLanguageVersion3_0;
 NSDate*t=[NSDate date];auto l=[d newLibraryWithSource:s options:o error:&e];
 if(e)fprintf(stderr,"%s\n",e.localizedDescription.UTF8String);
 printf("%s, %lu functions, %.2f s\n",l?"compiled":"FAILED",(unsigned long)l.functionNames.count,-t.timeIntervalSinceNow);return l?0:1;}}
