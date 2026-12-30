layout(location=0)in vec4 coord; // cell, size of a cell, cells to the rim
out vec3 world,N;
void main(){
 float scale=coord.z;
 vec2 anchor=floor(eye.xz/scale)*scale;
 vec2 p=anchor+coord.xy*scale;
 float d=max(abs(p.x-eye.x),abs(p.y-eye.z))/scale;
 // Collapse alternating vertices onto the next coarser grid at each rim.
 p=mix(p,floor(p/(2.*scale)+.25)*(2.*scale),smoothstep(.80,.98,d/coord.w));
 // Ledges are finer than the far grid, so they sink back into the slope
 // before a coarse vertex could land on one at random.
 float h=h0(p),near=smoothr(430.,210.,distance(p,eye.xz));
  // Blocks need the fine grid round the walker to show their edges.
 cragNear=smoothr(88.,40.,distance(p,eye.xz));
 float rock=near>0.?textureLod(geoMap,st(p),0.).r*near:0.;
 world=vec3(p.x,near>0.?h+.18*det(p)+.052*det(p*3.)+(rock>0.?near*crag(p,h):0.):h,p.y);
 gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.32:1.;
 if(pass>1.5)return;
 if(near<=0.){N=vec3(0.,1.,0.);return;} // past 430 m the ridge map gives the slope
 float s=clamp(scale*.58+1.3,1.35,7.);
 vec2 e=vec2(s,0);
 vec2 slope=vec2(h0(p-e)-h0(p+e),h0(p-e.yx)-h0(p+e.yx))/(2.*s);
 if(rock>.01&&pass<.5){
  vec2 c=vec2(max(scale*1.5,.45),0);
  slope+=near*vec2(crag(p-c,h0(p-c))-crag(p+c,h0(p+c)),crag(p-c.yx,h0(p-c.yx))-crag(p+c.yx,h0(p+c.yx)))/(2.*c.x);
 }
 // A height field cannot hold a true overhang. Keep the lit side of a
 // ledge from turning further than its rock face really does.
 slope*=min(1.,2.6/max(length(slope),.001));
 N=normalize(vec3(slope.x,1.,slope.y));
}
