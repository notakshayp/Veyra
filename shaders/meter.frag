// The only output fragment is the meter reading for this frame.
// Keeping the previous reading in a separate attachment avoids GPU readback.
uniform sampler2D exposureTex;
uniform float meterSeconds,approach,arrival,strain; // strain: a small sensor, slow to answer and with little room
out vec4 reading;
void main(){
 float logs=0.,weights=0.;
 for(int row=0;row<8;++row){
  for(int col=0;col<12;++col){
   // Stable stratification avoids flicker from grain, wave crests and stars.
   vec2 cell=vec2(col,row);
   vec2 p=(cell+.5+.41*(vec2(rnd(cell+13.),rnd(cell+60.))-.5))/vec2(12.,8.);
   vec2 d=(p-vec2(.5,.456))*vec2(2.1,2.33);
   float w=.19+exp(-1.63*dot(d,d));
   vec3 rgb=textureLod(sceneTex,p,0.).rgb;
   float y=dot(rgb,vec3(.2126,.7152,.0722));
   // A solar disk or the black interior of a nearby boulder should not set exposure.
   if(y>=0. && y<65504.){
    logs+=w*log2(clamp(y,mix(.004,.0002,approach),1.28));
    weights+=w;
   }
  }
 }
 float meanEV=logs/max(weights,.001);
 float day=daylight();
 // Partial compensation retains the contrast between open heath and woods.
 // Night has its own much dimmer key so the moon never looks like a second sun.
 float forestShade=smoothstep(2.8,5.2,-meanEV)*(1.-approach);
 float targetDay=clamp(.042+(.48+.065*forestShade)*(log2(.154)-meanEV),-.63,1.26);
 // Adapt to the unlit bank without blowing out the nearby torch beam.
 float targetNight=clamp(.50+.34*(log2(.012)-meanEV),-.26,.96);
 // Under rock the eye opens much further, but never far enough to turn a
 // dark place into a bright one.
 targetDay=mix(targetDay,clamp(.10+.72*(log2(.19)-meanEV),-.4,4.8),approach);
 targetNight=mix(targetNight,clamp(.40+.40*(log2(.010)-meanEV),-1.7,1.5),approach);
 float target=mix(targetNight,targetDay,day)-.13*foggy;
 target+=strain*day*clamp(.34*(log2(.150)-meanEV),-.75,.95);
 vec4 last=texelFetch(exposureTex,ivec2(0),0);
 // A view of the sun beyond the mouth must not cancel the advance
 // warning from the light volume. Bound the lead to one stop in daylight.
 target+=day*(approach-underRock)*(1.-smoothstep(.3,1.4,target));
 // A fast initial response in either direction with a slower tail.
 // Keep the outdoor response unchanged. The previous iris position
 // keeps the exit response fast even after the eye clears the rock.
 // It waits a moment before it does anything at all.
 if(strain>0.&&last.a>.5&&arrival<.5)target=mix(last.b,target,1.-exp(-clamp(meterSeconds,0.,.25)*mix(12.,3.2,min(1.,strain))));
 float errorEV=target-last.r;
 float cave=max(approach,smoothstep(1.2,2.6,last.r));
 float rate=errorEV<0.?mix(2.28,10.,cave):mix(.944,6.6,cave);
 rate*=mix(1.,errorEV<0.?.62:.50,min(1.,strain)); // quicker to shut than to open
 rate*=1.+.51*forestShade*day;
 float knee=mix(.8,1.42,cave);
 float dt=clamp(meterSeconds,0.,.25);
 float linearTime=min(dt,max(0.,abs(errorEV)-knee)/rate);
 float remaining=(abs(errorEV)-rate*linearTime)*exp(-rate*(dt-linearTime)/knee);
 float stops=last.a>.5&&arrival<.5?target-sign(errorEV)*remaining:target;
 reading=vec4(stops,meanEV,target,1.+approach);
}
