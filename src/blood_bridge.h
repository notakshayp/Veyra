#pragma once
#include <cstdio>
#include <cstdlib>
#include "../build/veyra.h"

// A trap from an embedded export returns a zero sentinel. Don't silently
// apply a zero position, fabricate a missed interaction or write a bad save.
namespace vport {
inline void check(){
    if(blood_last_trap_code()!=0){
        std::fprintf(stderr,"Veyra Blood trap %d: %s\n",blood_last_trap_code(),blood_last_trap_msg());
        std::abort();
    }
}
template<class T> inline T checked(T v){check();return v;}

struct Metrics { unsigned long long moves=0,axes=0; };
inline Metrics metrics;
}
