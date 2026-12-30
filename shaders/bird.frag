in vec3 world;
in float plumage;
out vec4 color;
void main(){later=uvec4(0u);
 vec3 v=world-eye;
 vec3 c=(.034+plumage)*(.60*ambient()+.25*solar()*skyShade(world));
 color=vec4(air(c,normalize(v),length(v),world.y),0.);
}
