// Copyright (c) 2026 b00t0x. BSD-3-Clause.
// -wex-tgl-vp-gen12: the VA driver file and its signature are never changed. The kernel
// validates each executable page against the signature when it is first used; the two
// pages of VP entry 4 are then replaced in memory, so library validation keeps working.
#include "kern_tgl_vp_fix.hpp"
#include "kern_xe.hpp"
#include <Headers/kern_api.hpp>
#include <IOKit/IORegistryEntry.h>
#include <libkern/c++/OSSerialize.h>

namespace {
using Validate=void (*)(void *,void *,uint64_t,const void *,int *,int *,int *);
Validate originalValidate;
int (*getCDHash)(void *,int64_t,uint8_t *,uint8_t *);
TGLVPFix::Mode mode=TGLVPFix::Mode::Off;
// revision, hook (1 active, 2 symbol missing, 3 unknown function entry, 4 route failed),
// page 0x762000 patched, page 0x763000 patched, pages seen already patched,
// matching pages refused (signature or validation), other pages at those offsets.
uint32_t state[7] {1};
void count(unsigned i) {__atomic_fetch_add(&state[i],1U,__ATOMIC_RELAXED);}
bool serialize(void *,void *,OSSerialize *serializer) {
 uint32_t out[arrsize(state)];
 for(unsigned i=0;i<arrsize(state);++i)out[i]=__atomic_load_n(&state[i],__ATOMIC_RELAXED);
 auto data=OSData::withBytes(out,sizeof(out));if(!data)return false;
 const bool ok=data->serialize(serializer);data->release();return ok;
}
void validatePage(void *vnode,void *pager,uint64_t offset,const void *data,int *validated,int *tainted,int *nx) {
 originalValidate(vnode,pager,offset,data,validated,tainted,nx);
 if(!vnode || !data || !TGLVPFix::isPage(offset))return;
 auto page=static_cast<uint8_t *>(const_cast<void *>(data));
 const auto found=TGLVPFix::inspect(mode,offset,page);
 if(found==TGLVPFix::State::Other) {count(6);return;}
 if(found==TGLVPFix::State::Patched) {count(4);return;}
 uint8_t hash[20] {},type=0;
 if(!validated || !tainted || !*validated || *tainted || getCDHash(vnode,static_cast<int64_t>(offset),hash,&type) ||
    !TGLVPFix::target(hash)) {count(5);return;}
 if(TGLVPFix::apply(mode,offset,page))count(offset==TGLVPFix::PageOffset ? 2 : 3);
}
}

void tglVPFixProcessKernel(KernelPatcher &patcher) {
 if(!checkKernelArgument("-wex-tgl-vp-gen12"))return;
 mode=TGLVPFix::Mode::Gen12;
 getCDHash=reinterpret_cast<decltype(getCDHash)>(patcher.solveSymbol(KernelPatcher::KernelID,"_ubc_cs_getcdhash"));
 patcher.clearError();
 const auto validate=patcher.solveSymbol(KernelPatcher::KernelID,"_cs_validate_page");
 patcher.clearError();
 uint32_t hook=2;
 if(getCDHash && validate) {
  hook=3;
  if(TGLVPFix::entryFor(reinterpret_cast<const uint8_t *>(validate))!=TGLVPFix::Entry::Unknown) {
   KernelPatcher::RouteRequest route {"_cs_validate_page",validatePage,originalValidate};
   // Long on purpose: a short route here would make the next plugin's route panic.
   hook=patcher.routeMultipleLong(KernelPatcher::KernelID,&route,1) ? 1 : 4;
   patcher.clearError();
  }
 }
 __atomic_store_n(&state[1],hook,__ATOMIC_RELEASE);
 SYSLOG("wex","TGL VP entry 4 Gen12 hook=%u",hook);
 if(auto live=OSSerializer::forTarget(nullptr,serialize)) {
  IORegistryEntry::getRegistryRoot()->setProperty("WEXTGLVPFix",live);live->release();
 }
}
