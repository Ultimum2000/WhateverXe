// Tiger Lake hibernation (S4) resume park.
//
// After a hibernation resume, the boot firmware and boot.efi have relit the
// internal eDP panel on pipe A (8-bit GOP surface) to show the resume preview.
// The restored kernel's native display resume expects the display to be off,
// as after an S3 power loss, and briefly scans out garbage while it fights the
// firmware state. Park exactly that one firmware scanout first, in the Linux
// disable order (intel_disable_transcoder / ddi post-disable): planes, pipe,
// scalers, transcoder function, DP transport + DDI buffer, transcoder clock,
// DDB. Panel power, backlight, PLLs and power wells stay with the native path.
//
// Port of Display13ResumePark from the XPS 13 Plus 9320 hibernation branch
// (WhateverXe issue #78) to the Tiger Lake (display 12) register layout:
// no CMTG and no DPT/GGTT mode bit on this display generation.
//
// Anything other than one enabled DP SST scanout on pipe A from an 8-bit
// XRGB8888 primary plane (the firmware surface; macOS runs this panel at
// 10 bits), without PSR, is refused without writes. There is no rollback: a
// park that stops midway leaves pipe A partly disabled, which the native
// resume then reprograms from scratch.
#ifndef KERN_TGL_RESUME_PARK_HPP
#define KERN_TGL_RESUME_PARK_HPP
#include <stdint.h>
#include "kern_xelp_gop_stop.hpp"
namespace TGLResumePark {
enum class Status : uint32_t {Complete,Topology,Readback,Timeout,PeerChanged,Denied,NotFirmwareSurface};
struct Result {
    Status status {Status::Topology};
    uint32_t stage {},writes {},port {UINT32_MAX},lastReg {},expected {},observed {};
    uint32_t conf {},trans {},buffer {},clock {},transport {},planes {},planeCtl {};
};
constexpr uint32_t Enable=0x80000000U;
constexpr uint32_t PipeConfA=0x70008,TransDDIFuncA=0x60400,DPTPCtlA=0x60540,TransClkSelA=0x46140;
constexpr uint32_t PSRControlA=0x60800,PSR2ControlA=0x60900,CursorCtlA=0x70080,FrameCountA=0x70040;
constexpr uint32_t PowerWellDriver=0x45404;
// PLANE_CTL source pixel format, bits 27:24 on display 11+.
constexpr uint32_t PlaneFormatMask=0x0F000000U,PlaneFormatXRGB8888=0x04000000U;
inline uint32_t planeCtl(unsigned n){return 0x70180+0x100*n;}
inline uint32_t planeSurf(unsigned n){return 0x7019C+0x100*n;}
inline uint32_t ddiBuf(unsigned port){return 0x64000+0x100*port;}
// Write allowlist: exactly the registers park() writes.
inline bool allowed(uint32_t r) {
    static constexpr uint32_t list[] {0x70180,0x7019C,PipeConfA,0x68170,0x68174,0x68180,0x68270,0x68274,0x68280,
        TransDDIFuncA,0x64000,0x64100,0x64200,DPTPCtlA,TransClkSelA,0x7027C,0x7037C,0x7017C};
    for(auto a:list)if(a==r)return true;
    return false;
}
// Read-only qualification.
template<class IO> bool qualify(IO &io,Result &r) {
    r.status=Status::Topology;
    // Pipes/transcoders B and C must be off: only the firmware preview runs.
    for(unsigned p=1;p<3;++p) {
        const auto conf=io.read(PipeConfA+0x1000*p),trans=io.read(TransDDIFuncA+0x1000*p);
        if(conf==UINT32_MAX || trans==UINT32_MAX || (conf&0xC0000000U) || (trans&Enable))return false;
    }
    r.conf=io.read(PipeConfA);r.trans=io.read(TransDDIFuncA);
    if(r.conf==UINT32_MAX || r.trans==UINT32_MAX || (r.conf&0xC0000000U)!=0xC0000000U || !(r.trans&Enable))return false;
    // TGL_TRANS_DDI_SELECT_PORT bits 30:27 = port+1; mode bits 26:24 = 2 (DP SST).
    const auto selector=(r.trans>>27)&15,mode=(r.trans>>24)&7;
    if(selector<1 || selector>3 || mode!=2)return false;
    r.port=selector-1;
    r.buffer=io.read(ddiBuf(r.port));r.clock=io.read(TransClkSelA);r.transport=io.read(DPTPCtlA);
    if(r.buffer==UINT32_MAX || !(r.buffer&Enable) || r.clock==UINT32_MAX || (r.clock>>28)!=r.port+1 ||
       r.transport==UINT32_MAX)return false;
    // No PSR exit sequence here: refuse an enabled PSR or PSR2 on transcoder A.
    static constexpr uint32_t psr[] {PSRControlA,PSR2ControlA};
    for(auto reg:psr) {
        const auto v=io.read(reg);
        if(v==UINT32_MAX || (v&Enable))return false;
    }
    const auto cursor=io.read(CursorCtlA);
    if(cursor==UINT32_MAX || (cursor&63))return false;
    for(unsigned n=0;n<7;++n) {
        const auto ctl=io.read(planeCtl(n));
        if(ctl==UINT32_MAX)return false;
        if(ctl&Enable)r.planes|=1U<<n;
    }
    if(!(r.planes&1) || (r.planes&~1U))return false; // Firmware presents one primary plane.
    r.planeCtl=io.read(planeCtl(0));
    // The firmware/boot.efi surface is 8-bit XRGB8888. A 10-bit macOS scanout
    // is never parked, whatever calls this later in the same wake.
    if((r.planeCtl&PlaneFormatMask)!=PlaneFormatXRGB8888){r.status=Status::NotFirmwareSurface;return false;}
    return true;
}
template<class IO> Result park(IO &io) {
    Result r;
    if(!qualify(io,r))return r;
    const auto power=io.read(PowerWellDriver);
    if(power==UINT32_MAX){r.status=Status::Readback;return r;}
    // Nothing else may change display power while this transaction runs.
    auto stable=[&]{return io.read(PowerWellDriver)==power;};
    auto write=[&](uint32_t reg,uint32_t value) {
        if(!io.write(reg,value)) {r.status=Status::Denied;r.lastReg=reg;return false;}
        ++r.writes;io.read(reg);return true;
    };
    auto wait=[&](uint32_t reg,uint32_t mask,uint32_t expected) {
        r.lastReg=reg;r.expected=expected;
        return XELPGOP::poll(io,stable,[&](uint32_t v){return (v&mask)==expected;},reg,r.observed,r.status,Status::PeerChanged);
    };
    // 1. Primary plane off, latched by a surface write; drain two real frames.
    r.stage=1;
    const auto frames=io.read(FrameCountA),surface=io.read(planeSurf(0));
    if(!write(planeCtl(0),r.planeCtl&~Enable) || !write(planeSurf(0),surface))return r;
    uint32_t after=0;
    if(!XELPGOP::poll(io,stable,[&](uint32_t v){return uint32_t(v-frames)>=2 && uint32_t(v-frames)<0x10000000U;},
        FrameCountA,after,r.status,Status::PeerChanged,false))return r;
    if(!wait(planeCtl(0),Enable,0))return r;
    // 2. Pipe/transcoder A off; wait for the state bit.
    r.stage=2;if(!write(PipeConfA,r.conf&~Enable))return r;
    if(!wait(PipeConfA,0xC0000000U,0))return r;
    // 3. Detach enabled pipe A scalers (firmware may scale the GOP mode).
    r.stage=3;
    for(unsigned scaler=0;scaler<2;++scaler) {
        const auto base=0x68170+0x100*scaler;const auto sctl=io.read(base+0x10);
        if(sctl==UINT32_MAX){r.status=Status::Readback;return r;}
        if(sctl&Enable) {
            if(!write(base+0x10,0) || !write(base,0) || !write(base+4,0))return r;
            if(!wait(base+0x10,UINT32_MAX,0) || !wait(base,UINT32_MAX,0) || !wait(base+4,UINT32_MAX,0))return r;
        }
    }
    // 4. Transcoder function off (DDI select and mode cleared).
    r.stage=4;
    if(!write(TransDDIFuncA,r.trans&~(Enable|(15U<<27)|(7U<<24))))return r;
    if(!wait(TransDDIFuncA,Enable,0))return r;
    // 5. DP transport and DDI buffer off, buffer idle.
    r.stage=5;
    if(!XELPGOP::stopBuffer(write,wait,0,ddiBuf(r.port),r.buffer,r.transport,true))return r;
    // 6. Transcoder clock select off.
    r.stage=6;if(!write(TransClkSelA,r.clock&0x0FFFFFFFU))return r;
    if(!wait(TransClkSelA,UINT32_MAX,r.clock&0x0FFFFFFFU))return r;
    // 7. Release pipe A DDB allocations (the native resume rebuilds them).
    r.stage=7;if(!write(0x7027C,0) || !write(0x7037C,0) || !write(0x7017C,0))return r;
    if(!wait(0x7027C,UINT32_MAX,0) || !wait(0x7037C,UINT32_MAX,0) || !wait(0x7017C,UINT32_MAX,0))return r;
    r.stage=8;r.status=Status::Complete;return r;
}
}
#endif
