"""Compile production qualification and restore wrapper against modeled native calls."""
import tempfile, subprocess, sys
from pathlib import Path
src=Path(sys.argv[1])/'WhateverXe'
s=(src/'kern_xe.cpp').read_text()
code=r'''
#include <cassert>
#include <cstring>
#include <fstream>
#include <vector>
#include <cstdint>
#include "kern_tgl_noposh.hpp"
using mach_vm_address_t=uintptr_t;
alignas(64) uint8_t img[81920],ctx[256],buf[256];
uint8_t *cpu(void*){return img;}
bool nativeOK=true; int seen;
bool copy(void*){seen=ctx[0x6e];return nativeOK;}
uintptr_t tglCPSCPUAddress=(uintptr_t)cpu,tglCPSRestoreCaller=1;
#define FunctionCast(fn,addr) copy
void adlnCaptureOwnedGolden(void*){}
bool tglCPSRestorePointer(void*,uintptr_t){return true;}
bool tglAlderLakeNGoldenRestore(void*){return true;}
'''+s[s.index('bool tglNoPOSHEnabled'):s.index('bool tglCPSSerialize')]+s[s.index('static __attribute__((noinline)) bool tglQualifyNoPOSH'):s.index('// Constructor return is before scheduler submission')]+r'''
int main(int argc,char** argv){
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<char> d((std::istreambuf_iterator<char>(f)),{});
 auto good=[&]{return tglQualifyNoPOSH((uintptr_t)d.data(),d.size());};
 assert(good());
 for(auto i:{0x7bb13,0x7c15e,0x7c421,0x7c919,0x4301f,0xb09a4,0xb0bc0,0xc04a8,0xc0574}){
  d[i]^=1;assert(!good());d[i]^=1;
 }
 *(void**)(ctx+0x98)=buf;*(uint64_t*)(buf+0x20)=sizeof(img);
 auto w=[](int i)->uint32_t&{return *(uint32_t*)(img+i);};
 w(0x1008)=0x2244;w(0x10d4)=0x21b0;w(0x100c)=0x11;w(0x10d8)=123;
 ctx[0x6e]=0x1c;assert(tglCPSRestore(ctx)&&seen==28&&w(0x10d8)==123);
 assert(tglNoPOSHCounts[0]==0);
 tglPOSHObserve=true;
 assert(tglCPSRestore(ctx)&&seen==28&&w(0x10d8)==123&&w(0x100c)==0x11);
 assert(tglNoPOSHCounts[0]==1&&tglNoPOSHCounts[1]==0&&tglNoPOSHCounts[8]==1);
 ctx[0x6e]=12;assert(tglCPSRestore(ctx)&&seen==12&&tglNoPOSHCounts[8]==1);
 ctx[0x6e]=28;
 tglNoPOSHEnabled=true;ctx[0x6c]=1;assert(tglCPSRestore(ctx)&&seen==28&&w(0x10d8)==123);
 ctx[0x6c]=0;nativeOK=false;assert(!tglCPSRestore(ctx)&&seen==12&&w(0x10d8)==123);
 ctx[0x6e]=28;nativeOK=true;assert(tglCPSRestore(ctx)&&seen==12&&w(0x10d8)==0&&w(0x100c)==0x100001);
 w(0x10d4)=0;w(0x10d8)=7;assert(tglCPSRestore(ctx)&&w(0x10d8)==7&&tglNoPOSHCounts[7]==1);
 assert(tglNoPOSHCounts[0]==5&&tglNoPOSHCounts[8]==3&&tglNoPOSHCounts[1]==2);
}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.cpp'
 p.write_text(code)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-I'+str(src),str(p),'-o',t+'/test'],check=True)
 subprocess.run([t+'/test',sys.argv[2]],check=True)
 print('PASS driver admission, nine corruptions, wrapper off/control/suppression/non-render/declined/success/mismatch')
