// -wex-tgl-vp-gen12 page policy on synthetic pages; with a path argument, also on the
// WhateverXe Graphics 0.4.6 Tahoe AppleIntelTGLGraphicsVADriver (pages are patched in a copy).
#include "kern_tgl_vp_fix.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace TGLVPFix;
static void fillA(uint8_t *p) {memset(p,0xCC,PageSize);memcpy(p+EntryOffset,original,sizeof(original));}
static void fillB(uint8_t *p) {memset(p,0xDD,PageSize);memcpy(p,original2,sizeof(original2));}
static void onlyChanged(const uint8_t *page,const uint8_t *old,size_t at,const uint8_t *rep,size_t n) {
 for(size_t i=0;i<PageSize;++i)assert((i>=at && i<at+n) ? page[i]==rep[i-at] : page[i]==old[i]);
}
int main(int argc,char **argv) {
 assert(!active(Mode::Off) && active(Mode::Gen12));
 uint8_t a[PageSize],b[PageSize],old[PageSize];
 // Off: nothing matches, nothing changes.
 fillA(a);memcpy(old,a,PageSize);assert(inspect(Mode::Off,PageOffset,a)==State::Other && !apply(Mode::Off,PageOffset,a) && !memcmp(old,a,PageSize));
 fillB(b);memcpy(old,b,PageSize);assert(inspect(Mode::Off,PageOffset2,b)==State::Other && !apply(Mode::Off,PageOffset2,b) && !memcmp(old,b,PageSize));
 // Only the two file offsets qualify.
 assert(isPage(PageOffset) && isPage(PageOffset2) && !isPage(PageOffset+PageSize*2) && !isPage(PageOffset+1));
 for(uint64_t o : {0ULL,PageOffset-PageSize,PageOffset2+PageSize,PageOffset+1,PageOffset|(1ULL<<32)}) {
  fillA(a);memcpy(old,a,PageSize);assert(!apply(Mode::Gen12,o,a) && !memcmp(old,a,PageSize));}
 // The whole entry across both pages, nothing else.
 fillA(a);memcpy(old,a,PageSize);assert(apply(Mode::Gen12,PageOffset,a));onlyChanged(a,old,EntryOffset,gen12Entry4,sizeof(original));
 fillB(b);memcpy(old,b,PageSize);assert(apply(Mode::Gen12,PageOffset2,b));onlyChanged(b,old,0,gen12Entry4+sizeof(original),SecondSize);
 assert(inspect(Mode::Gen12,PageOffset,a)==State::Patched && inspect(Mode::Gen12,PageOffset2,b)==State::Patched);
 assert(!apply(Mode::Gen12,PageOffset,a) && !apply(Mode::Gen12,PageOffset2,b));
 // Any foreign byte leaves the page untouched.
 for(size_t i=0;i<sizeof(original);i+=7) {fillA(a);a[EntryOffset+i]^=0x5A;memcpy(old,a,PageSize);
  assert(inspect(Mode::Gen12,PageOffset,a)==State::Other && !apply(Mode::Gen12,PageOffset,a) && !memcmp(old,a,PageSize));}
 for(size_t i=0;i<SecondSize;i+=5) {fillB(b);b[i]^=0x5A;memcpy(old,b,PageSize);
  assert(inspect(Mode::Gen12,PageOffset2,b)==State::Other && !apply(Mode::Gen12,PageOffset2,b) && !memcmp(old,b,PageSize));}
 assert(inspect(Mode::Gen12,PageOffset,nullptr)==State::Other && !apply(Mode::Gen12,PageOffset,nullptr));
 uint8_t hash[20];memcpy(hash,identity,20);assert(target(hash) && !target(nullptr));
 for(auto &x : hash) {x^=1;assert(!target(hash));x^=1;}
 // _cs_validate_page entry: native prologue, a chainable long route, nothing else.
 uint8_t code[sizeof(validatePrefix)];memcpy(code,validatePrefix,sizeof(code));
 assert(entryFor(code)==Entry::Native && entryFor(nullptr)==Entry::Unknown);
 code[0]=0xFF;code[1]=0x25;assert(entryFor(code)==Entry::Chained);
 code[0]=0xE9;assert(entryFor(code)==Entry::Unknown);
 memcpy(code,validatePrefix,sizeof(code));code[sizeof(code)-1]^=1;assert(entryFor(code)==Entry::Unknown);
 // Encodings: Gen11 original starts with an uncompacted mov; the translation ends in zero padding.
 assert(original[0]==0x01);
 for(size_t i=1928;i<EntrySize;++i)assert(gen12Entry4[i]==0);
 if(argc>1) {
  FILE *f=fopen(argv[1],"rb");assert(f);std::vector<uint8_t> d(PageOffset2+PageSize);
  assert(fread(d.data(),1,d.size(),f)==d.size());fclose(f);
  assert(inspect(Mode::Gen12,PageOffset,d.data()+PageOffset)==State::Original && inspect(Mode::Gen12,PageOffset2,d.data()+PageOffset2)==State::Original);
  assert(apply(Mode::Gen12,PageOffset,d.data()+PageOffset) && apply(Mode::Gen12,PageOffset2,d.data()+PageOffset2));
  assert(!memcmp(d.data()+PageOffset+EntryOffset,gen12Entry4,EntrySize));
  puts("VA driver pages: originals matched, translation placed at 0x762ab0 in a copy");
 }
 puts("tgl_vp_fix: all checks passed");
}
