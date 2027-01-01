#ifdef VEYRA_RAKT
// What a frame costs, at the size and settings of the real window. Fixed
// resolution so two builds can be compared. PERF=1 [EASE=.87] [ONLY=crowd]
// SPOT=1: level ground near the old start of the walk, and the way from there on foot.
if(getenv("SPOT")){using namespace raid;base(0);struct C{float s,x,z;};std::vector<C> c;for(float x=-385;x<=-300;x+=1)for(float z=1775;z<=1850;z+=1){float hi=-1e9f,lo=1e9f,sl=0;for(float u=-3;u<=3;u+=1)for(float v=-3;v<=3;v+=1){float g=ground(x+u,z+v);hi=mx(hi,g);lo=mn(lo,g);sl=mx(sl,slopeAt(x+u,z+v));}if(waterAt(x,z)>lo||nearTrunk(x,z,6))continue;c.push_back({sl+(hi-lo)*.3f+len(x+345,z-1816)*.004f,x,z});}
 std::sort(c.begin(),c.end(),[](const C&a,const C&b){return a.s<b.s;});for(int i=0,k=0;i<(int)c.size()&&k<8;i++){bool near_=false;for(int j=0;j<i;j++)near_|=len(c[i].x-c[j].x,c[i].z-c[j].z)<6;if(near_)continue;k++;printf("spot %.1f %.1f ground %.2f slope %.3f score %.2f reached %d\n",c[i].x,c[i].z,ground(c[i].x,c[i].z),slopeAt(c[i].x,c[i].z),c[i].s,int(!reached_||reached_[int((c[i].x+L0)/8)+int((c[i].z+L0)/8)*1024]));}
 V3 from{-345,0,1816};for(V3 to:{V3{-170.9f,0,489},V3{-90.8f,0,942.6f}}){printf("straight to %.0f %.0f:",to.x,to.z);for(int i=0;i<=20;i++){float f=i/20.f,x=mix(from.x,to.x,f),z=mix(from.z,to.z,f);printf(" %.0f/%.1f%s",ground(x,z),slopeAt(x,z),waterAt(x,z)>ground(x,z)+.9f?"W":"");}printf("\n");}
 // walk it: a player who only holds run and steers towards the next mark
 for(int via=0;via<2;via++){player.x=c[0].x;player.z=c[0].z;startBelow=false;resetMotion();std::vector<V3> g_;if(via)g_.push_back({-90.8f,0,942.6f});g_.push_back({-170.9f,0,489});float t=0,stuck=0,wet_=0;for(auto&g:g_){for(int f=0;f<60*420&&len(player.x-g.x,player.z-g.z)>8;f++){float best=-1e9f,pick=0,to=atan2(g.x-player.x,player.z-g.z);for(int k=-8;k<=8;k++){float a=to+k*.2f,s=-absf(k)*.22f;for(float d:{2.f,5.f,10.f,18.f}){float x=player.x+sinf(a)*d,z=player.z-cosf(a)*d;s-=mx(0,slopeAt(x,z)-.5f)*3+(waterAt(x,z)>ground(x,z)+.6f?3:0)+(nearTrunk(x,z,.7f)?1.5f:0);}if(s>best)best=s,pick=a;}player.yaw=pick;keys['W']=keys[16]=true;float ox=player.x,oz=player.z;updateWalk(1/60.f);t+=1/60.f;if(len(player.x-ox,player.z-oz)<.01f)stuck+=1/60.f;if(waterAt(player.x,player.z)>feet+.8f)wet_+=1/60.f;}printf("  at %.0f %.0f after %.0f s, stuck %.1f s, swimming %.1f s\n",player.x,player.z,t,stuck,wet_);}memset(keys,0,sizeof keys);}
 return 0;}
// LOOK=1: the picture a player gets at the size the mission draws, from fixed
// spots, so that two versions can be laid side by side.
if(getenv("LOOK")){
 if(getenv("COMIC"))comicWanted=1;
 if(getenv("SKIP"))trial::skip=getenv("SKIP");if(getenv("OFF"))trial::off=getenv("OFF");
 // DIALS=12:0,13:0 sets the camera by number. WALK=1 takes the picture on the move.
 if(const char* d=getenv("DIALS"))for(const char* q=d;q&&*q;){int i=atoi(q);const char* v=strchr(q,58);if(v&&i>=0&&i<cam::Dials)cam::dial[i]=atof(v+1);q=strchr(q,44);if(q)q++;}
 using namespace raid;namespace g=gifts;struct Spot{const char* name;float x,z,yaw,pitch,hour;};const Spot spots[]={{"field",-170.9f,509,-.6f,-.04f,17.4f},{"feet",-170.9f,509,-.6f,-.42f,15.5f},{"beach",coveX,coveZ,.096f,-.06f,17.35f},{"beach2",coveX,coveZ,1.7f,-.10f,17.35f},{"beach3",coveX-18,coveZ+4,3.0f,-.08f,17.35f},{"old1",-345,1816,.042f,-.06f,17.35f},{"old2",-345,1816,1.6f,-.08f,17.35f},{"old3",-345,1816,3.1f,-.08f,17.35f},{"old4",-345,1816,-1.5f,-.08f,17.35f},{"high",-810.4f,53.9f,-.9f,-.10f,16.5f},{"dusk",-1127.2f,-90.f,.7f,-.05f,18.4f}};
 for(auto&c:spots){if(getenv("ONLY")&&!strstr(getenv("ONLY"),c.name))continue;base(1);quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;horde::clear();for(auto& d:dens)d.n=0;armed::take(0);armed::rest(.001f);director=Director();director.start(Calm,900);memset(said,1,sizeof said);horde::dice.v=hash1(71);player.hour=c.hour;lampOn=false;player.x=c.x;player.z=c.z;startBelow=false;resetMotion();player.yaw=c.yaw;player.pitch=c.pitch;
  for(int i=0;i<46;i++){ease=easeTop=getenv("EASE")?atof(getenv("EASE")):.87f;g::self().hp=horde::health=100;g::self().pending=0;if(getenv("WALK")){static float yaw_=0;if(!i)yaw_=c.yaw-.5f;yaw_+=.5f/46;player.yaw=yaw_;keys[87]=true;}else{player.x=c.x;player.z=c.z;player.yaw=c.yaw;}player.pitch=c.pitch;player.hour=c.hour;if(i>38)uiBare=true;step();glFinish();}uiBare=false;keys[87]=false;save(std::string(c.name));}
 printf("%s the gun and what it throws up were drawn in %u frames\n",armed::layersDrawn>40||getenv("ONLY")?"PASS":"FAIL",armed::layersDrawn);if(armed::layersDrawn<=40&&!getenv("ONLY"))return 1;
 return 0;
}
if(getenv("PERF")){
 if(const char* d=getenv("DIALS"))for(const char* q=d;q&&*q;){int i=atoi(q);const char* v=strchr(q,58);if(v&&i>=0&&i<cam::Dials)cam::dial[i]=atof(v+1);q=strchr(q,44);if(q)q++;}
 using namespace raid;namespace g=gifts;const char* only=getenv("ONLY");
 if(getenv("COMIC"))comicWanted=1;struct Case_{const char* name;int crowd;float hour;int gun;bool moves,cave;};const Case_ cases[]={{"empty",0,17.4f,0,true,false},{"crowd",200,17.4f,0,false,false},{"night",200,21.f,0,false,false},{"fire",120,18.2f,5,false,false},{"hall",60,17.8f,0,false,true}};
 for(auto& c:cases){if(only&&!strstr(only,c.name))continue;
  base(1);quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;horde::clear();for(auto& d:dens)d.n=0;armed::have[c.gun]=true;armed::take(c.gun);armed::now=armed::next_=c.gun;armed::rest(.001f);director=Director();director.start(Calm,900);memset(said,1,sizeof said);horde::dice.v=armed::dice.v=hash1(71);
  player.hour=c.hour;lampOn=c.hour>19||c.cave;if(c.cave){V3 in=hallFloor()+V3{9,0,5};player.x=in.x;player.z=in.z;startBelow=true;}else{player.x=-170.9f;player.z=489+20;startBelow=false;}resetMotion();player.yaw=-.6f;player.pitch=-.04f;
  int n=0;for(int i=0;i<9000&&n<c.crowd;i++){float a=player.yaw+(c.cave?3.1f:1.0f)*sinf(i*1.7f),d=(c.cave?3:8)+sqrtf(float(i))*(c.cave?.25f:.62f);V3 p{player.x+sinf(a)*d,0,player.z-cosf(a)*d};if(!c.cave&&!raid::free_(p.x,p.z))continue;bool ok=true;for(auto& z:horde::zed)if(raid::lives(z)&&len(z.p.x-p.x,z.p.z-p.z)<1.1f)ok=false;if(!ok)continue;if(auto* z=raid::spawn(p.x,p.z)){z->mind.mood=horde::Hunt;z->mind.since=0;z->mind.memory=99;z->mind.heard=me();z->hp=z->full=1e6f;n++;}}
  float was=ease;auto frame=[&](int i){ease=easeTop=getenv("EASE")?atof(getenv("EASE")):.87f;keys['W']=c.moves;g::self().hp=horde::health=100;horde::hurt=horde::sting=0;memset(horde::rakeNow,0,sizeof horde::rakeNow);director.grab=0;g::self().pending=0;g::self().progress=0;for(auto& z:horde::zed)if(raid::lives(z)&&z.mind.mood==horde::Hunt)z.mind.since=0;if(c.crowd){steady(i,7,false);}else player.yaw+=.004f;easeTop=ease;};
  for(int i=0;i<50;i++){frame(i);step();glFinish();}gpu::clockRead();gpu::passMs.clear();
  std::vector<float> gp,cp,sim;const int N=getenv("FRAMES")?atoi(getenv("FRAMES")):100;for(int i=0;i<N;i++){frame(i);double b=CACurrentMediaTime();::tick(1/60.f);double m=CACurrentMediaTime();display();double e=CACurrentMediaTime();glFinish();gpu::clockRead();gp.push_back(gpu::gpuMs);cp.push_back((e-m)*1000);sim.push_back((m-b)*1000);}
  memset(keys,0,sizeof keys);armed::wantFire=false;auto q=[](std::vector<float> v,float f){std::sort(v.begin(),v.end());return v[int(f*(v.size()-1))];};
  printf("%-6s %4dx%-4d hunters %3d  GPU median %5.2f p95 %5.2f ms   CPU draw %4.2f p95 %4.2f  sim %4.2f p95 %4.2f worst %4.2f   triangles %.2f M\n",c.name,rw,rh,horde::alive,q(gp,.5f),q(gp,.95f),q(cp,.5f),q(cp,.95f),q(sim,.5f),q(sim,.95f),q(sim,1),horde::trianglesDrawn/1e6);if(getenv("PASSES"))gpu::clockTell(N);if(getenv("TRIS")){const char* names_[]={"blade","bladelow","bladefar?"};(void)names_;for(int m=0;m<cover::All;m++)if(cover::drawnTris[0][m]+cover::drawnTris[1][m])printf("   mesh %2d  %7.0f k triangles in view, %6.0f k in shadows and mirror, %d of them\n",m,cover::drawnTris[0][m]/1e3/(N+50),cover::drawnTris[1][m]/1e3/(N+50),cover::held[m]);}memset(cover::drawnTris,0,sizeof cover::drawnTris);ease=was;fflush(stdout);}
 return 0;
}
// AB=1: the same view with one part left out at a time, turn and turn about, so
// that heat and other programs weigh on every reading alike.
if(getenv("AB")){
 using namespace raid;namespace g=gifts;struct V_{const char* name,*skip,*off;};const V_ v_[]={{"everything","",""},{"no grass blades","b",""},{"no tufts","t",""},{"no low plants","d",""},{"no stones","s",""},{"no litter, fern","lf",""},{"no storm","","storm"},{"no sky at all","","sky"},{"no ground, sky","","land"},{"no trees","","trees"},{"no crowd","","crowd"},{"no post","","post"},{"no shadows","","shadow"},{"no sea","","sea"},{"no gun shadow","","gunsun"},{"no gun at all","","gunall"},{"no contact light","","contacts"},{"no spray, birds","","falls"},{"no metering","","meter"},{"no writing","","ui"}};const int V=sizeof v_/sizeof v_[0];
 base(1);quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;horde::clear();for(auto& d:dens)d.n=0;armed::take(0);armed::rest(.001f);director=Director();director.start(Calm,900);memset(said,1,sizeof said);horde::dice.v=hash1(71);player.hour=getenv("HOUR")?atof(getenv("HOUR")):17.4f;lampOn=player.hour>19;player.x=-170.9f;player.z=509;resetMotion();player.yaw=-.6f;player.pitch=-.04f;
 int n=0;for(int i=0;i<9000&&n<160;i++){float a=player.yaw+1.0f*sinf(i*1.7f),d=10+sqrtf(float(i))*.62f;V3 p{player.x+sinf(a)*d,0,player.z-cosf(a)*d};if(!raid::free_(p.x,p.z))continue;if(auto* z=raid::spawn(p.x,p.z)){z->mind.mood=horde::Rest;z->mind.t=999;n++;}}
 std::vector<float> t[V];for(int i=0;i<30;i++){ease=easeTop=.87f;step();glFinish();}
 const char* only_=getenv("AB");
 // Each part is read between two readings of the whole picture, so a clock that
 // drifts or another program on the machine weighs on both sides of the ratio.
 std::vector<float> whole_,part_[V];std::vector<std::vector<float>> partO(gpu::others.size());auto look=[&](int k){int o=k>=1000?k-999:0;if(o)k=0;trial::skip=v_[k].skip;trial::off=v_[k].off;gpu::variant=o;float best=1e9f;for(int i=0;i<5;i++){ease=easeTop=getenv("EASE")?atof(getenv("EASE")):.87f;g::self().hp=horde::health=100;g::self().pending=0;::tick(1/60.f);armed::storm.w=1;display();glFinish();gpu::clockRead();if(i>=2)best=mn(best,gpu::gpuMs);}return best;};
 const int rounds_=getenv("ROUNDS")?atoi(getenv("ROUNDS")):10;
 for(int r=0;r<rounds_;r++)for(int k=1;k<V;k++){if(strlen(only_)>1&&!strstr(only_,v_[k].name))continue;float a=look(0),b=look(k),c=look(k),d=look(0);whole_.push_back((a+d)/2);part_[k].push_back((b+c)/(a+d));}
 for(int r=0;r<rounds_;r++)for(size_t k=0;k<gpu::others.size();k++){float a=look(0),b=look(1000+int(k)),c=look(1000+int(k)),d=look(0);whole_.push_back((a+d)/2);partO[k].push_back((b+c)/(a+d));}
 gpu::variant=0;std::sort(whole_.begin(),whole_.end());float all=whole_[whole_.size()/5];printf("the whole picture  %6.2f ms (median %.2f)\n",all,whole_[whole_.size()/2]);
 for(int k=1;k<V;k++)if(!part_[k].empty()){auto&q=part_[k];std::sort(q.begin(),q.end());float m=q[q.size()/2];printf("%-18s %+5.1f%%  %+5.2f ms   (middle half %+.0f to %+.0f%%)\n",v_[k].name,100*(m-1),(m-1)*all,100*(q[q.size()/4]-1),100*(q[q.size()*3/4]-1));}
 for(size_t k=0;k<partO.size();k++){auto&q=partO[k];std::sort(q.begin(),q.end());float m=q[q.size()/2];printf("shader %-14s %+5.1f%%  %+5.2f ms   (middle half %+.0f to %+.0f%%)\n",gpu::otherNames[k].c_str(),100*(m-1),(m-1)*all,100*(q[q.size()/4]-1),100*(q[q.size()*3/4]-1));}
 trial::skip=trial::off="";return 0;
}
#endif
