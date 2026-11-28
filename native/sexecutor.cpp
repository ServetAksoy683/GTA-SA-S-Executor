// S-Executor giris noktasi: libGTASA.so yuklenince CGame::Process'e hook atar,
// her karede Lua motorunu calistirir.
#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <atomic>
#include "game.h"
#include "lua_engine.h"
#include "log.h"

extern "C" int DobbyHook(void* address, void* replace_func, void** origin_func);

namespace {

void (*orig_CGame_Process)() = nullptr;

void hook_CGame_Process() {
  if (orig_CGame_Process) orig_CGame_Process();
  lua_engine::tick();
}

void* bootThread(void*) {
  int tries = 0;
  while (!game::init()) {            // libGTASA yuklenene kadar bekle (en fazla ~2 dk)
    usleep(100 * 1000);
    if (++tries > 1200) { LOGE("libGTASA.so bulunamadi"); return nullptr; }
  }
  if (!lua_engine::init()) { LOGE("lua_engine baslatilamadi"); return nullptr; }

  void* target = game::gameProcessAddr();
  int r = DobbyHook(target, (void*)hook_CGame_Process, (void**)&orig_CGame_Process);
  LOGI("CGame::Process hook sonucu: %d (orig=%p)", r, (void*)orig_CGame_Process);
  return nullptr;
}

std::atomic<bool> g_started{false};

void boot() {
  if (g_started.exchange(true)) return;
  pthread_t t;
  pthread_create(&t, nullptr, bootThread, nullptr);
  pthread_detach(t);
}

}  // namespace

// Hem System.loadLibrary (JNI_OnLoad) hem de DT_NEEDED (constructor) ile yuklenebilir.
__attribute__((constructor)) static void sexecutor_ctor() { boot(); }

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
  boot();
  return JNI_VERSION_1_6;
}
