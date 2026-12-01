#pragma once
// Java arayuzunu (gomulu dex) yukler ve baslatir.
namespace ui {
void setVm(void* javaVm);     // JNI_OnLoad(vm) ile kesin JavaVM (temiz APK yolu)
void captureEarly();   // JNI hazirken (Java thread'i) GTASA sinifini yakalamayi dener
void onGameTick();     // oyun thread'inde; ilk cagrida arayuz thread'ini baslatir
}
