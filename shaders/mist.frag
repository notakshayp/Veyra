// Lay the half-size light over the picture. Its sixteen depths sit in a square
// of four by four, so the whole square is averaged, leaving out what belongs
// to something much nearer or further than this pixel. That keeps beams smooth
// and the edges of rocks clean.
uniform sampler2D haze,behind;uniform float arrival;
in vec2 uv;out vec4 color;
float metres(vec2 p){return .150001/max(1.000015-(2.*textureLod(behind,p,0.).r-1.),1e-7);}
void main(){
 vec2 size=vec2(textureSize(haze,0)),q=uv*size-.5,f=fract(q);ivec2 b=ivec2(floor(q)),hi=ivec2(size)-1;float z=metres(uv);
 vec4 sum=vec4(0.);float all=0.;
 for(int j=-2;j<4;j++)for(int i=-2;i<4;i++){
  vec2 d=abs(vec2(i,j)-f);vec2 t=clamp(2.5-d,0.,1.);float w=t.x*t.y;if(w<=0.)continue; // a box four texels wide, sliding smoothly
  ivec2 at=clamp(b+ivec2(i,j),ivec2(0),hi);float zi=metres((vec2(at)+.5)/size);
  w*=.0015+1./(1.+sq(abs(zi-z)/(.10*z+.25))*4.);sum+=w*texelFetch(haze,at,0);all+=w;}
 color=sum/max(all,1e-5);
}
