#include "diag.h"
#include "log.h"
#include <dirent.h>
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace {

std::mutex g_mu;
std::set<std::string> g_seen;
std::vector<std::string> g_pending;
FILE* g_fp = nullptr;
bool g_installed = false;

typedef FILE* (*fopen_t)(const char*, const char*);
typedef int (*open_t)(const char*, int, ...);
typedef int (*stat_t)(const char*, struct stat*);
typedef DIR* (*opendir_t)(const char*);
typedef void* (*assetopen_t)(void*, const char*, int);
fopen_t o_fopen;
open_t o_open;
stat_t o_stat;
opendir_t o_opendir;
assetopen_t o_asset;

bool interesting(const char* p) {
  if (!p || !*p) return false;
  static const char* skip[] = {"/proc", "/sys", "/dev", "/system", "/vendor", "/apex", "/data/app", "/data/dalvik"};
  for (const char* s : skip) if (strncmp(p, s, strlen(s)) == 0) return false;
  return true;
}

void note(const char* kind, const char* path, bool ok) {
  if (!interesting(path)) return;
  std::string line = std::string(kind) + " " + path + (ok ? "  -> OK" : "  -> YOK");
  std::lock_guard<std::mutex> l(g_mu);
  if (g_seen.size() >= 800 || !g_seen.insert(line).second) return;
  if (g_fp) { fputs(line.c_str(), g_fp); fputc('\n', g_fp); fflush(g_fp); }
  else if (g_pending.size() < 800) g_pending.push_back(line);
}

FILE* w_fopen(const char* p, const char* m) {
  FILE* r = o_fopen(p, m);
  note("fopen", p, r != nullptr);
  return r;
}

int w_open(const char* p, int flags, ...) {
  mode_t mode = 0;
  if (flags & O_CREAT) { va_list ap; va_start(ap, flags); mode = (mode_t)va_arg(ap, int); va_end(ap); }
  int r = o_open(p, flags, mode);
  note("open", p, r >= 0);
  return r;
}

int w_stat(const char* p, struct stat* st) {
  int r = o_stat(p, st);
  note("stat", p, r == 0);
  return r;
}

DIR* w_opendir(const char* p) {
  DIR* r = o_opendir(p);
  note("opendir", p, r != nullptr);
  return r;
}

void* w_asset(void* mgr, const char* fn, int mode) {
  void* r = o_asset(mgr, fn, mode);
  note("asset", fn, r != nullptr);
  return r;
}

struct Found { uintptr_t base = 0; const Elf32_Phdr* ph = nullptr; int n = 0; };

int phdrCb(struct dl_phdr_info* info, size_t, void* data) {
  if (info->dlpi_name && strstr(info->dlpi_name, "libGTASA.so")) {
    Found* f = (Found*)data;
    f->base = info->dlpi_addr;
    f->ph = (const Elf32_Phdr*)info->dlpi_phdr;
    f->n = info->dlpi_phnum;
    return 1;
  }
  return 0;
}

void patchSlot(uintptr_t slotAddr, void* wrapper, void** orig) {
  uintptr_t page = slotAddr & ~(uintptr_t)4095;
  mprotect((void*)page, 4096, PROT_READ | PROT_WRITE);
  void** slot = (void**)slotAddr;
  if (!*orig) *orig = *slot;
  *slot = wrapper;
}

}  // namespace

namespace diag {

void init(const std::string& base) {
  std::lock_guard<std::mutex> l(g_mu);
  if (g_fp) return;
  std::string path = base + "/files.txt";
  g_fp = fopen(path.c_str(), "w");     // bizim kendi libc cagrimiz: sarilmis degil
  if (!g_fp) return;
  fputs("# libGTASA'nin acmaya calistigi dosyalar (tekrarsiz). OK = acildi, YOK = bulunamadi\n", g_fp);
  for (auto& s : g_pending) { fputs(s.c_str(), g_fp); fputc('\n', g_fp); }
  fflush(g_fp);
  g_pending.clear();
}

bool installFileProbe() {
  if (g_installed) return true;
  Found f;
  dl_iterate_phdr(phdrCb, &f);
  if (!f.base || !f.ph) { LOGE("diag: libGTASA bulunamadi"); return false; }

  const Elf32_Dyn* dyn = nullptr;
  for (int i = 0; i < f.n; ++i) if (f.ph[i].p_type == PT_DYNAMIC) dyn = (const Elf32_Dyn*)(f.base + f.ph[i].p_vaddr);
  if (!dyn) return false;

  uintptr_t jmprel = 0, symtab = 0, strtab = 0;
  size_t pltrelsz = 0;
  auto fix = [&](uintptr_t v) { return v < f.base ? v + f.base : v; };
  for (const Elf32_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
    if (d->d_tag == DT_JMPREL) jmprel = fix(d->d_un.d_ptr);
    else if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
    else if (d->d_tag == DT_SYMTAB) symtab = fix(d->d_un.d_ptr);
    else if (d->d_tag == DT_STRTAB) strtab = fix(d->d_un.d_ptr);
  }
  if (!jmprel || !symtab || !strtab || !pltrelsz) { LOGE("diag: dinamik tablolar okunamadi"); return false; }

  int patched = 0;
  const Elf32_Rel* rel = (const Elf32_Rel*)jmprel;
  size_t n = pltrelsz / sizeof(Elf32_Rel);
  for (size_t i = 0; i < n; ++i) {
    if (ELF32_R_TYPE(rel[i].r_info) != R_ARM_JUMP_SLOT) continue;
    const Elf32_Sym* sym = (const Elf32_Sym*)symtab + ELF32_R_SYM(rel[i].r_info);
    const char* name = (const char*)strtab + sym->st_name;
    uintptr_t slot = f.base + rel[i].r_offset;
    if (!strcmp(name, "fopen")) { patchSlot(slot, (void*)w_fopen, (void**)&o_fopen); ++patched; }
    else if (!strcmp(name, "open")) { patchSlot(slot, (void*)w_open, (void**)&o_open); ++patched; }
    else if (!strcmp(name, "stat")) { patchSlot(slot, (void*)w_stat, (void**)&o_stat); ++patched; }
    else if (!strcmp(name, "opendir")) { patchSlot(slot, (void*)w_opendir, (void**)&o_opendir); ++patched; }
    else if (!strcmp(name, "AAssetManager_open")) { patchSlot(slot, (void*)w_asset, (void**)&o_asset); ++patched; }
  }
  g_installed = patched > 0;
  LOGI("diag: dosya kaydedici %d giris yamalandi", patched);
  return g_installed;
}

}  // namespace diag
