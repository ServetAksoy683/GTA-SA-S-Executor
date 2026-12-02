#pragma once
#include <string>
// Tani: libGTASA'nin acmaya calistigi dosya yollarini (fopen/open/stat/opendir/AAssetManager_open)
// /sdcard/S-Executor/files.txt'ye yazar. Oyunun Android/data veya texdb'den dosya
// okuyup okumadigini gormek icin. Yalnizca kayit tutar, davranisi degistirmez.
namespace diag {
bool installFileProbe();            // libGTASA'nin GOT girislerini sarar
void init(const std::string& baseDir);
}
