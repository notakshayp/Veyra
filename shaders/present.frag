// Upscale the developed frame to the window with a Catmull-Rom filter,
// which stays sharp where bilinear goes soft, then add fine sensor grain.
uniform sampler2D ldrTex;uniform float denoise;uniform float upscaled;
in vec2 uv;
out vec4 color;
vec3 reconstruct(vec2 p,out vec3 n0,out vec3 n1,out vec3 n2,out vec3 n3){
 vec2 size=vec2(textureSize(ldrTex,0));
 vec2 pos=p*size,c=floor(pos-.5)+.5,f=pos-c;
 vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f);
 vec2 w12=w1+w2,o12=w2/w12;
 vec2 t0=(c-1.)/size,t3=(c+2.)/size,t12=(c+o12)/size;
 n0=textureLod(ldrTex,vec2(t0.x,t12.y),0.).rgb;
 n1=textureLod(ldrTex,vec2(t3.x,t12.y),0.).rgb;
 n2=textureLod(ldrTex,vec2(t12.x,t0.y),0.).rgb;
 n3=textureLod(ldrTex,vec2(t12.x,t3.y),0.).rgb;
 vec3 r=n2*(w12.x*w0.y)+n0*(w0.x*w12.y)+textureLod(ldrTex,t12,0.).rgb*(w12.x*w12.y)
       +n1*(w3.x*w12.y)+n3*(w12.x*w3.y);
 return r/(w12.x*w0.y+w0.x*w12.y+w12.x*w12.y+w3.x*w12.y+w12.x*w3.y);
}
vec3 catmull(vec2 p){vec3 a,b,c,d;return reconstruct(p,a,b,c,d);}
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
uniform vec4 fuzz; // x: how badly the signal is holding, 0 to 1. y: static and blocks, z: grain, w: sharpness
// A camera worn on the chest, sending a clean 4K picture. Read sharply, given
// back its edges without halos, and once in a while the link drops a slice.
vec3 worn_(vec2 p){
 float bad=fuzz.x,rough=fuzz.y,tick=floor(time*30.),hit=0.;vec2 q=p;
 // The normal bodycam signal loses a little detail at the edges. Leave
 // the sight stable and reserve full slice displacement for custom looks.
 float rim=smoothstep(.12,.51,length((p-.5)*vec2(aspect,1.)));
 float slip=rough>.01?1.:.16*rim;
 if(bad>.01){float band=floor(p.y*34.+rnd(vec2(tick,3.))*6.);hit=step(1.-bad*.34,rnd(vec2(band,tick)));q.x+=slip*hit*(rnd(vec2(band+9.,tick))-.5)*(.010+.050*bad);
  if(rough>.01){vec2 cell=floor(p*vec2(40.,22.));if(rnd(cell+tick*1.31)<bad*bad*.30*rough)q+=(vec2(rnd(cell+tick),rnd(cell-tick))-.5)*.07;}}
 // Balanced already reads four neighbours for reconstruction. Reuse
 // them for sharpening instead of sampling the frame a second time.
 bool reuse=quality>.5&&quality<1.5&&upscaled<.5;
 vec3 a,b,c,d,m;
 if(reuse)m=max(reconstruct(q,a,b,c,d),0.);
 else m=upscaled>.5||quality<.5?grab(q):max(catmull(q),0.);
 if(fuzz.w>.01){
  if(!reuse){
   vec2 e=1./vec2(textureSize(ldrTex,0));
   a=grab(q+vec2(e.x,0.));b=grab(q-vec2(e.x,0.));
   c=grab(q+vec2(0.,e.y));d=grab(q-vec2(0.,e.y));
  }
  vec3 lo=min(m,min(min(a,b),min(c,d))),hi=max(m,max(max(a,b),max(c,d))),amt=sqrt(clamp(min(lo,1.-hi)/max(hi,.001),0.,1.))*min(.225,(reuse?.125:.185)*fuzz.w);
  vec3 s_=(m-(a+b+c+d)*amt)/(1.-4.*amt),room=(hi-lo)*.10*fuzz.w;m=clamp(s_,lo-room,hi+room);}
 if(hit*slip>0.){vec2 split=vec2(slip*(.0015+.005*bad),0.);m.r=grab(q+split).r;m.b=grab(q-split).b;}
 vec3 yiq=toYIQ*m;float Y=yiq.x;vec2 C=yiq.yz;
 if(rough>.01){ // too few bits: detail inside each small block gives way to its middle
  vec2 bs=16.*vec2(fwidth(p.x),fwidth(p.y)),mid_=(floor(p/bs)+.5)*bs;vec3 whole=toYIQ*grab(mid_);float coarse=(1.-smoothstep(.02,.10,abs(whole.x-Y)))*min(.9,.30*rough);Y=mix(Y,whole.x,coarse);C=mix(C,whole.yz,coarse);
  float snow=rnd(floor(gl_FragCoord.xy/vec2(3.4,1.7))+tick*vec2(71.,13.)),veil=min(.9,rough*bad*(.10+.55*hit));Y=mix(Y,snow,veil);C*=1.-veil;}
 float dark=1.-smoothstep(.03,.45,Y),n=rnd(gl_FragCoord.xy+tick*vec2(17.,31.))+rnd(gl_FragCoord.xy-tick*vec2(13.,7.)+91.)-1.;
 // Add a little luminance grain at sensor resolution. During a brief
 // link disturbance the same noise rises in narrow rows, never full white.
 float grainGain=fuzz.z*fuzz.z*(1.+.8*fuzz.z);
 Y+=n*(.0065+.012*dark)*grainGain;
 if(bad>.01&&rough<=.01){
  float row=rnd(vec2(floor(gl_FragCoord.y*.5),tick));
  Y+=n*bad*(.025+.17*smoothstep(.83,1.,row))*rim*fuzz.z;
 }
 return toRGB*vec3(Y,C);
}
void main(){
 if(grade==10.){color=vec4(clamp(worn_(uv),0.,1.),1.);return;}
 if(grade==7.){color=vec4(clamp(tape(uv),0.,1.),1.);return;}
 ivec2 size=textureSize(ldrTex,0),at=ivec2(gl_FragCoord.xy);
 vec2 e=1./vec2(size);
 // The cubic filter already reads the four outer taps. Use them again
 // for the edge estimate, saving four texture reads per output pixel.
 vec3 n0,n1,n2,n3,c;
 if(upscaled>.5){
  // MetalFX already reconstructed at the output resolution. Avoid a second
  // cubic and edge enhancement. Keep the optional flat-area noise filter.
  c=texelFetch(ldrTex,at,0).rgb;
  n0=n1=n2=n3=c;
  if(denoise>.5){
   n0=grab(uv+vec2(e.x,0));n1=grab(uv-vec2(e.x,0));
   n2=grab(uv+vec2(0,e.y));n3=grab(uv-vec2(0,e.y));
  }
 }else if(denoise>.5){
  c=max(reconstruct(uv,n0,n1,n2,n3),0.);
 }else{
  c=abs(fwidth(uv.x)*float(size.x)-1.)<.002?texelFetch(ldrTex,at,0).rgb:max(catmull(uv),0.);
  n0=textureLod(ldrTex,uv+vec2(e.x,0),0.).rgb;n1=textureLod(ldrTex,uv-vec2(e.x,0),0.).rgb;
  n2=textureLod(ldrTex,uv+vec2(0,e.y),0.).rgb;n3=textureLod(ldrTex,uv-vec2(0,e.y),0.).rgb;
 }
 vec3 lo=min(c,min(min(n0,n1),min(n2,n3))),hi=max(c,max(max(n0,n1),max(n2,n3)));
 vec3 amt=sqrt(clamp(min(lo,1.-hi)/max(hi,.001),0.,1.))*.185;
 // Reuse the reconstruction taps. A one-pixel excursion surrounded
 // by similar colours is noise. Keep continuous edges and weapon sights.
 vec3 around=(n0+n1+n2+n3)*.25;
 if(denoise>.5){
  vec3 delta=abs(n0-n1)+abs(n2-n3);
  float edge=smoothstep(.034,.17,dot(delta,vec3(.25,.5,.25)));
  float quiet=1.-smoothstep(.045,.19,dot(hi-lo,vec3(.25,.5,.25)));
  c=mix(c,around,quiet*(.27-.25*edge));
  amt*=mix(.12,.53,edge);
 }
 // Reduce ringing on high-contrast foliage using existing neighbour taps.
 if(upscaled<.5){
  amt*=1.-.45*smoothstep(.12,.46,dot(hi-lo,vec3(.25,.5,.25)));
  c=clamp((c-4.*around*amt)/(1.-4.*amt),lo,hi);
 }
 float l=dot(c,vec3(.2126,.7152,.0722));
 // Temporal grain, stronger in the shadows as on a real sensor. It also
 // dithers the 8-bit output so skies never band.
 vec2 seed=gl_FragCoord.xy+fract(time*7.31)*vec2(97.13,31.71);
 float n=rnd(seed)+rnd(seed+vec2(.37,17.1))-1.;
 float strength=grade==2.?.03:grade==5.?.022:grade==6.?.016:grade==9.?.013:.002;
 if(grade==9.&&l<=.0005&&abs(uv.y-.5)>.5*aspect/2.39-.002){color=vec4(0.,0.,0.,1.);return;}
 // Film grain has a size of its own and shows most in the middle tones.
 if(grade==8.){vec2 k=gl_FragCoord.xy/1.6+floor(fract(time*3.7)*64.)*vec2(17.,29.),i=floor(k),f=fract(k);f=f*f*(3.-2.*f);
  float a=mix(mix(rnd(i),rnd(i+vec2(1.,0.)),f.x),mix(rnd(i+vec2(0.,1.)),rnd(i+1.),f.x),f.y)-.5;c+=(a*.052+n*.008)*(4.*l*(1.-l)*.8+.2);strength=0.;}
 if(grade==0.&&denoise>.5)strength=.0016;
 c+=n*strength*(.45+.55*(1.-l));
 color=vec4(clamp(c,0.,1.),1.);
}
