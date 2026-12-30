#pragma once
static GLuint compile(GLenum type,const char* source){
 GLuint s=glCreateShader(type);const char* parts[]={"#version 410 core\n",type==GL_FRAGMENT_SHADER?"#define PIXELS\n":"",common_glsl,source};
 glShaderSource(s,4,parts,nullptr);glCompileShader(s);GLint ok;
 glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){char log[4096];glGetShaderInfoLog(s,sizeof log,nullptr,log);puts(log);exit(1);}
 return s;
}
static GLuint linkPair(const char* frag){
 GLuint p=glCreateProgram();glAttachShader(p,compile(GL_VERTEX_SHADER,quad_vert));glAttachShader(p,compile(GL_FRAGMENT_SHADER,frag));
 glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(!ok){char log[4096];glGetProgramInfoLog(p,sizeof log,nullptr,log);puts(log);exit(1);}
 return p;
}
