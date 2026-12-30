#pragma once
namespace timber {
// tree.vert ends the main model at bands.x and the reflected one at
// 30 m. tree.frag discards *all* fragments beyond that. Retain a 2 cm
// guard for float roundoff on island-scale coordinates.
template<class Tree> inline bool modelVisible(const Tree& t,float x,float z,float limit){
 return sq(t.x-x)+sq(t.z-z)<=sq(limit+.02f);
}
}
