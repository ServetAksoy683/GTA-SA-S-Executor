#pragma once
#include <string>
// Oyun/eklenti icinde bir cokme olursa /sdcard/S-Executor/crash.txt'ye rapor yazar
// (sinyal, adres, fonksiyon adlari, yigin izi, son yapilan islem).
namespace crash {
void install();                         // sinyal yakalayicilari (bir kez)
void setFile(const std::string& path);  // crash.txt yolu
void step(const char* what);            // "son islem" izi (cokmede rapora yazilir)
}
