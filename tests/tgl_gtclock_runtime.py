#!/usr/bin/env python3
"""Run the production wexgt= adapter against modeled MMIO, forcewake, clock and thread calls."""
from pathlib import Path
import subprocess, tempfile

root = Path(__file__).resolve().parents[1]
source = (root/'WhateverXe/kern_xe.cpp').read_text()
begin = source.index('namespace {\nstruct WEXGTState {')
body = source[begin:source.index('bool XE::installTGLCSB12(', begin)]
# The call sites: before the native handler, before reinitialisation, TGL GT2 only.
consume = source[source.index('void XE::wrapTGLCSBProcess('):]
assert consume.index('wexGTContext(io.engine,!event.to.idle())') < consume.index('tglCSBMethods[handler](streamer,&entry)')
for name, wake in [('Wake', 'true'), ('Reset', 'false')]:
    text = source[source.index('void XE::wrapTGLCSB'+name+'('):]
    assert text.index('wexGTRestart(streamer,'+wake+');') < text.index('tglCSBInitialize(streamer);')
assert 'if(XELP::tigerLakeGT2Device(xeProfile.identity))wexGTArm();' in source
assert 'const uint32_t encoded=wexGTAnswer(cap);' in source
# A forward declaration inside the anonymous namespace names another function: the kext
# would link with undefined symbols and fail to load, which no CPU test can notice.
for name in ['static uint32_t wexGTAnswer(uint32_t cap);', 'static void wexGTArm();']:
    at = source.index(name)
    assert source.count(name) == 1 and 'namespace' not in source[source.rindex('#include', 0, at):at].replace('inside the namespace below', '')

code = r'''
#include "kern_tgl_gtclock.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
#define arrsize(a) (sizeof(a)/sizeof((a)[0]))
#define IOMalloc malloc
#define IOFree(p,n) free(p)
static uint64_t clockNs=1000000000ULL;
static uint64_t wexRecNow() {return clockNs+=200;}
// Register file. The GT is reachable while a context runs or forcewake is held.
static uint8_t *barMemory;static bool running;static int wakes[3];static uint64_t wakeCalls;
struct Trap {uint32_t offset;};
static std::map<uint32_t,uint32_t> regs;static std::vector<std::pair<uint32_t,uint32_t>> writes;
static unsigned violations;
static bool alwaysOn(uint32_t r) {return r>=0x130000;}
static bool awakeGT() {return running || wakes[2]>0;}
static int lockDepth;
struct IOSimpleLock {};
static IOSimpleLock *IOSimpleLockAlloc() {return new IOSimpleLock;}
static int IOSimpleLockLockDisableInterrupt(IOSimpleLock *) {assert(!lockDepth++);return 1;}
static void IOSimpleLockUnlockEnableInterrupt(IOSimpleLock *,int) {assert(!--lockDepth);}
typedef void *thread_call_param_t;typedef struct Call {void (*fn)(void *,void *);uint64_t at;} *thread_call_t;
#define THREAD_CALL_PRIORITY_KERNEL 0
#define THREAD_CALL_OPTIONS_ONCE 0
static Call call;
static thread_call_t thread_call_allocate_with_options(void (*fn)(void *,void *),void *,int,int) {call={fn,0};return &call;}
static void thread_call_enter(thread_call_t c) {assert(!lockDepth);c->at=1;}
static void thread_call_enter_delayed(thread_call_t c,uint64_t at) {assert(!lockDepth);c->at=at;}
static void nanoseconds_to_absolutetime(uint64_t ns,uint64_t *abs) {*abs=ns;}
static uint32_t bootArg;
static bool PE_parse_boot_argn(const char *n,void *p,size_t s) {assert(!strcmp(n,"wexgt") && s==4);if(!bootArg)return false;memcpy(p,&bootArg,4);return true;}
struct OSSerialize {std::vector<uint8_t> d;};
struct OSData {std::vector<uint8_t> d;static OSData *withBytes(const void *p,size_t n) {auto o=new OSData;auto b=static_cast<const uint8_t *>(p);o->d.assign(b,b+n);return o;}
 bool serialize(OSSerialize *s) {s->d=d;return true;}void release() {delete this;}};
struct OSSerializer {static OSSerializer *forTarget(void *,bool (*)(void *,void *,OSSerialize *)) {return new OSSerializer;}void release() {delete this;}};
struct IORegistryEntry {static IORegistryEntry *getRegistryRoot() {static IORegistryEntry e;return &e;}template<class T> void setProperty(const char *,T) {}};
static uintptr_t tglOriginalPMNotify=1;static bool tglCSB12Enabled=true;
static struct {void *owner;bool startupDone;} tglHost;
static volatile uint8_t *tglHostBase() {return tglHost.owner ? barMemory : nullptr;}
static struct {void *streamer;} tglCSBEngines[6];
static void fw(void *owner,bool on,unsigned domains) {
 assert(!lockDepth && owner==tglHost.owner);++wakeCalls;
 for(int i=0;i<3;++i)if(domains&(1U<<i)) {wakes[i]+=on ? 1 : -1;assert(wakes[i]>=0);}
}
static void (*tglCSBForceWake[2])(void *,bool,unsigned) {fw,fw};
static uint32_t cpu=0x806C1; // i7-1185G7
static uint32_t ackValue() {return wakes[2] ? 1 : 0;}
static uint32_t modelRead(uint32_t r) {
 if(r==0x130044)return ackValue();
 if(!alwaysOn(r) && !awakeGT()) {++violations;return 0;}
 return regs[r];
}
static void modelWrite(uint32_t r,uint32_t v) {
 if(r!=0xA008 && !awakeGT())++violations; // only 0xA008 is shadowed
 regs[r]=v;writes.push_back({r,v});
}
''' + body.replace('return *reinterpret_cast<volatile uint32_t *>(bar+reg);', 'return modelRead(reg);') \
         .replace('*reinterpret_cast<volatile uint32_t *>(bar+reg)=v;', 'modelWrite(reg,v);') \
         .replace('uint32_t lo,hi;asm volatile("rdmsr" : "=a"(lo),"=d"(hi) : "c"(msr));return static_cast<uint64_t>(hi)<<32|lo;', 'if(msr==0x601)assert(cpu==0x806C1);return msr;') \
         .replace('uint32_t a=1,b,c=0,d;asm volatile("cpuid" : "+a"(a),"=b"(b),"+c"(c),"=d"(d));return a;', 'return cpu;') + r'''
using namespace TGLGTClock;
static void run() {if(call.at && (call.at==1 || clockNs>=call.at)) {call.at=0;call.fn(nullptr,nullptr);}}
static void advance(uint64_t ns) {const auto end=clockNs+ns;while(call.at && (call.at==1 || call.at<=end)) {if(call.at>clockNs)clockNs=call.at;run();}if(clockNs<end)clockNs=end;}
static void event(unsigned e,bool busy) {
 static bool on[6];on[e]=busy;bool any=false;for(bool b : on)any|=b;
 if(busy)running=true;wexGTContext(e,busy);running=any;
}
static uint64_t slot(Slot s) {OSSerialize o;assert(wexGTSerialize(nullptr,nullptr,&o) && o.d.size()==Slots*8);uint64_t v;memcpy(&v,o.d.data()+s*8,8);return v;}
static size_t count(uint32_t r) {size_t n=0;for(auto &w : writes)n+=w.first==r;return n;}
static uint32_t ask() {const uint32_t v=wexGTAnswer(0x28800000);if(wexGT.args&ArgRPS)regs[0xA008]=v;return v;} // Apple writes the answer
int main(int,char **argv) {
 barMemory=static_cast<uint8_t *>(malloc(16));bootArg=atoi(argv[1]);
 regs={{0xA008,0x28800000},{0xA00C,0x28800000},{0xA024,0x400},{0xA070,0},{0xA210,4},{0xA0C4,0},{0xA0C8,0x19},{0x9140,0xE00FA},
  {0x145998,(2U<<16)|(8U<<8)|27},{0x145EF0,8U<<8},{0x1381B4,66U<<11},{0x1459A0,0x00DD8070},{0x1459A4,0x00428168},{0x145938,0xA0E03},{0x1459B0,0x348},{0x1381A8,0x01000100}};
 const auto initial=regs;
 for(int i=0;i<6;++i)tglCSBEngines[i].streamer=barMemory+i;
 wexGTArm();
 const bool rps=bootArg&1,pg=bootArg&2,any=bootArg&7;
 assert(bool(wexGT.ready)==any);
 // Before the accelerator is up nothing is touched.
 tglHost.owner=barMemory;event(0,true);advance(5000000);event(0,false);advance(5000000);
 assert(writes.empty() && !wakeCalls && ask()==0x28800000);
 tglHost.startupDone=true;clockNs+=2000000000ULL;
 event(0,true);advance(50000000); // 50 ms of full render load
 assert(!violations);
 if(!any) {assert(writes.empty() && !wakeCalls && ask()==0x28800000);puts("off ok");return 0;}
 assert(slot(FWOk)==1 && slot(RegLimit)==0x01000100);
 assert(slot(RaplLimit)==0x0042816800DD8070ULL && slot(RaplUnit)==0xA0E03 && slot(MSRRaplLimit)==0x610 && slot(PeakLimit)==0x348 && slot(MSRPeakLimit)==0x601);
 cpu=0x806D1;clockNs+=1100000000ULL;event(0,true);advance(1000000);assert(slot(MSRPeakLimit)==0 && slot(PeakLimit)==0x348);cpu=0x806C1; // H series: MSR left alone
 if(pg) {
  assert(regs[0xA210]==0x19E && regs[0xA0C4]==0x19 && slot(PGBefore)==4 && slot(PGMask)==0x19E && slot(PGReadbackOk)==1 && count(0xA210)==1);
  advance(3000000000ULL);event(0,true);advance(1000000);assert(count(0xA210)==1 && slot(PGLost)==0); // once while it holds
  regs[0xA210]=5;clockNs+=1100000000ULL;event(0,true);advance(1000000); // Apple rewrites it; bit 0 stays as Apple set it
  assert(regs[0xA210]==0x19F && slot(PGLost)==1);regs[0xA210]=4;
  wexGTRestart(tglCSBEngines[0].streamer,false);event(0,true);advance(1000000);
  assert(regs[0xA210]==0x19E && slot(PGLost)==1 && slot(ResetsSeen)==1); // explained by the reset
  for(uint32_t bad : {0U,UINT32_MAX,0xE00FFU}) {
   regs[0x9140]=bad;regs[0xA210]=4;const auto n=writes.size();clockNs+=1100000000ULL;event(0,true);advance(100000);
   assert(regs[0xA210]==4 && slot(PGSkipReason)==PGFuse && !slot(PGReadbackOk));for(size_t i=n;i<writes.size();++i)assert(writes[i].first==0xA008);
  }
  regs[0x9140]=0xE00FA;
 } else assert(!count(0xA210) && !count(0xA0C4) && regs[0xA210]==4);
 if(!rps) {
  assert(!count(0xA008) && ask()==0x28800000);
  event(0,false);advance(100000000);const auto w=wakeCalls;advance(5000000000ULL);assert(wakeCalls==w && !call.at && !violations);
  assert(wakes[0]==0 && wakes[1]==0 && wakes[2]==0);
  for(auto &r : initial)if(!pg)assert(regs[r.first]==r.second);
  puts(pg ? "media PG ok" : "observe ok");return 0;
 }
 assert(slot(Enables)==1 && mhz(requested(regs[0xA008]))==1350 && ask()==0x28800000);
 // Idle: parked at RPn, then no timer, no forcewake, no register access.
 event(0,false);advance(1000000);
 assert(mhz(requested(regs[0xA008]))==100 && !slot(Active) && slot(ReqMHz)==100 && !slot(ParkReadbackBad) && !call.at);
 {const auto w=wakeCalls;const auto n=writes.size();advance(10000000000ULL);assert(wakeCalls==w && writes.size()==n);}
 // A submission unparks before Apple writes the answer.
 {const auto v=ask();assert(mhz(requested(v))>=400 && slot(Active)==1 && call.at>1);}
 event(0,true);advance(30000000);assert(mhz(requested(regs[0xA008]))==1350);
 // A query without work does not keep the GPU clocked up.
 event(0,false);advance(1000000);ask();advance(3000000);assert(!slot(Active) && mhz(requested(regs[0xA008]))==100);
 // Light periodic load (2 ms of 16.7 ms): the request falls back between frames.
 for(int f=0;f<60;++f) {ask();event(0,true);advance(2000000);event(0,false);advance(14700000);assert(mhz(requested(regs[0xA008]))==100);}
 // Video only (no render submission, no query) still unparks.
 event(2,true);advance(30000000);assert(mhz(requested(regs[0xA008]))==1350);
 // Foreign writes are detected, counted and corrected; a late answer is not foreign.
 const auto foreign=slot(Foreign),stale=slot(Stale);
 regs[0xA008]=10U<<23;advance(21000000);assert(mhz(requested(regs[0xA008]))==1350 && slot(Foreign)==foreign+1 && slot(ForeignLast)==10U<<23 && slot(Stale)==stale);
 // Apple's cap is the upper limit, at once.
 assert(wexGTAnswer(30U<<23)==30U<<23);advance(40000000);assert(requested(regs[0xA008])==30 && slot(SoftMax)==30);
 ask();advance(40000000);assert(mhz(requested(regs[0xA008]))==1350);
 // Somebody changes RP_CONTROL: counted once, never written back.
 assert(slot(ControlChanges)==0);
 regs[0xA024]=0x592;for(int i=0;i<3;++i) {clockNs+=1100000000ULL;event(2,true);advance(1000000);}assert(regs[0xA024]==0x592 && slot(ControlChanges)==1);
 // GPU reset: the request is written again. Wake: enabled again after Apple's init.
 wexGTRestart(tglCSBEngines[2].streamer,false);regs[0xA008]=0;event(2,true);advance(30000000);assert(mhz(requested(regs[0xA008]))==1350 && slot(Enables)==1);
 event(2,false);advance(1000000);
 for(auto &e : tglCSBEngines)wexGTRestart(e.streamer,true);
 regs[0xA008]=0x28800000;regs[0xA210]=4;regs[0xA0C4]=0;
 event(0,true);advance(50000000);assert(slot(Enables)==2 && slot(WakesSeen)==1 && mhz(requested(regs[0xA008]))==1350);
 if(pg)assert(regs[0xA210]==0x19E && regs[0xA0C4]==0x19);
 event(0,false);advance(1000000);assert(mhz(requested(regs[0xA008]))==100);
 assert(!violations && !wakes[0] && !wakes[1] && !wakes[2] && !call.at);
 for(auto &w : writes)assert(w.first==0xA008 || (pg && (w.first==0xA210 || w.first==0xA0C4))); // nothing else, ever
#ifdef DEBUG
 OSSerialize o;assert(wexGTLogSerialize(nullptr,nullptr,&o) && o.d.size()==8+1024*24);uint64_t n;memcpy(&n,o.d.data(),8);assert(n>50);
#endif
 puts(pg ? "scaling + media PG ok" : "scaling ok");
}
'''
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory)
    (path/'test.cpp').write_text(code)
    for debug in [False, True]:
        exe = path/('debug' if debug else 'release')
        subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-Wno-unused-function',
                        '-I'+str(root/'WhateverXe'), str(path/'test.cpp'), '-o', str(exe)]+(['-DDEBUG'] if debug else []), check=True)
        for mask in ['0', '1', '2', '3', '4', '8']:
            subprocess.run([str(exe), mask], check=True)
print('GT clock adapter passed')
