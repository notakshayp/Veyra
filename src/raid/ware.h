#pragma once
// Props: the rows that say where each stands, which way round, and how it glows.
#include "../armed/soldier.h"
namespace ware{
using armed::V3;using armed::Q;using armed::Vert;using armed::unit;using armed::cross;using armed::dot;
constexpr int most=8,wideT=8,unitWare=67,unitWareWas=68;
static U prog,rowsT[2];static V3 anchor,anchorWas;static bool ready=false;
static void load(){if(ready)return;prog=program(ware_vert,ware_frag);glGenTextures(2,rowsT);static float none[wideT*most*4];for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitWare+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,wideT,most,0,GL_RGBA,GL_FLOAT,none);}glActiveTexture(GL_TEXTURE0);ready=true;}
static void bind_(){use(prog);glUniform1i(glGetUniformLocation(prog,"rows"),unitWare);glUniform1i(glGetUniformLocation(prog,"rowsWas"),unitWareWas);glUniform4f(glGetUniformLocation(prog,"stood"),anchor.x,0,anchor.z,armed::man::shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),anchorWas.x,0,anchorWas.z,0);for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitWare+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);}}
static U program_(){return ready?prog:~0u;}
}
