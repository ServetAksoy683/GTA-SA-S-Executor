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
bool cheat(const char* name);
int cheatCount();
const char* cheatName(int i);
}
