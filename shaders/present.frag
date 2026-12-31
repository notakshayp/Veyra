// Upscale the developed frame to the window with a Catmull-Rom filter,
// which stays sharp where bilinear goes soft, then add fine sensor grain.
uniform sampler2D ldrTex;
in vec2 uv;
out vec4 color;
vec3 catmull(vec2 p){
 vec2 size=vec2(textureSize(ldrTex,0));
 vec2 pos=p*size,c=floor(pos-.5)+.5,f=pos-c;
 vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f);
 vec2 w12=w1+w2,o12=w2/w12;
 vec2 t0=(c-1.)/size,t3=(c+2.)/size,t12=(c+o12)/size;
 vec3 r=textureLod(ldrTex,vec2(t12.x,t0.y),0.).rgb*(w12.x*w0.y)
       +textureLod(ldrTex,vec2(t0.x,t12.y),0.).rgb*(w0.x*w12.y)
       +textureLod(ldrTex,t12,0.).rgb*(w12.x*w12.y)
       +textureLod(ldrTex,vec2(t3.x,t12.y),0.).rgb*(w3.x*w12.y)
       +textureLod(ldrTex,vec2(t12.x,t3.y),0.).rgb*(w12.x*w3.y);
 return r/(w12.x*w0.y+w0.x*w12.y+w12.x*w12.y+w3.x*w12.y+w12.x*w3.y);
}
// Camcorder. The picture goes through what a tape machine does to it: fine
// brightness but smeared, late colour, hard edge halos, a little wobble from
// line to line, tape noise that lives in the shadows. No text, no frame.
const mat3 toYIQ=mat3(.299,.596,.211,.587,-.274,-.523,.114,-.322,.312);
const mat3 toRGB=mat3(1.,1.,1.,.956,-.272,-1.106,.621,-.647,1.703);
vec3 grab(vec2 p){return textureLod(ldrTex,clamp(p,.0005,.9995),0.).rgb;}
float wave(float y,float t){return sin(y*7.1+t*1.7)*.45+sin(y*23.7-t*3.1)*.3+sin(y*61.+t*7.7)*.25;}
vec3 tape(vec2 p){
 const float lines=480.;
 float row=floor(p.y*lines),tick=floor(time*30.),jit=rnd(vec2(row,tick))-.5;
 vec2 q=vec2(p.x,mix(p.y,(row+.5)/lines,.55));
 q.x+=.00055*wave(p.y,time)+.00050*jit;
 // Now and then a crease in the tape drifts up the picture.
 float when=fract(time/23.+.37),crease=when<.16?exp(-sq((p.y-when/.16*1.2+.1)*26.)):0.;
 q.x+=crease*(.0045*sin(p.y*190.+time*31.)+.006*jit);
 // The heads change over at the very bottom of the frame.
 float swap=smoothstep(.016,.004,p.y);
 q.x+=swap*(.020+.012*sin(time*13.)+.03*jit);
 float px=1./760.,Y=0.,wide=0.;
 const float k[5]=float[5](.09,.24,.34,.24,.09);
 for(int i=0;i<5;i++)Y+=k[i]*(toYIQ*grab(q+vec2(float(i-2)*px,0.))).x;
 for(int i=0;i<4;i++)wide+=.25*(toYIQ*grab(q+vec2((float(i)-1.5)*px*3.4,0.))).x;
 Y+=(Y-wide)*.95;
 vec2 C=vec2(0.);float w=0.;
 for(int i=0;i<7;i++){float f=float(i)/6.;C+=(1.-.6*f)*(toYIQ*grab(q+vec2(.0035-f*.0165,(i&1)==0?1./lines:-1./lines))).yz;w+=1.-.6*f;}
 C/=w;
 // Shadows are lifted and noisy, highlights clip early and bloom sideways.
 Y=.052+.965*Y;Y=mix(Y,1.-exp(-Y*2.6),.16)+.10*smoothstep(.72,1.,wide);
 float dark=1.-smoothstep(.05,.75,Y);
 float grit=rnd(vec2(floor(p.x*430.)+tick*17.,row+tick*5.))-.5,fine=rnd(gl_FragCoord.xy+tick*vec2(3.7,9.1))-.5;
 Y+=grit*(.035+.060*dark)+fine*.022;
 // Dropouts: short bright scratches along a line.
 float cell=p.x*17.+rnd(vec2(row,tick*1.3))*9.,drop=step(.99991-.003*crease,rnd(vec2(floor(cell)+tick,row*1.7+tick*3.)));
 Y+=drop*.38*smoothstep(0.,.05,fract(cell))*exp(-fract(cell)*5.);
 vec2 blotch=vec2(rnd(vec2(floor(p.x*70.)+tick*3.,floor(row*.25)+tick)),rnd(vec2(floor(p.x*70.)-tick*7.,floor(row*.25)+tick*2.)))-.5;
 C=C*.90+blotch*(.018+.035*dark)+vec2(.006,-.010);
 vec3 c=toRGB*vec3(Y,C);
 c*=1.-.045*(.5+.5*cos(6.2831853*p.y*lines));
 c*=mix(vec3(1.03,1.,.95),vec3(.95,1.,1.04),dark);
 vec2 v=p-.5;return c*(1.-.42*dot(v,v));
}
uniform vec4 fuzz; // x: how badly the signal is holding, 0 to 1. y: how much is moving, which the encoder cannot keep up with
// A camera worn on the chest: a small sensor pushed too far, sharpened too hard,
// squeezed into too few bits, and a link that drops when something is wrong.
vec3 worn_(vec2 p){
 float bad=fuzz.x,haste=fuzz.y;
 float tick=floor(time*30.),band=floor(p.y*22.+rnd(vec2(tick,3.))*4.),hit=step(1.-bad*.55,rnd(vec2(band,tick)));vec2 q=p;
 q.x+=hit*(rnd(vec2(band+9.,tick))-.5)*(.012+.085*bad);
 vec2 cell=floor(p*vec2(40.,22.));if(rnd(cell+tick*1.31)<bad*bad*.30)q+=(vec2(rnd(cell+tick),rnd(cell-tick))-.5)*.07;
 vec2 e=1./vec2(textureSize(ldrTex,0));
 vec3 m=grab(q),a=grab(q+vec2(e.x,0.)),b=grab(q-vec2(e.x,0.)),c=grab(q+vec2(0.,e.y)),d=grab(q-vec2(0.,e.y));
 float Y=(toYIQ*m).x,around=.25*(toYIQ*(a+b+c+d)).x;Y+=clamp((Y-around)*(1.35-1.25*min(1.,length((p-.5)*vec2(1.5,1.3))))*min(1.4,fuzz.z),-.12,.12);
 vec2 C=.25*(toYIQ*(grab(q+e*vec2(2.6,1.4))+grab(q+e*vec2(-2.6,1.4))+grab(q+e*vec2(2.6,-1.4))+grab(q+e*vec2(-2.6,-1.4)))).yz;
 // Too few bits: while things move, detail inside each small block gives way to its middle.
 vec2 bs=vec2(16.,16.)/vec2(max(1.,1./max(fwidth(p.x),1e-6)),max(1.,1./max(fwidth(p.y),1e-6))),mid_=(floor(p/bs)+.5)*bs;vec3 whole=toYIQ*grab(mid_);
 float flat_=1.-smoothstep(.02,.10,abs(whole.x-Y)),coarse=flat_*(.12+.55*haste)*min(1.5,fuzz.z);Y=mix(Y,whole.x,coarse);C=mix(C,whole.yz,coarse);
 float dark=1.-smoothstep(.04,.52,Y);vec2 at=floor(gl_FragCoord.xy*.5),at2=floor(gl_FragCoord.xy*.5+.5);
 float n=(rnd(at+tick*vec2(17.,31.))+rnd(at2-tick*vec2(13.,7.)+91.)-1.)*.82,slow=rnd(floor(gl_FragCoord.xy/15.)+tick*vec2(3.,7.))-.5;
 Y+=(n*(.026+.075*dark)+slow*(.006+.018*dark))*fuzz.z;
 C+=(vec2(rnd(floor(gl_FragCoord.xy/7.)+tick*5.),rnd(floor(gl_FragCoord.xy/7.)-tick*9.))-.5)*(.010+.040*dark)*fuzz.z;
 float snow=rnd(floor(gl_FragCoord.xy/vec2(3.4,1.7))+tick*vec2(71.,13.)),veil=bad*(.10+.55*hit);
 Y=mix(Y,snow,veil);C*=1.-veil;Y+=bad*.05*sin(p.y*9.-time*14.);
 return toRGB*vec3(Y,C);
}
void main(){
 if(grade==10.){color=vec4(clamp(worn_(uv),0.,1.),1.);return;}
 if(grade==7.){color=vec4(clamp(tape(uv),0.,1.),1.);return;}
 ivec2 size=textureSize(ldrTex,0),at=ivec2(gl_FragCoord.xy);
 vec2 e=1./vec2(size);
 // At matching sizes one fetch is exact.
 vec3 c=abs(fwidth(uv.x)*float(size.x)-1.)<.002?texelFetch(ldrTex,at,0).rgb:max(catmull(uv),0.);
 // Restore the acutance a lens and sensor would keep. Limited by local
 // contrast, so edges never ring.
 vec3 n0=textureLod(ldrTex,uv+vec2(e.x,0),0.).rgb,n1=textureLod(ldrTex,uv-vec2(e.x,0),0.).rgb,n2=textureLod(ldrTex,uv+vec2(0,e.y),0.).rgb,n3=textureLod(ldrTex,uv-vec2(0,e.y),0.).rgb;
 vec3 lo=min(c,min(min(n0,n1),min(n2,n3))),hi=max(c,max(max(n0,n1),max(n2,n3)));
 vec3 amt=sqrt(clamp(min(lo,1.-hi)/max(hi,.001),0.,1.))*.185;
 c=clamp((c-(n0+n1+n2+n3)*amt)/(1.-4.*amt),lo,hi);
 float l=dot(c,vec3(.2126,.7152,.0722));
 // Temporal grain, stronger in the shadows as on a real sensor. It also
 // dithers the 8-bit output so skies never band.
 vec2 seed=gl_FragCoord.xy+fract(time*7.31)*vec2(97.13,31.71);
 float n=rnd(seed)+rnd(seed+vec2(.37,17.1))-1.;
 float strength=grade==2.?.03:grade==5.?.022:grade==6.?.016:grade==9.?.013:.0035;
 if(grade==9.&&l<=.0005&&abs(uv.y-.5)>.5*aspect/2.39-.002){color=vec4(0.,0.,0.,1.);return;}
 // Film grain has a size of its own and shows most in the middle tones.
 if(grade==8.){vec2 k=gl_FragCoord.xy/1.6+floor(fract(time*3.7)*64.)*vec2(17.,29.),i=floor(k),f=fract(k);f=f*f*(3.-2.*f);
  float a=mix(mix(rnd(i),rnd(i+vec2(1.,0.)),f.x),mix(rnd(i+vec2(0.,1.)),rnd(i+1.),f.x),f.y)-.5;c+=(a*.052+n*.008)*(4.*l*(1.-l)*.8+.2);strength=0.;}
 c+=n*strength*(.45+.55*(1.-l));
 color=vec4(clamp(c,0.,1.),1.);
}
