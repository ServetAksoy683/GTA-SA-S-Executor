#pragma once
// Minimal ARM32 Thumb inline hook (Dobby'ye bagimli degil).
// target: Thumb fonksiyon adresi (bit0 = 1), 4 bayta hizali olmali.
// expect8: fonksiyonun ilk 8 bayti (surum dogrulamasi icin).
// orig: orijinal fonksiyonu cagirmak icin trampolin adresi yazilir.
bool hookThumb(void* target, void* replacement, void** orig, const unsigned char* expect8);
