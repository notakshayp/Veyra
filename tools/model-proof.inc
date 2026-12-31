// Offscreen CPU inspection of the shipped meshes and pose solver.
// Same bind warp and dual quaternion skinning as horde.vert. Neutral studio
// lights and a simplified cloth dye pass, independent of the display server.
if(simulate&&getenv("MODEL_PROOF")){
 using namespace horde;
 const int W=2800,H=1320;
 std::vector<unsigned char> pixels(W*H*4,255);
 std::vector<float> depth(W*H,-1e6f);
 auto pixel=[&](int x,int y,V3 c){
  unsigned char* p=&pixels[(x+y*W)*4];
  p[0]=clamp(c.x)*255;p[1]=clamp(c.y)*255;p[2]=clamp(c.z)*255;
 };
 auto backdrop=[&]{
  std::fill(depth.begin(),depth.end(),-1e6f);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   float k=.18f+.24f*y/H+.16f*expf(-sq((x-W*.5f)/1700.f));
   pixel(x,y,{k*.9f,k*.97f,k});
  }
 };
 auto output=[&](const char* name){
  auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  auto ctx=CGBitmapContextCreate(pixels.data(),W,H,8,W*4,space,kCGImageAlphaNoneSkipLast);
  auto img=CGBitmapContextCreateImage(ctx);
  auto url=[NSURL fileURLWithPath:@((outDir+"/"+name+".png").c_str())];
  auto dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,0);
  CGImageDestinationAddImage(dst,img,nullptr);
  if(!CGImageDestinationFinalize(dst))fail("model proof write");
  CFRelease(dst);CGImageRelease(img);CGContextRelease(ctx);CGColorSpaceRelease(space);
 };
 struct Pt{V3 p,n;float u,v;};
 auto raster=[&](Pt a,Pt b,Pt c,auto shade){
  V3 d=b.p-a.p,e=c.p-a.p;float det=d.x*e.y-e.x*d.y;if(absf(det)<1e-6f)return;
  int x0=mx(0,fl(mn(a.p.x,mn(b.p.x,c.p.x)))),x1=mn(W-1,mx(a.p.x,mx(b.p.x,c.p.x)));
  int y0=mx(0,fl(mn(a.p.y,mn(b.p.y,c.p.y)))),y1=mn(H-1,mx(a.p.y,mx(b.p.y,c.p.y)));
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
   float u=((x-a.p.x)*e.y-(y-a.p.y)*e.x)/det,v=((y-a.p.y)*d.x-(x-a.p.x)*d.y)/det;
   if(u<0||v<0||u+v>1)continue;
   float w=1-u-v,z=a.p.z+u*d.z+v*e.z;auto& test=depth[x+y*W];if(z<=test)continue;
   auto n=unit(a.n*w+b.n*u+c.n*v);
   auto col=shade(a.u*w+b.u*u+c.u*v,a.v*w+b.v*u+c.v*v,n);
   if(col.x<0)continue;test=z;
   float key=mx(0,dot(n,unit({-.65f,.74f,.41f})));
   float edge=powf(mx(0,dot(n,unit({.78f,.49f,-.32f}))),3);
   pixel(x,y,col*(.51f+.67f*key+.22f*mx(0,n.y))+V3{.55f,.68f,.74f}*edge*.72f);
  }
 };
 struct Texture{
  int w,h;std::vector<unsigned char> pixels;
  void read(int i){
   auto f=fopen(("build/gl-preview/z"+std::to_string(i)+"_a.pic.bgra").c_str(),"rb");
   if(!f)fail("run tools/decode-preview.py");fread(&w,4,1,f);fread(&h,4,1,f);pixels.resize(w*h*4);
   if(fread(pixels.data(),4,w*h,f)!=w*h)fail("bad atlas");fclose(f);
  }
 } tex[3];
 for(int k=0;k<3;k++)tex[k].read(k);
 for(int sheet=0;sheet<2;sheet++){
  backdrop();
  for(int i=0;i<4;i++){
   Zed z;z.s=Chase;z.mind.on=true;z.mind.sees=false;z.body=BuildType(sheet?0:i);
   z.who=sheet?1:i==3?0:i==2?2:i==1?1:0;
   z.shirt=sheet?5:(int[]){0,5,1,3}[i];z.tint=sheet?19347:unsigned(i*117+309);
   while(buildType(z.tint)!=z.body)++z.tint;
   z.mind.heavy=z.body==Brute||z.body==Stout;
   z.tall=1;dice.v=hash1(z.tint);vary(z);z.yaw=PI;z.p={player.x,feet,player.z};z.away=15;
   z.mind.look=z.p+V3{0,1.5f,8};z.going=sheet?6.95f:0;
   z.phase=.12f+.25f*i;z.age=.9f+i*.43f;pose(z,0);
   printf("type %d rig %s gait %d height %.2f\n",z.body,people[z.who].name,gaitOf(z),z.b[Head].p.y-z.p.y+.19f);
   auto l=people[z.who].lod[0];std::vector<Pt> points(vtx.size()-l.base);
   Q turn=spin({0,1,0},sheet?1.23f:(i%2?-.27f:.27f));
   float X=350+700*i,scale=sheet?490:509;
   for(int j=0;j<int(points.size());j++){
    if(j>=l.nv&&j+l.base<people[6].lod[3].base+people[6].lod[3].nv)continue;
    const Vert& v=vtx[l.base+j];Q q={0,0,0,0},r=q;
    for(int k=0;k<4;k++)if(v.share[k]>1){
     int bone=v.bone[k];auto b=z.b[bone];float t[4];
     pair_(t,b.q,b.p-z.p-b.q.turn(z.J[bone]*z.tall));
     auto lead=z.b[v.bone[0]].q;
     float w=(lead.x*b.q.x+lead.y*b.q.y+lead.z*b.q.z+lead.w*b.q.w<0?-1.f:1.f)*v.share[k];
     q.x+=w*b.q.x;q.y+=w*b.q.y;q.z+=w*b.q.z;q.w+=w*b.q.w;
     r.x+=w*t[0];r.y+=w*t[1];r.z+=w*t[2];r.w+=w*t[3];
    }
    float inv=1/sqrtf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);q={q.x*inv,q.y*inv,q.z*inv,q.w*inv};
    Q offset=r*q.back();
    auto pos=turn.turn(q.turn(warp(z.sh,{v.x,v.y,v.z})*z.tall)+V3{offset.x,offset.y,offset.z}*(2*inv));
    auto n=turn.turn(q.turn({v.n[0]/127.f,v.n[1]/127.f,v.n[2]/127.f}));
    points[j]={{X+pos.x*scale,1214-pos.y*scale,pos.z},n,v.u,v.v};
   }
   for(int y=1140;y<1288;y++)for(int x=X-340;x<X+340;x++){
    float k=.18f+.24f*y/H+.16f*expf(-sq((x-W*.5f)/1700.f))-.22f*expf(-sq((x-X)/174.f)-sq((y-1210)/25.f));
    pixel(x,y,{k*.90f,k*.97f,k});
   }
   auto& t=tex[z.who];
   for(int j=0;j<l.ns+(z.skin.bald>.5?0:l.nh);j+=3){
    auto point=[&](int k){return points[idx[l.first+j+k]-l.base];};
    raster(point(0),point(1),point(2),[&](float u,float v,V3 n){
     int x=int((u-fl(u))*t.w),y=int((v-fl(v))*t.h);
     auto p=t.pixels.data()+4*(x+y*t.w);
     if(j>=l.ns&&p[3]<107)return V3{-1,0,0};
     V3 base{p[2]/255.f,p[1]/255.f,p[0]/255.f};float lum=dot(base,{.213f,.715f,.072f});
     if(j<l.ns&&u>.5f&&v<.5f&&base.x<1.55f*mx(base.y,base.z)+.04f){
      const V3 tones[]={{.54f,.78f,1},{.75f,.84f,.56f},{1.1f,.71f,.41f},{.62f,.53f,.48f},{1,1,.98f},{.95f,.46f,.41f}};
      base=lerp(base,(u<.75f?tones[z.shirt]:V3{.62f,.64f,.72f})*lum,.92f);
     }
     return base;
    });
   }
  }
  output(sheet?"stride":"infected");
 }

 // Bind-space projector, using the indexed mesh in the first-person kit.
 backdrop();
 for(const auto& part:armed::parts)if(!strncmp(part.name,"flame.",6)){
  for(int j=0;j<part.ni;j+=3){
   auto point=[&](int k){
    const auto& v=armed::verts[armed::index_[part.first+j+k]];
    auto rotate=[](float x,float y,float z){return spin({1,0,0},.23f).turn(spin({0,1,0},-.29f).turn({z,y,-x}));};
    auto pos=rotate(v.x,v.y,v.z),n=rotate(v.n[0],v.n[1],v.n[2]);
    return Pt{{1025+pos.x*2400,688-pos.y*2400,pos.z},unit(n),v.u,v.v};
   };
   raster(point(0),point(1),point(2),[&](float u,float v,V3 n){
    constexpr unsigned mat[]={0x313435,0x865c2d,0x656866,0x1a1c1c,0x464933,0xaa5a21,
                               0xdfd1a8,0x963622,0x393138,0x38251b,0x16232b,0x0c0d0e};
    int type=u>=10&&u<22?int(u)-10:0;unsigned tint=mat[type];
    V3 color{(tint>>16)/255.f,((tint>>8)&255)/255.f,(tint&255)/255.f};
    bool reflective=type<3||type==8||type==10;
    float shine=powf(mx(0,dot(n,unit({-.33f,.44f,.83f}))),reflective?35:9);
    return color+V3{.68f,.72f,.78f}*shine*(reflective?.69f:.09f);
   });
  }
 }
 output("flamethrower");
 return 0;
}
