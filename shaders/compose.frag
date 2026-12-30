// The geometry pass stores what share of each pixel's light came straight
// from the sun. Occlusion darkens only the sky's share and the contact
// shadow only the sun's, so sunlit surfaces never turn sooty.
uniform vec4 geo;uniform sampler2D rawTex,occTex;uniform usampler2D noteTex;
in vec2 uv;out vec4 color;
void main(){
 ivec2 p=ivec2(gl_FragCoord.xy);
 vec4 raw=texelFetch(rawTex,p,0);
 float z=.150001/max(1.000015-(2.*texelFetch(depthTex,p,0).r-1.),1e-7);
 vec2 size=vec2(textureSize(occTex,0)),q=uv*size-.5,f=fract(q);ivec2 b=ivec2(floor(q)),hi=ivec2(size)-1;
 vec3 sum=vec3(0.);
 // Half of the sixteen neighbours now, the other half next frame.
 int turn=(p.x+p.y+int(frameId))&1;
 for(int k=0;k<8;k++){
  int i=(k&3)-1,j=(k>>2)*2-1+((i+turn)&1);
  vec4 o=texelFetch(occTex,clamp(b+ivec2(i,j),ivec2(0),hi),0);
  vec2 d=vec2(i,j)-f;
  float w=exp(-dot(d,d)*.7)/(.012+abs(o.b-z)/max(z,.1));
  sum+=vec3(o.rg*w,w);
 }
 vec2 occ=z>415.?vec2(1.):sum.xy/max(sum.z,1e-5);
 vec2 xy=2.*uv-1.-geo.xy;
 vec3 ray=front+lens*(side*xy.x*aspect+up*xy.y);
 uvec4 k=texelFetch(noteTex,p,0);
 if((k.w&1u)==1u){ // a leaf, a trunk or a stone, still waiting for its light
  vec3 n=unfoldN(vec2(k.x&255u,k.x>>8)/255.),at=eye+ray*z;float film=float(k.z>>6&255u)/255.*.5;
  shadowTaps=z>64.?3:5;shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
  raw.rgb=shade(raw.rgb,n,at,raw.a,float(k.y&63u)/63.,float(k.y>>6&31u)/31.*.5,float(k.y>>11)/31.*.62,float(k.z&63u)/63.)+ambient()*film;raw.a=sunShare;
 }
 float share=clamp(raw.a,0.,1.);
 float ao=occ.x;
 vec3 lit=raw.rgb*mix(ao,occ.y*mix(1.,ao,.22),share);
 color=vec4(valleyAir(lit,normalize(ray),z*length(ray)),1.);
}
