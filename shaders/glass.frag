// Soft copy of the developed picture for frosted panels. The first pass
// averages every source pixel into an eighth-size image, so grass and foam
// behind the glass cannot sparkle. Two Gaussian passes follow.
in vec2 uv;out vec4 color;
uniform sampler2D veilTex;
uniform vec4 veil; // step in uv, zero for the first pass
void main(){
 vec3 c=vec3(0.);
 if(veil.x+veil.y==0.){
  vec2 cell=1./veil.zw;
  for(int j=0;j<4;j++)for(int i=0;i<4;i++)c+=textureLod(veilTex,uv+(vec2(i,j)-1.5)*.25*cell,0.).rgb;
  color=vec4(c/16.,1.);return;
 }
 c=textureLod(veilTex,uv,0.).rgb*.1964826;
 c+=(textureLod(veilTex,uv+veil.xy*1.4117647,0.).rgb+textureLod(veilTex,uv-veil.xy*1.4117647,0.).rgb)*.2969069;
 c+=(textureLod(veilTex,uv+veil.xy*3.2941176,0.).rgb+textureLod(veilTex,uv-veil.xy*3.2941176,0.).rgb)*.0944704;
 c+=(textureLod(veilTex,uv+veil.xy*5.1764706,0.).rgb+textureLod(veilTex,uv-veil.xy*5.1764706,0.).rgb)*.0103814;
 color=vec4(c,1.);
}
