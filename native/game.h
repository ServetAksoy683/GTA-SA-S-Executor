#pragma once
// libGTASA.so (v2.00, ARM32) disa acik sembollerini dlsym ile bulur.
namespace game {
bool init();                    // libGTASA yuklendiyse sembolleri cozer
void* gameProcessAddr();        // CGame::Process adresi (hook noktasi)
bool playerReady();
bool setWanted(int level);      // 0..6
bool giveWeapon(int weaponId, unsigned ammo);
bool setAmmo(int weaponId, unsigned ammo);
bool addMoney(long amount);     // 250.000'lik adimlarla
bool spawnCar(int model);       // 400..611
bool getSpeed(float out[3]);    // oyuncunun (arac icindeyse aracin) hizi
bool setSpeed(float x, float y, float z);
bool getPos(float out[3]);
bool teleport(float x, float y, float z);   // oyuncuyu isinla (aracta degilken)
bool inCar();                   // oyuncu bir aracin icinde mi
bool getHeading(float* h);      // radyan
bool cheat(const char* name);
int cheatCount();
const char* cheatName(int i);
}
