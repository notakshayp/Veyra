in vec2 uv;in vec4 tint;out vec4 color;
void main(){float r=dot(uv,uv);if(r>1.)discard;float a=tint.a*(1.-r)*(1.-r*.4);color=vec4(tint.rgb,a);}
