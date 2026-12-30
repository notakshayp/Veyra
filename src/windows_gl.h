#pragma once
// Minimal OpenGL 4.1 core declarations for this renderer. On Win64, WGL and
// the system-provided OpenGL 1.1 entry points share the x64 calling convention.
using GLsizei=int;
using GLsizeiptr=long long;
using GLenum=unsigned;
using GLuint=unsigned;
using GLint=int;
using GLboolean=unsigned char;
using GLfloat=float;
enum : unsigned {
    GL_ARRAY_BUFFER=0x8892, GL_ELEMENT_ARRAY_BUFFER=0x8893, GL_BLEND=0xbe2,
    GL_CLAMP_TO_EDGE=0x812f, GL_COLOR_ATTACHMENT0=0x8ce0, GL_COLOR_BUFFER_BIT=0x4000,
    GL_COMPILE_STATUS=0x8b81, GL_DEPTH_ATTACHMENT=0x8d00, GL_DEPTH_BUFFER_BIT=0x100,
    GL_DEPTH_COMPONENT=0x1902, GL_DEPTH_COMPONENT24=0x81a6, GL_DEPTH_TEST=0xb71,
    GL_DYNAMIC_DRAW=0x88e8, GL_FLOAT=0x1406, GL_FRAGMENT_SHADER=0x8b30,
    GL_FRAMEBUFFER=0x8d40, GL_FRAMEBUFFER_COMPLETE=0x8cd5, GL_LESS=0x201,
    GL_LINEAR=0x2601, GL_LINEAR_MIPMAP_LINEAR=0x2703, GL_LINK_STATUS=0x8b82,
    GL_NONE=0, GL_R32F=0x822e, GL_R8=0x8229, GL_RED=0x1903, GL_RENDERBUFFER=0x8d41,
    GL_REPEAT=0x2901, GL_RG=0x8227, GL_RG8=0x822b, GL_RGBA=0x1908, GL_RGBA16F=0x881a,
    GL_RGBA8=0x8058, GL_STATIC_DRAW=0x88e4, GL_TEXTURE0=0x84c0, GL_TEXTURE_2D=0xde1,
    GL_TEXTURE_MAG_FILTER=0x2800, GL_TEXTURE_MIN_FILTER=0x2801, GL_TEXTURE_WRAP_S=0x2802,
    GL_TEXTURE_WRAP_T=0x2803, GL_TRIANGLES=4, GL_UNSIGNED_BYTE=0x1401,
    GL_UNSIGNED_INT=0x1405, GL_VERTEX_SHADER=0x8b31, GL_SRC_ALPHA=0x302,
    GL_ONE_MINUS_SRC_ALPHA=0x303, GL_STREAM_DRAW=0x88e0, GL_FALSE=0, GL_TRUE=1,
    GL_ONE=1, GL_ZERO=0, GL_RGB=0x1907, GL_NO_ERROR=0, GL_PACK_ALIGNMENT=0xd05
};
#define VEYRA_GL_LIST(X) \
    X(void,glActiveTexture,(GLenum)) \
    X(void,glAttachShader,(GLuint,GLuint)) \
    X(void,glBindBuffer,(GLenum,GLuint)) \
    X(void,glBindFramebuffer,(GLenum,GLuint)) \
    X(void,glBindRenderbuffer,(GLenum,GLuint)) \
    X(void,glBindTexture,(GLenum,GLuint)) \
    X(void,glBindVertexArray,(GLuint)) \
    X(void,glBlendFunc,(GLenum,GLenum)) \
    X(void,glBufferData,(GLenum,GLsizeiptr,const void*,GLenum)) \
    X(GLenum,glCheckFramebufferStatus,(GLenum)) \
    X(void,glClear,(GLenum)) \
    X(void,glClearColor,(float,float,float,float)) \
    X(void,glCompileShader,(GLuint)) \
    X(GLuint,glCreateProgram,()) \
    X(GLuint,glCreateShader,(GLenum)) \
    X(void,glDeleteShader,(GLuint)) \
    X(void,glDepthFunc,(GLenum)) \
    X(void,glDisable,(GLenum)) \
    X(void,glDrawArrays,(GLenum,GLint,GLsizei)) \
    X(void,glDrawArraysInstanced,(GLenum,GLint,GLsizei,GLsizei)) \
    X(void,glDrawBuffer,(GLenum)) \
    X(void,glDrawElements,(GLenum,GLsizei,GLenum,const void*)) \
    X(void,glEnable,(GLenum)) \
    X(void,glEnableVertexAttribArray,(GLuint)) \
    X(void,glFramebufferRenderbuffer,(GLenum,GLenum,GLenum,GLuint)) \
    X(void,glFramebufferTexture2D,(GLenum,GLenum,GLenum,GLuint,GLint)) \
    X(void,glGenBuffers,(GLsizei,GLuint*)) \
    X(void,glGenFramebuffers,(GLsizei,GLuint*)) \
    X(void,glGenRenderbuffers,(GLsizei,GLuint*)) \
    X(void,glGenTextures,(GLsizei,GLuint*)) \
    X(void,glGenVertexArrays,(GLsizei,GLuint*)) \
    X(void,glGenerateMipmap,(GLenum)) \
    X(GLenum,glGetError,()) \
    X(void,glGetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
    X(void,glGetProgramiv,(GLuint,GLenum,GLint*)) \
    X(void,glGetShaderInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
    X(void,glGetShaderiv,(GLuint,GLenum,GLint*)) \
    X(GLint,glGetUniformLocation,(GLuint,const char*)) \
    X(void,glLinkProgram,(GLuint)) \
    X(void,glReadBuffer,(GLenum)) \
    X(void,glRenderbufferStorage,(GLenum,GLenum,GLsizei,GLsizei)) \
    X(void,glShaderSource,(GLuint,GLsizei,const char*const*,const GLint*)) \
    X(void,glTexImage2D,(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*)) \
    X(void,glTexParameteri,(GLenum,GLenum,GLint)) \
    X(void,glUniform1i,(GLint,GLint)) \
    X(void,glUniform3f,(GLint,float,float,float)) \
    X(void,glUniform4f,(GLint,float,float,float,float)) \
    X(void,glUseProgram,(GLuint)) \
    X(void,glVertexAttribDivisor,(GLuint,GLuint)) \
    X(void,glVertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)) \
    X(void,glViewport,(GLint,GLint,GLsizei,GLsizei))
#define DECLARE_GL(result,name,args) static result (*name)args;
VEYRA_GL_LIST(DECLARE_GL)
#undef DECLARE_GL
