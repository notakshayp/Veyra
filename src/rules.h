#pragma once
// What a mission is like. Chosen before it starts, the same for everybody in it.
namespace rules{
enum Hard{Story,Normal,Nightmare};enum Size{Smaller,Usual,Huge};enum Sky{Dusk,Night,Storm,Any,ClearDay,SkyCount};
struct Set{unsigned char hard=Normal,size=Usual,sky=ClearDay,friendly=0,reserved=0; // Keep packet size. Older hosts set this byte for elemental powers.
 bool valid()const{return hard<3&&size<3&&sky<SkyCount&&friendly<2&&reserved==0;}};
static Set wanted,now; // the next one, and the one being played
static const char*const hardName[]={"Story","Normal","Nightmare"},*const sizeName[]={"Smaller","Normal","Huge"},*const skyName[]={"Dusk","Night","Storm","Random","Daylight"};
static float bite(){return now.hard==Story?.55f:now.hard==Nightmare?1.5f:.92f;}      // what a blow costs you
static float tough(){return now.hard==Story?.80f:now.hard==Nightmare?1.25f:1;}    // what it takes to put one down
static float many(){return now.size==Smaller?.62f:now.size==Huge?1.35f:1;}        // how many come
}
