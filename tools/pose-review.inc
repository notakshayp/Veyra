// Export the actual skinned vertices for a repeatable studio turntable.
// The rig and first person arms are solved independently on the same tick.
if(simulate && getenv("POSE_DIR")){
 using namespace armed::man;
 using armed::V3;
 std::string dir=getenv("POSE_DIR");
 auto dump=[&](int gun,std::string tag,bool first){
  armed::place();
  FILE*f=fopen((dir+"/"+tag+".obj").c_str(),"w");if(!f)fail("pose output directory");
  int count=1;
  auto part=[&](auto&data,auto&indices,auto&p,const float*mat,char kind){
   fprintf(f,"o %c%d_%d\nusemtl %c%d\n",kind,p.mat,count,kind,p.mat);
   for(int i=0;i<p.nv;i++){
    auto&v=data[p.base+i];V3 pt{},n{};
    for(int j=0;j<4;j++)if(v.share[j]){
     float w=v.share[j]/255.f;const float*a=mat+12*v.bone[j];
     auto t=[&](int k){return w*(v.x*a[k]+v.y*a[k+1]+v.z*a[k+2]+a[k+3]);};
     auto r=[&](int k){return w*(v.n[0]*a[k]+v.n[1]*a[k+1]+v.n[2]*a[k+2]);};
     pt=pt+V3{t(0),t(4),t(8)};n=n+V3{r(0),r(4),r(8)};
    }
    if(!first)pt=pt+anchor-V3{player.x,feet,player.z};
    n=armed::unit(n);
    fprintf(f,"v %.7f %.7f %.7f\nvt %.7f %.7f\nvn %.6f %.6f %.6f\n",pt.x,pt.y,pt.z,v.u,1-v.v,n.x,n.y,n.z);
   }
   for(int j=0;j<p.ni;j+=3){
    fprintf(f,"f");
    for(int k=0;k<3;k++){int q=indices[p.first+j+k]-p.base+count;fprintf(f," %d/%d/%d",q,q,q);}
    fprintf(f,"\n");
   }
   count+=p.nv;
  };
  for(auto&p:pieces_)if(first?(p.group==2||p.group==4):p.group<=2)
   part(vtx,idx,p,first?viewMats:mats,'m');
  for(auto&p:armed::parts)if(!strncmp(p.name,armed::guns[gun].parts,strlen(armed::guns[gun].parts)))
   part(armed::verts,armed::index_,p,first?armed::bones:gunMats,'s');
  fclose(f);
  if(first)return;
  printf("%s, hand error %.3f mm, lens %.3f\n",tag.c_str(),farHand*1000.f,armed::armZoom());
  for(int b:{int(Head),ArmL+Up1,ArmL+Fore1,ArmL+Hand,ArmR+Up1,ArmR+Fore1,ArmR+Hand}){
   V3 p=bone[b].p+anchor-V3{player.x,feet,player.z};printf("%d %.4f %.4f %.4f\n",b,p.x,p.y,p.z);
  }
  if(gun==3&&getenv("JOINTS")){
   auto inv=[&](V3 p){auto*m=gunMats;V3 d=p-V3{m[3],m[7],m[11]};return V3{d.x*m[0]+d.y*m[4]+d.z*m[8],d.x*m[1]+d.y*m[5]+d.z*m[9],d.x*m[2]+d.y*m[6]+d.z*m[10]};};
   for(int b=ArmL+Hand;b<LegL;b++){
    V3 q=inv(bone[b].p);printf("pump %d %.1f %.1f %.1f\n",b,q.x*1000,q.y*1000,q.z*1000);
   }
  }
  for(int i:{ArmL,ArmR}){
   V3 d=bone[i+Hand].q.turn(armed::man::bind[i+Finger+6]-armed::man::bind[i+Hand]);
   V3 u=bone[i+Hand].p-bone[i+Fore1].p;
   printf("wrist %d %.2f deg\n",i,acosf(clamp(armed::dot(armed::unit(d),armed::unit(u)),-1,1))*57.29578);
  }
 };
 base(1);
 // Stand on a level platform for comparisons, independent of the seed's slopes.
 static float stage=0;
 stage=ground(player.x,player.z)+1.f;
 solidTop=[](float,float){return stage;};
 for(int gun=0;gun<armed::gunsN;gun++){
 player.yaw=0;player.pitch=0;resetMotion();armed::on=false;armed::wantAim=false;armed::man::placed=false;armed::next_=gun;armed::bring(true);
 for(int ads=0;ads<2;ads++){
  armed::wantAim=ads;
  for(int i=0;i<(ads?42:120);i++)::tick(1/60.f);
  std::string name=std::string(ads?"aim":"ready")+std::to_string(gun);
  dump(gun,name,false);dump(gun,name+"-eyes",true);
  if(gun==3&&ads){
   armed::trigger(true);::tick(1/60.f);armed::trigger(false);
   for(int i=1;i<=48;++i){
    ::tick(1/60.f);
    if(i==4||i==21||i==32||i==48)dump(gun,"pump"+std::to_string(i),false);
   }
  }
 }
 }
 return 0;
}
