layout(location=0)in vec3 position;
layout(location=1)in vec4 face;
layout(location=2)in vec4 note; // shelter, how much rock is missing around
out vec3 world,slab;out vec2 worn;out vec2 stuff;
void main(){world=position;slab=face.xyz;worn=note.xy;stuff=note.zw;gl_Position=project(position);
 // The mirror clips here. A discard in the shader would stop the GPU from
 // skipping rock that other rock hides.
 gl_ClipDistance[0]=pass>.5&&pass<1.5?position.y-level+.12:1.;}
