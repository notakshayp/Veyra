// Photo mode lens. Pass one stores each pixel's circle of confusion beside
// its colour. Pass two gathers a golden-angle disc and lets each sample
// spread only as far as its own circle, so sharp edges never smear outward.
in vec2 uv;out vec4 color;
uniform sampler2D photoTex,softTex;
uniform vec4 optic;   // focus metres, focal metres, f-number, stage
uniform vec4 dial;    // samples, largest radius in pixels, spiral phase
uniform vec4 shake;   // sub-pixel offset the depth was drawn with
void main(){
 vec2 px=1./vec2(textureSize(photoTex,0));
 if(optic.w<.5){
  vec2 res=1./vec2(pixelX,pixelY);
  float z=texelFetch(depthTex,clamp(ivec2((uv+shake.xy*.5)*res),ivec2(0),ivec2(res)-1),0).r;
  float dist=.150001/max(1.000015-(2.*z-1.),1e-7),s=max(optic.x,optic.y*1.5);
  // Thin lens: aperture diameter times the magnification of the miss,
  // measured on a full-frame sensor 24 mm high.
  float c=optic.y/optic.z*optic.y*(dist-s)/(dist*(s-optic.y));
  color=vec4(min(textureLod(photoTex,uv,0.).rgb,vec3(48.)),clamp(.5*c/.024/px.y,-dial.y,dial.y));
  return;
 }
 if(optic.w>1.5){
  // Live view: the disc is gathered at half size, sharp parts stay full size.
  vec4 crisp=textureLod(photoTex,uv,0.),wide=textureLod(softTex,uv,0.);
  color=vec4(mix(crisp.rgb,wide.rgb,smoothstep(.7,2.4,max(abs(crisp.a),wide.a))),1.);
  return;
 }
 vec4 mid=textureLod(photoTex,uv,0.);
 // The disc is as wide as this pixel's own blur, or that of something
 // nearer whose blur reaches over it.
 float own=abs(mid.a),reach=own;
 for(int i=0;i<16;i++){
  float far=dial.y*(i<8?.42:.85),angle=float(i)*.785398+(i<8?0.:.39);
  float a=textureLod(photoTex,uv+vec2(cos(angle),sin(angle))*far*px,0.).a;
  if(a<0.&&-a>far*.8)reach=max(reach,-a);
 }
 if(reach<.6){color=vec4(mid.rgb,0.);return;}
 float count=dial.x,edge=.35+.7*reach/sqrt(count),total=1.,spread=0.;vec3 sum=mid.rgb;
 for(float i=.5;i<count;i++){
  float r=reach*sqrt(i/count),spin=i*2.39996323+dial.z;
  vec4 s=textureLod(photoTex,uv+vec2(cos(spin),sin(spin))*r*px,0.);
  float size=abs(s.a);
  if(s.a>mid.a)size=min(size,own*2.);
  float m=smoothstep(r-edge,r+edge,size);
  sum+=mix(sum/total,s.rgb,m);spread+=m*size;total+=1.;
 }
 color=vec4(sum/total,spread/total);
}
