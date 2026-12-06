// CPU contract for the -wex-tgl-stampfix completion rule
// (kern_tgl_stampfix.hpp). Values are stamp pairs seen in TGL hangs: a
// submitted value ahead of the returned one on an idle engine.
#include "kern_tgl_stampfix.hpp"
#include <cassert>
#include <cstdio>
using namespace TGLStampFix;
static_assert(Stamps==64 && StampStride==16,"IGAccelTask stamp table layout");
static_assert(Revision==1 && Timeouts==0 && Fixes==3 && Last==6 && Slots==7,"TGLStampFixLive layout");
int main() {
 StampState s {};
 assert(!complete(s,1,0x3DD8,0x3E02,false,false));   // first no-channel timeout: wait
 assert(complete(s,1,0x3DD8,0x3E02,false,false));    // second of the same value: complete
 assert(!complete(s,1,0x3DD8,0x3E02,false,false));   // counter restarted after a fix
 for(int k=0;k<5;++k)assert(!complete(s,24,0x14E,0x151,false,true)); // active engine: never
 assert(!complete(s,24,0x14E,0x151,false,false));    // idle again: count restarted
 assert(complete(s,24,0x14E,0x151,false,false));
 assert(!complete(s,25,0x10,0x12,false,false));      // idle strike ...
 assert(!complete(s,25,0x10,0x12,false,true));       // ... an active timeout in between resets it
 assert(!complete(s,25,0x10,0x12,false,false));
 assert(complete(s,25,0x10,0x12,false,false));
 assert(!complete(s,26,0x20,0x21,false,false));      // a new submitted value restarts the count
 assert(!complete(s,26,0x20,0x22,false,false));
 assert(complete(s,26,0x20,0x22,false,false));
 for(int k=0;k<4;++k)assert(!complete(s,2,0x10,0x20,true,false)); // display range: never
 assert(!complete(s,3,0x20,0x20,false,false) && !complete(s,3,0x20,0x20,false,false)); // not behind
 assert(!complete(s,4,0x30,0x20,false,false) && !complete(s,4,0x30,0x20,false,false)); // returned ahead
 assert(!complete(s,5,0xFFFFFFF0u,0x00000002u,false,false));  // wraparound: still behind
 assert(complete(s,5,0xFFFFFFF0u,0x00000002u,false,false));
 assert(!complete(s,64,0,1,false,false) && !complete(s,64,0,1,false,false)); // out of range
 puts("tgl_stampfix: ok");
 return 0;
}
