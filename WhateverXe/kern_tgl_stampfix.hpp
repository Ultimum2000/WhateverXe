// -wex-tgl-stampfix: complete an orphaned stamp when native
// IGAccelEventMachine::eventTimeout (AppleIntelTGLGraphics 16.0.x, 0x15F22)
// returns NULL, i.e. it found no channel to restart (GPURestartSkipped,
// "no channel associated with stamp_idx"). Without this the stamp never
// retires and every waiter (WindowServer included) blocks until a watchdog.
// Ported from the opt-in stamp rule offered in b00t0x/WhateverXe#109
// (SaqibAlMalik, tgl-stability-0.8.2, itself a port of NootedGreen
// XE-STAMPFIX). Only the stamp rule is ported here, not the register
// recovery (-wex-tgl-gpurec).
#ifndef kern_tgl_stampfix_hpp
#define kern_tgl_stampfix_hpp
#include <stdint.h>

namespace TGLStampFix {
constexpr unsigned Stamps=64, StampStride=16; // IGAccelTask::getStamps: 64 x 16 dwords
// TGLStampFixLive = {Revision, counts[Slots]}; decoders index by position.
constexpr uint32_t Revision=1;
enum Count : unsigned {
 Timeouts,   // eventTimeout calls seen
 Restarts,   // native returned a channel (real restart, passed through)
 Skipped,    // native returned NULL
 Fixes,      // stamps completed by the rule
 Declined,   // NULL returns the rule left alone (active engine, display, not behind, ...)
 DisplayHits,// NULL returns inside the display stamp range (never completed)
 Last,       // index<<24 | engine<<16 | (submitted-returned)&0xFFFF of the last fix
 Slots
};
struct StampState {uint32_t value[Stamps]; uint8_t strikes[Stamps];};
inline void forget(StampState &s,unsigned i) {if(i<Stamps)s.strikes[i]=0;}
// true: write returned=submitted and signal. Only an idle engine qualifies
// (getActiveContexts finds none, native reason 4): the second consecutive
// NULL timeout of the same submitted value completes it. An engine with an
// active context (native reason 5) never completes and resets the count:
// that work may be legitimately queued behind a long job. The display stamp
// range (native reason 1) never completes.
inline bool complete(StampState &s,unsigned i,uint32_t returned,uint32_t submitted,bool display,bool engineActive) {
 if(i>=Stamps || display)return false;
 if(engineActive || returned==submitted || static_cast<int32_t>(submitted-returned)<0) {forget(s,i);return false;}
 if(s.value[i]!=submitted) {s.value[i]=submitted;s.strikes[i]=0;}
 if(s.strikes[i]<255)++s.strikes[i];
 const bool done=s.strikes[i]>=2;
 if(done)forget(s,i);
 return done;
}
}
#endif
