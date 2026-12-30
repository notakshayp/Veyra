layout(location=0)in vec3 position;layout(location=1)in vec4 run_;layout(location=2)in vec3 kind_;
out vec3 world;out vec4 run;out vec3 way;
void main(){world=position;run=run_;way=kind_;gl_Position=project(position);}
