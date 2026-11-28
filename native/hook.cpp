#include "hook.h"
#include "log.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

// Strateji: hedefin ilk 8 baytini (konumdan bagimsiz talimatlar) trampolin'e kopyala,
// trampolin sonuna "ldr.w pc,[pc,#0] ; .word hedef+8|1" ekle.
// Hedefin basina da ayni "ldr.w pc,[pc,#0] ; .word replacement|1" yaz.
static const uint32_t kLdrPc = 0xf000f8dfu;   // bytes: df f8 00 f0 = ldr.w pc,[pc,#0]

bool hookThumb(void* target, void* replacement, void** orig, const unsigned char* expect8) {
  uintptr_t t = (uintptr_t)target;
  if (!(t & 1)) { LOGE("hook: hedef Thumb degil (%p)", target); return false; }
  uintptr_t a = t & ~(uintptr_t)1;
  if (a & 3) { LOGE("hook: hedef 4 bayta hizali degil (%p)", (void*)a); return false; }

  if (memcmp((const void*)a, expect8, 8) != 0) {
    const unsigned char* p = (const unsigned char*)a;
    LOGE("hook: ilk baytlar beklenenle uyusmuyor (farkli oyun surumu?): "
         "%02x %02x %02x %02x %02x %02x %02x %02x",
         p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    return false;
  }

  uint8_t* tr = (uint8_t*)mmap(nullptr, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (tr == MAP_FAILED) { LOGE("hook: trampolin icin mmap basarisiz"); return false; }

  memcpy(tr, (const void*)a, 8);
  *(uint32_t*)(tr + 8)  = kLdrPc;
  *(uint32_t*)(tr + 12) = (uint32_t)((a + 8) | 1);
  __builtin___clear_cache((char*)tr, (char*)tr + 16);

  uintptr_t ps = (uintptr_t)sysconf(_SC_PAGESIZE);
  uintptr_t start = a & ~(ps - 1);
  uintptr_t end = ((a + 7) & ~(ps - 1)) + ps;
  if (mprotect((void*)start, end - start, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
    LOGE("hook: mprotect basarisiz");
    return false;
  }
  // once literal, sonra talimat: yarim yazilmis hali kimse calistirmasin
  *(volatile uint32_t*)(a + 4) = (uint32_t)((uintptr_t)replacement | 1);
  __sync_synchronize();
  *(volatile uint32_t*)(a) = kLdrPc;
  __builtin___clear_cache((char*)a, (char*)a + 8);
  mprotect((void*)start, end - start, PROT_READ | PROT_EXEC);

  *orig = (void*)((uintptr_t)tr | 1);
  return true;
}
