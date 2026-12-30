in vec2 coords;
in float alpha,kind_;in vec3 lit;
out vec4 color;
void main(){
 float across=1.-coords.x*coords.x,t=across*sin(3.141593*coords.y);
 // A splash is a thin crown, highest at its rim.
 if(kind_>.5){float c=(coords.y-.12-.7*coords.x*coords.x)/.17;t=exp(-c*c)*across;}
 // A drop is a tiny lens: it carries the bright sky even over dark ground.
 color=vec4(ambient()*1.05+solar()*.16+lit,alpha*t);
}
