// S-Executor giris noktasi: libGTASA.so yuklenince CGame::Process'e hook atar,
// her karede Lua motorunu calistirir.
#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <atomic>
#include "game.h"
#include "cars.h"
#include "crash.h"
#include "diag.h"
#include "hook.h"
#include "lua_engine.h"
#include "ui_bridge.h"
#include "log.h"

namespace {

void (*orig_CGame_Process)() = nullptr;

void hook_CGame_Process() {
  if (orig_CGame_Process) orig_CGame_Process();
  ui::onGameTick();
  lua_engine::tick();
}

void* bootThread(void*) {
  int tries = 0;
  while (!game::init()) {            // libGTASA yuklenene kadar bekle (en fazla ~2 dk)
    usleep(100 * 1000);
    if (++tries > 1200) { LOGE("libGTASA.so bulunamadi"); return nullptr; }
  }
  lua_engine::init();   // basarisizsa (izin yok) tick icinde tekrar denenir

  void* target = game::gameProcessAddr();
  // libGTASA v2.00 CGame::Process ilk 8 bayt: push {r4-r7,lr}; add r7,sp,#12; str.w fp,[sp,#-4]!
  static const unsigned char kExpect[8] = {0xf0, 0xb5, 0x03, 0xaf, 0x4d, 0xf8, 0x04, 0xbd};
  bool ok = hookThumb(target, (void*)hook_CGame_Process, (void**)&orig_CGame_Process, kExpect);
  LOGI("CGame::Process hook: %s (orig=%p)", ok ? "OK" : "BASARISIZ", (void*)orig_CGame_Process);
  if (ok) cars::install();
  diag::installFileProbe();
  return nullptr;
}

std::atomic<bool> g_started{false};

void boot() {
  if (g_started.exchange(true)) return;
  crash::install();
  ui::captureEarly();
  pthread_t t;
  pthread_create(&t, nullptr, bootThread, nullptr);
  pthread_detach(t);
}

}  // namespace

// Hem System.loadLibrary (JNI_OnLoad) hem de DT_NEEDED (constructor) ile yuklenebilir.
__attribute__((constructor)) static void sexecutor_ctor() { boot(); }

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
  ui::setVm(vm);        // System.loadLibrary("sexecutor") ile yuklendiyse kesin JavaVM + dogru class loader
  ui::captureEarly();
  boot();
  return JNI_VERSION_1_6;
}
