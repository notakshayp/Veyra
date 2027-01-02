#pragma once
// The mount is independent of colour correction, sensor settings and saves.
namespace views {
struct Rig {
 const char *name;
 float degrees;                // horizontal at the centre of the lens
 float lateral, height, back;   // metres from the playing eye
 float carryX, carryY, size;    // ready grip translation and apparent scale
 float weight, motion, soft, curve;
};
static constexpr Rig rigs[]={
 // First person. Keep one exact legacy position for comparisons.
 {"01 Field chest", 108, .038f,-.17f,0, .018f,-.022f,1.06f,1.22f,1.06f,1.15f,.50f},
 {"02 Original",       0,0,0,0,0,0,1,0,0,0,0},
 {"03 Steady eyes",   88,0,0,0,-.014f,-.005f,1,.25f,0,.28f,0},
 {"04 Wide eyes",    111,0,0,0,.005f,0,.93f,.47f,.15f,.52f,.18f},
 {"05 Helmet",       106,.075f,.079f,0,.026f,-.026f,.94f,.90f,.74f,.74f,.32f},
 {"06 Low vest",     109,.04f,-.28f,0,.013f,.002f,1.11f,1.30f,1.16f,1.28f,.63f},
 {"07 Collar",        95,.115f,-.09f,0,-.035f,-.009f,1.07f,.95f,.67f,.70f,.19f},
 {"08 Left strap",    99,-.115f,-.14f,0,.054f,-.013f,1,.99f,.76f,.90f,.33f},
 {"09 Low ready",     97,0,-.025f,0,.02f,-.065f,.98f,.87f,.48f,.88f,.12f},
 {"10 Tight stock",   81,.04f,-.06f,0,-.052f,.014f,1.16f,.55f,.26f,.65f,.08f},
 {"11 Point man",     92,.051f,-.09f,0,-.042f,.003f,1.03f,.69f,.54f,.53f,.16f},
 {"12 Fast patrol",  101,0,0,0,.014f,-.04f,.95f,.35f,.31f,.38f,.17f},
 {"13 Heavy kit",     96,.062f,-.19f,0,.028f,-.003f,1.15f,1.55f,.83f,1.14f,.36f},
 {"14 Action wide",  118,-.05f,.042f,0,.038f,-.024f,.92f,1.13f,1.20f,1,.87f},
 {"15 Shoulder cam",  87,.16f,-.12f,0,-.059f,-.019f,1.09f,1.18f,.69f,1.12f,.28f},
 {"16 Low profile",   90,-.065f,-.235f,0,.048f,-.046f,1.04f,.50f,.16f,.57f,.12f},
 // Third person. Shoulder, trailing, high and low camera booms.
 {"17 Right shoulder",78,.62f,.14f,1.46f,0,0,1,0,.27f,0,0},
 {"18 Left shoulder", 78,-.62f,.14f,1.46f,0,0,1,0,.27f,0,0},
 {"19 Close pursuit", 91,.44f,.07f,.93f,0,0,1,0,.53f,0,.07f},
 {"20 Chase",         83,.24f,.55f,2.88f,0,0,1,0,.32f,0,0},
 {"21 High trail",    77,.84f,1.66f,3.58f,0,0,1,0,.10f,0,0},
 {"22 Low tracking",  82,.91f,-.56f,2.28f,0,0,1,0,.34f,0,0},
 {"23 Wide pursuit",  99,-.78f,.69f,3.48f,0,0,1,0,.39f,0,.14f},
 {"24 Long lens",     65,1.25f,.47f,4.52f,0,0,1,0,.10f,0,0},
 {"25 Port glass",   113,.062f,-.133f,0,.053f,-.052f,1.00f,1.28f,1.10f,.95f,1.1f}
};
constexpr int count=sizeof rigs/sizeof *rigs;
constexpr int defaultMount=24;
static int selected=defaultMount;
static bool engaged=false, external=false;
static float iron=0,labelTime=0;
static const Rig& rig(){return rigs[selected];}
static bool active(){return engaged&&!photo&&!photoHold&&!raid::droneOn&&!showMap&&rig().degrees>0;}
static bool chase(){return active()&&rig().back>0;}
static bool handheld(){return active()&&!chase();}
static bool port(){return selected==24&&handheld();}
static float curve(){return active()?rig().curve*(1-iron):0;}
static float lens(float aspect){
 float d=aspect*aspect/(1+aspect*aspect);
 float projected=1-.16f*curve()*(1-d);
 float f=clamp(tanf(rig().degrees*PI/360)/(aspect*projected),.37f,1.32f);
 return mix(f,.568f,iron);
}
}
