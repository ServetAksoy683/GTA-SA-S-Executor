#include "cars.h"
#include "crash.h"
#include "hook.h"
#include "log.h"
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

namespace {

struct Entry { std::string dff, txd; };
struct RwMem { unsigned char* start; unsigned len; };

std::mutex g_mu;
std::map<int, Entry> g_map;
std::string g_cfg, g_mark;
bool g_inited = false;
double g_markSince = 0;

typedef void* (*RwStreamOpen_t)(int, int, const void*);
typedef int   (*RwStreamClose_t)(void*, void*);
typedef int   (*RwStreamFindChunk_t)(void*, unsigned, unsigned*, unsigned*);
typedef void* (*RpClumpStreamRead_t)(void*);
typedef void* (*RwTexDictStreamRead_t)(void*);
typedef void* (*RwTexDictGetCurrent_t)();
typedef int   (*RpClumpDestroy_t)(void*);
typedef int   (*RwTexDictDestroy_t)(void*);
typedef void* (*RwTexDictFind_t)(void*, const char*);
typedef void* (*RwTexDictAdd_t)(void*, void*);
typedef void* (*RwTexDictRemove_t)(void*);
typedef void* (*RwTexDictForAll_t)(const void*, void* (*)(void*, void*), void*);
typedef int   (*RwTextureDestroy_t)(void*);
typedef void  (*SetClump_t)(void*, void*);
typedef void  (*ColSetModelInfo_t)(void*);   // CCollisionPlugin::SetModelInfo(CClumpModelInfo*)

RwStreamOpen_t fOpen;
RwStreamClose_t fClose;
RwStreamFindChunk_t fFindChunk;
RpClumpStreamRead_t fClumpRead;
RwTexDictStreamRead_t fTxdRead;
RwTexDictGetCurrent_t fGetCurrent;
RpClumpDestroy_t fClumpDestroy;
RwTexDictDestroy_t fTxdDestroy;
RwTexDictFind_t fFindTex;
RwTexDictAdd_t fAddTex;
RwTexDictRemove_t fRemoveTex;
RwTexDictForAll_t fForAll;
RwTextureDestroy_t fTexDestroy;
ColSetModelInfo_t fColSetModel;
void** g_modelPtrs = nullptr;
SetClump_t g_origSetClump = nullptr;

double nowSec() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

bool readAll(const std::string& path, std::vector<unsigned char>& out) {
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) return false;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n <= 0) { fclose(f); return false; }
  out.resize((size_t)n);
  size_t r = fread(out.data(), 1, (size_t)n, f);
  fclose(f);
  return r == (size_t)n;
}

void* collectCb(void* tex, void* data) {
  ((std::vector<void*>*)data)->push_back(tex);
  return tex;   // null donersek dongu durur
}

// Dosyadaki dokulari modelin mevcut doku sozlugune ekler (ayni isimliler yerine gecer).
bool mergeTxd(void* curDict, const std::string& path) {
  std::vector<unsigned char> buf;
  if (!readAll(path, buf)) return false;
  RwMem m{buf.data(), (unsigned)buf.size()};
  void* st = fOpen(3 /*memory*/, 1 /*read*/, &m);
  if (!st) return false;
  void* ours = nullptr;
  if (fFindChunk(st, 0x16 /*texdictionary*/, nullptr, nullptr)) ours = fTxdRead(st);
  RwMem tmp{nullptr, 0};
  fClose(st, &tmp);
  if (!ours) return false;

  std::vector<void*> texs;
  fForAll(ours, collectCb, &texs);
  for (void* t : texs) {
    const char* name = (const char*)t + 0x10;      // RwTexture::name
    void* old = fFindTex(curDict, name);
    if (old) fRemoveTex(old);   // yok etme: orijinal klibin referanslari kalabilir (sizdirmak guvenli)
    fAddTex(curDict, t);
  }
  fTxdDestroy(ours);   // bosalan sozluk
  return true;
}

void* loadClump(const std::string& path) {
  std::vector<unsigned char> buf;
  if (!readAll(path, buf)) return nullptr;
  RwMem m{buf.data(), (unsigned)buf.size()};
  void* st = fOpen(3, 1, &m);
  if (!st) return nullptr;
  void* clump = nullptr;
  if (fFindChunk(st, 0x10 /*clump*/, nullptr, nullptr)) clump = fClumpRead(st);
  RwMem tmp{nullptr, 0};
  fClose(st, &tmp);
  return clump;
}

void markStart() {
  std::lock_guard<std::mutex> l(g_mu);
  g_markSince = nowSec();
  if (access(g_mark.c_str(), F_OK) != 0) {
    FILE* f = fopen(g_mark.c_str(), "w");
    if (f) { fputs("1", f); fclose(f); }
  }
}

void hook_SetClump(void* thiz, void* clump) {
  if (g_modelPtrs && clump && g_inited) {
    int id = -1;
    for (int i = 400; i <= 611; ++i) if (g_modelPtrs[i] == thiz) { id = i; break; }
    Entry e;
    bool have = false;
    if (id >= 0) {
      std::lock_guard<std::mutex> l(g_mu);
      auto it = g_map.find(id);
      if (it != g_map.end()) { e = it->second; have = true; }
    }
    if (have) {
      markStart();
      crash::step("cars: model degisimi basladi");
      void* cur = fGetCurrent();
      if (!e.txd.empty()) {
        if (!cur) LOGE("cars: aktif doku sozlugu yok, TXD atlandi (model %d)", id);
        else {
          crash::step("cars: TXD birlestiriliyor");
          LOGI("cars: model %d TXD birlestiriliyor", id);
          if (!mergeTxd(cur, e.txd)) LOGE("cars: TXD okunamadi: %s", e.txd.c_str());
        }
      }
      crash::step("cars: DFF okunuyor");
      LOGI("cars: model %d DFF okunuyor", id);
      // Oyun kendi yuklemesinde okumadan once bunu yapip sonra sifirliyor. Yapmazsak DFF icindeki
      // carpisma verisi SetColModel'i bos "this" ile cagirir ve oyun coker (crash.txt).
      fColSetModel(thiz);
      void* repl = loadClump(e.dff);
      fColSetModel(nullptr);
      if (repl) {
        clump = repl;   // orijinal klibi yok etmiyoruz (cagiran hala kullaniyor olabilir)
        crash::step("cars: orijinal SetClump cagriliyor");
        LOGI("cars: model %d yeni klip hazir, SetClump cagriliyor", id);
      } else {
        LOGE("cars: DFF okunamadi: %s", e.dff.c_str());
      }
    }
  }
  g_origSetClump(thiz, clump);
}

void saveLocked() {
  FILE* f = fopen(g_cfg.c_str(), "w");
  if (!f) { LOGE("cars: active.cfg yazilamadi"); return; }
  for (auto& kv : g_map) fprintf(f, "%d|%s|%s\n", kv.first, kv.second.dff.c_str(), kv.second.txd.c_str());
  fclose(f);
}

}  // namespace

namespace cars {

void init(const std::string& base) {
  std::lock_guard<std::mutex> l(g_mu);
  if (g_inited) return;
  std::string dir = base + "/cars";
  mkdir(dir.c_str(), 0777);
  g_cfg = dir + "/active.cfg";
  g_mark = dir + "/.applying";
  g_inited = true;

  if (access(g_mark.c_str(), F_OK) == 0) {
    // Onceki acilista degisim tamamlanmadan oyun kapandi: guvenlik icin hepsini pasife al.
    unlink(g_mark.c_str());
    std::string dis = g_cfg + ".disabled";
    rename(g_cfg.c_str(), dis.c_str());
    LOGE("cars: onceki acilis araba degisimi sirasinda kapanmis, tum arabalar pasife alindi");
    return;
  }
  FILE* f = fopen(g_cfg.c_str(), "r");
  if (!f) return;
  char line[2048];
  while (fgets(line, sizeof line, f)) {
    std::string s = line;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    size_t a = s.find('|');
    size_t b = a == std::string::npos ? a : s.find('|', a + 1);
    if (a == std::string::npos || b == std::string::npos) continue;
    int id = atoi(s.substr(0, a).c_str());
    if (id < 400 || id > 611) continue;
    g_map[id] = Entry{s.substr(a + 1, b - a - 1), s.substr(b + 1)};
  }
  fclose(f);
  LOGI("cars: %d aktif arac", (int)g_map.size());
}

bool install() {
  void* g = dlopen("libGTASA.so", RTLD_NOW | RTLD_NOLOAD);
  if (!g) return false;
  auto S = [&](const char* n) { void* p = dlsym(g, n); if (!p) LOGE("cars: sembol yok: %s", n); return p; };
  fOpen = (RwStreamOpen_t)S("_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv");
  fClose = (RwStreamClose_t)S("_Z13RwStreamCloseP8RwStreamPv");
  fFindChunk = (RwStreamFindChunk_t)S("_Z17RwStreamFindChunkP8RwStreamjPjS1_");
  fClumpRead = (RpClumpStreamRead_t)S("_Z17RpClumpStreamReadP8RwStream");
  fTxdRead = (RwTexDictStreamRead_t)S("_Z25RwTexDictionaryStreamReadP8RwStream");
  fGetCurrent = (RwTexDictGetCurrent_t)S("_Z25RwTexDictionaryGetCurrentv");
  fClumpDestroy = (RpClumpDestroy_t)S("_Z14RpClumpDestroyP7RpClump");
  fTxdDestroy = (RwTexDictDestroy_t)S("_Z22RwTexDictionaryDestroyP15RwTexDictionary");
  fFindTex = (RwTexDictFind_t)S("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
  fAddTex = (RwTexDictAdd_t)S("_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture");
  fRemoveTex = (RwTexDictRemove_t)S("_Z28RwTexDictionaryRemoveTextureP9RwTexture");
  fForAll = (RwTexDictForAll_t)S("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_");
  fTexDestroy = (RwTextureDestroy_t)S("_Z16RwTextureDestroyP9RwTexture");
  fColSetModel = (ColSetModelInfo_t)S("_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo");
  g_modelPtrs = (void**)S("_ZN10CModelInfo16ms_modelInfoPtrsE");
  void* target = S("_ZN17CVehicleModelInfo8SetClumpEP7RpClump");
  if (!fOpen || !fClose || !fFindChunk || !fClumpRead || !fTxdRead || !fGetCurrent || !fClumpDestroy ||
      !fColSetModel || !fTxdDestroy || !fFindTex || !fAddTex || !fRemoveTex || !fForAll || !fTexDestroy || !g_modelPtrs || !target) {
    return false;
  }
  // SetClump ilk 8 bayt: push {r4-r7,lr}; add r7,sp,#12; str.w r8,[sp,#-4]!
  static const unsigned char kExpect[8] = {0xf0, 0xb5, 0x03, 0xaf, 0x4d, 0xf8, 0x04, 0x8d};
  bool ok = hookThumb(target, (void*)hook_SetClump, (void**)&g_origSetClump, kExpect);
  LOGI("cars: SetClump kancasi: %s", ok ? "OK" : "BASARISIZ");
  return ok;
}

void set(int id, const std::string& dff, const std::string& txd) {
  if (id < 400 || id > 611) return;
  std::lock_guard<std::mutex> l(g_mu);
  if (!g_inited) return;
  g_map[id] = Entry{dff, txd};
  saveLocked();
  LOGI("cars: model %d aktif: %s", id, dff.c_str());
}

void clear(int id) {
  std::lock_guard<std::mutex> l(g_mu);
  if (!g_inited) return;
  g_map.erase(id);
  saveLocked();
  LOGI("cars: model %d pasif", id);
}

std::string list() {
  std::lock_guard<std::mutex> l(g_mu);
  std::string r;
  for (auto& kv : g_map) r += std::to_string(kv.first) + "|" + kv.second.dff + "|" + kv.second.txd + "\n";
  return r;
}

void tick() {
  std::lock_guard<std::mutex> l(g_mu);
  if (g_markSince > 0 && nowSec() - g_markSince > 20.0) {   // 20 sn sorunsuz gectiyse isareti kaldir
    unlink(g_mark.c_str());
    g_markSince = 0;
  }
}

}  // namespace cars
