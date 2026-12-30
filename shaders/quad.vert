out vec2 uv;
// Rays of the sky and the sea follow the same sub-pixel offset as the mesh.
void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,1.,1.);uv-=jitter.xy*.5;}
