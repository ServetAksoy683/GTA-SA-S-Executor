#include "ui_bridge.h"
#include <jni.h>
#include <dlfcn.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <cstdio>
#include <string>
#include "log.h"
#include "lua_engine.h"
#include "payload.h"

namespace {

JavaVM* g_vm = nullptr;
jclass g_gtasaCls = nullptr;     // global ref
jfieldID g_selfFid = nullptr;    // GTASA.gtasaSelf
std::atomic<bool> g_started{false};

bool checkEx(JNIEnv* env, const char* what) {
  if (!env->ExceptionCheck()) return false;
  jthrowable ex = env->ExceptionOccurred();
  env->ExceptionClear();
  std::string msg = "?";
  if (ex) {
    jclass tc = env->FindClass("java/lang/Throwable");
    jmethodID ts = tc ? env->GetMethodID(tc, "toString", "()Ljava/lang/String;") : nullptr;
    if (ts) {
      jstring s = (jstring)env->CallObjectMethod(ex, ts);
      if (env->ExceptionCheck()) {
        env->ExceptionClear();
      } else if (s) {
        const char* c = env->GetStringUTFChars(s, nullptr);
        if (c) { msg = c; env->ReleaseStringUTFChars(s, c); }
        env->DeleteLocalRef(s);
      }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (tc) env->DeleteLocalRef(tc);
    env->DeleteLocalRef(ex);
  }
  LOGE("JNI hata (%s): %s", what, msg.c_str());
  return true;
}

std::string jstr(JNIEnv* env, jstring s) {
  if (!s) return "";
  const char* c = env->GetStringUTFChars(s, nullptr);
  std::string r = c ? c : "";
  if (c) env->ReleaseStringUTFChars(s, c);
  return r;
}

JavaVM* findVm() {
  typedef jint (*GetVMs_t)(JavaVM**, jsize, jsize*);
  JavaVM* vm = nullptr;
  jsize n = 0;
  void* p = dlsym(RTLD_DEFAULT, "JNI_GetCreatedJavaVMs");
  if (!p) { void* h = dlopen("libnativehelper.so", RTLD_NOW); if (h) p = dlsym(h, "JNI_GetCreatedJavaVMs"); }
  if (!p) { void* h = dlopen("libart.so", RTLD_NOW); if (h) p = dlsym(h, "JNI_GetCreatedJavaVMs"); }
  if (p && ((GetVMs_t)p)(&vm, 1, &n) == JNI_OK && n > 0 && vm) return vm;

  void* g = dlopen("libGTASA.so", RTLD_NOW | RTLD_NOLOAD);   // libGTASA GetJavaVM'i disa aciyor
  if (g) {
    typedef JavaVM* (*GetJavaVM_t)();
    GetJavaVM_t f = (GetJavaVM_t)dlsym(g, "GetJavaVM");
    if (f) { vm = f(); if (vm) return vm; }
  }
  return nullptr;
}

JNIEnv* currentEnv() {
  if (!g_vm) g_vm = findVm();
  if (!g_vm) return nullptr;
  JNIEnv* env = nullptr;
  if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) == JNI_OK) return env;
  return nullptr;
}

void captureClass(JNIEnv* env) {
  if (g_gtasaCls) return;
  jclass c = env->FindClass("com/rockstargames/gtasa/GTASA");
  if (checkEx(env, "FindClass GTASA") || !c) return;
  jfieldID f = env->GetStaticFieldID(c, "gtasaSelf", "Lcom/rockstargames/gtasa/GTASA;");
  if (checkEx(env, "gtasaSelf") || !f) { env->DeleteLocalRef(c); return; }
  g_selfFid = f;
  g_gtasaCls = (jclass)env->NewGlobalRef(c);
  env->DeleteLocalRef(c);
  LOGI("UI: GTASA sinifi yakalandi");
}

// ---- Java -> native ----
void JNICALL n_run(JNIEnv* env, jclass, jstring name, jstring code) {
  lua_engine::runString(jstr(env, code), jstr(env, name));
}
void JNICALL n_runFile(JNIEnv* env, jclass, jstring path) {
  lua_engine::runFile(jstr(env, path));
}
jstring JNICALL n_baseDir(JNIEnv* env, jclass) {
  return env->NewStringUTF(lua_engine::baseDir().c_str());
}
void JNICALL n_log(JNIEnv* env, jclass, jstring msg) {
  LOGI("[ui] %s", jstr(env, msg).c_str());
}

bool writeDex(const std::string& path) {
  unlink(path.c_str());
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return false;
  size_t w = fwrite(kUiDex, 1, kUiDexLen, f);
  fclose(f);
  chmod(path.c_str(), 0444);   // Android 14+: dex salt-okunur olmali
  return w == kUiDexLen;
}

bool loadAndStart(JNIEnv* env, jobject activity) {
  jclass actCls = env->GetObjectClass(activity);
  jclass fileCls = env->FindClass("java/io/File");
  jmethodID mCache = env->GetMethodID(actCls, "getCodeCacheDir", "()Ljava/io/File;");
  jmethodID mAbs = env->GetMethodID(fileCls, "getAbsolutePath", "()Ljava/lang/String;");
  jmethodID mCL = env->GetMethodID(actCls, "getClassLoader", "()Ljava/lang/ClassLoader;");
  if (checkEx(env, "yontem arama")) return false;

  jobject cacheDir = env->CallObjectMethod(activity, mCache);
  if (checkEx(env, "getCodeCacheDir") || !cacheDir) return false;
  jstring cachePathJ = (jstring)env->CallObjectMethod(cacheDir, mAbs);
  if (checkEx(env, "getAbsolutePath") || !cachePathJ) return false;
  std::string cache = jstr(env, cachePathJ);

  std::string dexPath = cache + "/sexecutor_ui.dex";
  if (!writeDex(dexPath)) { LOGE("UI: dex yazilamadi: %s", dexPath.c_str()); return false; }

  jobject parent = env->CallObjectMethod(activity, mCL);
  if (checkEx(env, "getClassLoader")) return false;

  jclass dclCls = env->FindClass("dalvik/system/DexClassLoader");
  jmethodID dclInit = env->GetMethodID(dclCls, "<init>",
      "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/ClassLoader;)V");
  if (checkEx(env, "DexClassLoader sinifi")) return false;
  jstring jDex = env->NewStringUTF(dexPath.c_str());
  jobject loader = env->NewObject(dclCls, dclInit, jDex, cachePathJ, (jstring) nullptr, parent);
  if (checkEx(env, "DexClassLoader olusturma") || !loader) return false;

  jclass clCls = env->FindClass("java/lang/ClassLoader");
  jmethodID mLoad = env->GetMethodID(clCls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
  if (checkEx(env, "loadClass yontemi")) return false;

  jstring nNative = env->NewStringUTF("com.sexecutor.Native");
  jclass nativeCls = (jclass)env->CallObjectMethod(loader, mLoad, nNative);
  if (checkEx(env, "Native sinifi") || !nativeCls) return false;

  JNINativeMethod methods[] = {
      {(char*)"run", (char*)"(Ljava/lang/String;Ljava/lang/String;)V", (void*)n_run},
      {(char*)"runFile", (char*)"(Ljava/lang/String;)V", (void*)n_runFile},
      {(char*)"baseDir", (char*)"()Ljava/lang/String;", (void*)n_baseDir},
      {(char*)"log", (char*)"(Ljava/lang/String;)V", (void*)n_log},
  };
  if (env->RegisterNatives(nativeCls, methods, 4) != 0) { checkEx(env, "RegisterNatives"); return false; }

  jstring nUi = env->NewStringUTF("com.sexecutor.UI");
  jclass uiCls = (jclass)env->CallObjectMethod(loader, mLoad, nUi);
  if (checkEx(env, "UI sinifi") || !uiCls) return false;
  jmethodID start = env->GetStaticMethodID(uiCls, "start", "(Landroid/app/Activity;)V");
  if (checkEx(env, "UI.start") || !start) return false;
  env->CallStaticVoidMethod(uiCls, start, activity);
  if (checkEx(env, "UI.start cagrisi")) return false;
  return true;
}

void* uiThread(void*) {
  if (!g_vm) g_vm = findVm();
  if (!g_vm) { LOGE("UI: JavaVM bulunamadi"); return nullptr; }
  JNIEnv* env = nullptr;
  if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) { LOGE("UI: thread baglanamadi"); return nullptr; }
  if (!g_gtasaCls) {
    LOGE("UI: GTASA sinifi yakalanamadi, arayuz acilamiyor");
    g_vm->DetachCurrentThread();
    return nullptr;
  }
  jobject activity = nullptr;
  for (int i = 0; i < 900 && !activity; ++i) {      // en fazla ~90 sn bekle
    activity = env->GetStaticObjectField(g_gtasaCls, g_selfFid);
    if (!activity) usleep(100 * 1000);
  }
  if (!activity) {
    LOGE("UI: GTASA.gtasaSelf bos kaldi");
  } else {
    usleep(2500 * 1000);   // oyun arayuzunun oturmasini bekle
    bool ok = loadAndStart(env, activity);
    LOGI("UI baslatma: %s", ok ? "OK" : "BASARISIZ");
  }
  g_vm->DetachCurrentThread();
  return nullptr;
}

}  // namespace

namespace ui {

void captureEarly() {
  if (kUiDexLen == 0) return;
  JNIEnv* env = currentEnv();
  if (env) captureClass(env);
}

void onGameTick() {
  if (g_started.load(std::memory_order_relaxed)) return;
  if (g_started.exchange(true)) return;
  if (kUiDexLen == 0) { LOGE("UI: arayuz payload'i bu derlemede yok"); return; }
  JNIEnv* env = currentEnv();
  if (env) captureClass(env);
  pthread_t t;
  pthread_create(&t, nullptr, uiThread, nullptr);
  pthread_detach(t);
}

}  // namespace ui
