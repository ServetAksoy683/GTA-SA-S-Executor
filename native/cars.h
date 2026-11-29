#pragma once
#include <string>
// Arac degistirme: CVehicleModelInfo::SetClump'a kanca atar; model yuklenirken
// oyunun DFF/TXD'si yerine disaridan verilen dosyalari kullanir.
namespace cars {
void init(const std::string& baseDir);   // cars/active.cfg'yi okur, cokme isaretine bakar
bool install();                          // kancayi atar (oyun kutuphanesi yukluyken)
void set(int modelId, const std::string& dff, const std::string& txd);   // kalici
void clear(int modelId);
std::string list();                      // "id|dff|txd" satirlari
void tick();                             // guvenlik isaretini zamanla temizler
}
