// wexgt= decisions against an independent transcription of i915 (torvalds/linux 741be8d29b7e,
// drivers/gpu/drm/i915/gt/intel_rps.c, MIT): function and field names are kept as in Linux.
#include "kern_tgl_gtclock.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
using namespace TGLGTClock;
typedef int64_t s64;typedef uint8_t u8;
namespace linux_ref {
struct rps {
 u8 cur_freq,last_freq,min_freq_softlimit,max_freq_softlimit,max_freq,min_freq,idle_freq,efficient_freq,rp0_freq;
 int last_adj;s64 pm_timestamp;unsigned pm_interval;bool active;s64 stats[6];unsigned writes;u8 reg;
};
static void gen6_rps_set(rps *r,u8 val) {r->reg=val;++r->writes;}
static void rps_set(rps *r,u8 val) {if(val==r->last_freq)return;gen6_rps_set(r,val);r->last_freq=val;}
static void intel_rps_set(rps *r,u8 val) {if(r->active)rps_set(r,val);r->cur_freq=val;}
static void intel_rps_enable(rps *r) {r->last_freq=-1;rps_set(r,r->min_freq);r->cur_freq=r->min_freq;}
static void intel_rps_unpark(rps *r,s64 now) {
 r->active=true;intel_rps_set(r,std::clamp(r->cur_freq,r->min_freq_softlimit,r->max_freq_softlimit));
 r->pm_timestamp=now-r->pm_timestamp;r->pm_interval=1;
}
static void intel_rps_park(rps *r,s64 now) {
 if(!r->active)return;
 r->active=false;r->pm_timestamp=now-r->pm_timestamp;
 if(r->last_freq<=r->idle_freq)return;
 rps_set(r,r->idle_freq);
 int adj=r->last_adj;if(adj<0)adj*=2;else adj=-2;
 r->last_adj=adj;r->cur_freq=std::max<int>(r->cur_freq+adj,r->min_freq);
 if(r->cur_freq<r->efficient_freq) {r->cur_freq=r->efficient_freq;r->last_adj=0;}
}
enum {UP=1,DOWN=2};
static void rps_work(rps *r,int pm_iir) {
 int adj=r->last_adj,new_freq=r->cur_freq;
 if(pm_iir&UP) {if(adj>0)adj*=2;else adj=1;if(new_freq>=r->max_freq_softlimit)adj=0;}
 else {if(adj<0)adj*=2;else adj=-1;if(new_freq<=r->min_freq_softlimit)adj=0;}
 new_freq=std::clamp<int>(new_freq+adj,r->min_freq_softlimit,r->max_freq_softlimit);
 intel_rps_set(r,new_freq);r->last_adj=adj;
}
static unsigned rps_timer(rps *r,const uint64_t *total,s64 timestamp) {
 s64 max_busy[3]={};
 for(int e=0;e<6;++e) {
  s64 busy=total[e]-r->stats[e];r->stats[e]=total[e];
  for(int i=0;i<3;++i)if(busy>max_busy[i])std::swap(busy,max_busy[i]);
 }
 s64 last=r->pm_timestamp;r->pm_timestamp=timestamp;
 if(!r->active)return 0;
 s64 dt=timestamp-last,busy=max_busy[0];
 for(int i=1;i<3;++i) {if(!max_busy[i])break;busy+=max_busy[i]/(1<<i);}
 int iir=0;
 if(100*busy>95*dt && r->cur_freq<r->max_freq_softlimit) {iir=UP;r->pm_interval=1;}
 else if(100*busy<85*dt && r->cur_freq>r->min_freq_softlimit) {iir=DOWN;r->pm_interval=1;}
 else r->last_adj=0;
 unsigned armed=r->pm_interval;r->pm_interval=std::min(r->pm_interval*2,20u);
 if(iir)rps_work(r,iir);
 return armed;
}
}
static void limits() {
 RPS r;
 assert(r.init((2U<<16)|(8U<<8)|27,8U<<8)); // this G8: RPn 100, RPe 400, RP0 1350 MHz
 assert(mhz(r.min)==100 && mhz(r.rpe)==400 && mhz(r.max)==1350 && mhz(r.idle)==100);
 assert(frequency(r.max)==0x28800000 && requested(0x28800000)==r.max && mhz(66)==1100);
 for(uint32_t bad : {0U,UINT32_MAX,27U,(27U<<16)|27,(30U<<16)|27,(2U<<16)|85}) {RPS b;assert(!b.init(bad,8U<<8));}
 RPS e;assert(e.init((2U<<16)|27,0) && e.rpe==e.min);assert(e.init((2U<<16)|27,UINT32_MAX) && e.rpe==e.min);
 assert(e.init((2U<<16)|27,99U<<8) && e.rpe==e.max);
}
static void mediaPG() {
 assert(vcsFromFuse(0x000E00FA)==5 && mediaMask(5)==0x19E); // issue #292, TGL 9A49
 assert(mediaMask(1)==0x1E && mediaMask(4)==0x186 && !mediaMask(0));
 assert(!vcsFromFuse(0) && !vcsFromFuse(UINT32_MAX) && !vcsFromFuse(0xFF));
 for(uint32_t f=0;f<0x100;++f)assert(!(mediaMask(vcsFromFuse(0xE0000|f))&RenderPG));
}
static void fuzz(unsigned seed) {
 std::mt19937 g(seed);auto pick=[&](unsigned n){return g()%n;};
 const uint32_t lo=1+pick(8),hi=lo+1+pick(70),e=pick(90);
 RPS a;assert(a.init((lo<<16)|hi,e<<8) == (hi*3<255));if(hi*3>=255)return;
 linux_ref::rps b {};b.max_freq=b.rp0_freq=b.max_freq_softlimit=hi*3;b.min_freq=b.min_freq_softlimit=b.idle_freq=lo*3;
 b.efficient_freq=std::clamp(e*3,lo*3,hi*3);b.cur_freq=b.efficient_freq;b.last_freq=255;
 uint64_t now=1000000000ULL+g(),total[6] {};uint32_t reg=0;unsigned writes=0;
 auto wrote=[&](bool w) {if(w) {reg=a.last;++writes;}};
 wrote(a.enable());linux_ref::intel_rps_enable(&b);
 unsigned load=pick(101);
 for(int step=0;step<400;++step) {
  const unsigned op=pick(40);
  if(!pick(25))load=pick(101);
  if(!a.active) {now+=pick(30000000);wrote(a.unpark(now));linux_ref::intel_rps_unpark(&b,now);}
  else if(op<2) {
   const uint64_t d=pick(1000000);now+=d;total[0]+=d*load/100;
   wrote(a.park(now));linux_ref::intel_rps_park(&b,now);
  } else if(op==2) { // sysfs-style limit change; i915 clamps the current request at once
   const uint32_t top=std::clamp<uint32_t>(pick(90),a.min,a.max);
   if(top!=b.max_freq_softlimit) {b.max_freq_softlimit=top;linux_ref::intel_rps_set(&b,std::clamp(b.cur_freq,b.min_freq_softlimit,b.max_freq_softlimit));}
   wrote(a.limit(top));
  } else {
   const uint64_t d=1+pick(20000000);now+=d;
   for(int i=0;i<6;++i)total[i]+=d*(i ? load*pick(3)/(i*2) : load)/100;
   uint32_t interval=99;wrote(a.timer(total,now,interval));
   assert(interval==linux_ref::rps_timer(&b,total,now));
  }
  assert(a.cur==b.cur_freq && a.last==b.last_freq && a.lastAdj==b.last_adj && a.active==b.active);
  assert(reg==b.reg && writes==b.writes && a.pmInterval==b.pm_interval);
  assert(reg>=a.min && reg<=a.max);
 }
}
static void ramp() {
 // Full load from the parked state reaches RP0 within 10 ms; idle parks at RPn.
 RPS r;assert(r.init((2U<<16)|27,8U<<8));r.enable();
 uint64_t now=5000000000ULL,busy[6] {};r.unpark(now);
 // i915 returns early from a park at RPn, so the resume point stays there until a first step up.
 r.park(now+=100000);assert(r.last==r.min && r.cur==r.min);
 r.unpark(now+=1000000);uint32_t first=0;busy[0]+=1100000;assert(r.timer(busy,now+=1000000,first) && first==1 && r.last>r.min);
 r.park(now+=100000);assert(r.last==r.min && r.cur==r.rpe);
 r.unpark(now+=1000000);assert(mhz(r.last)==400);
 unsigned ms=0;uint32_t next=1;
 while(r.last<r.max) {now+=next*1000000ULL;busy[0]+=next*1000000ULL;ms+=next;r.timer(busy,now,next);assert(ms<10);}
 for(int i=0;i<10;++i) {now+=next*1000000ULL;busy[0]+=next*1000000ULL;r.timer(busy,now,next);assert(r.last==r.max);}
 assert(next==BusyMaxEI && r.busyPct==100 && r.mode==HighPower);
 // Half load steps down to the floor, never below RPn.
 for(int i=0;i<60;++i) {now+=next*1000000ULL;busy[0]+=next*500000ULL;r.timer(busy,now,next);assert(r.last>=r.min);}
 assert(r.last==r.min && r.mode==LowPower);
 Engine e;e.in(100);e.in(150);assert(e.busy(200)==100);e.out(250);e.out(300);assert(e.busy(999)==150);
}
int main() {
 limits();mediaPG();ramp();
 assert(peakLimitMSR(0x806C1) && peakLimitMSR(0x806C2) && !peakLimitMSR(0x806D1) && !peakLimitMSR(0x706E5) && !peakLimitMSR(0x906A3));
 for(unsigned s=1;s<=4000;++s)fuzz(s);
 puts("GT clock: i915 model equivalence, limits, ramp and media PG mask passed");
}
