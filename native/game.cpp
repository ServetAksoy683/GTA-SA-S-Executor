#include "game.h"
#include "log.h"
#include <dlfcn.h>
#include <cstring>

namespace {

void* g_lib = nullptr;
bool g_resolved = false;

typedef void* (*FindPlayerPed_t)(int);
typedef void (*SetWanted_t)(void*, int);
typedef int (*GiveWeapon_t)(void*, int, unsigned, bool);
typedef void (*SetAmmo_t)(void*, int, unsigned);
typedef void (*VoidFn_t)();
typedef void (*VehicleCheat_t)(int);

FindPlayerPed_t pFindPlayerPed = nullptr;
SetWanted_t     pSetWanted     = nullptr;
GiveWeapon_t    pGiveWeapon    = nullptr;
SetAmmo_t       pSetAmmo       = nullptr;
VehicleCheat_t  pVehicleCheat  = nullptr;
VoidFn_t        pMoneyCheat    = nullptr;
void*           g_gameProcess  = nullptr;

void* sym(const char* name) {
  void* p = dlsym(g_lib, name);
  if (!p) LOGE("sembol bulunamadi: %s", name);
  return p;
}

struct CheatDef { const char* name; const char* mangled; };
const CheatDef kCheats[] = {
  {"weapons1",          "_ZN6CCheat12WeaponCheat1Ev"},
  {"weapons2",          "_ZN6CCheat12WeaponCheat2Ev"},
  {"weapons3",          "_ZN6CCheat12WeaponCheat3Ev"},
  {"weapons4",          "_ZN6CCheat12WeaponCheat4Ev"},
  {"moneyArmourHealth", "_ZN6CCheat22MoneyArmourHealthCheatEv"},
  {"wantedUp",          "_ZN6CCheat18WantedLevelUpCheatEv"},
  {"wantedDown",        "_ZN6CCheat20WantedLevelDownCheatEv"},
  {"adrenaline",        "_ZN6CCheat15AdrenalineCheatEv"},
  {"stamina",           "_ZN6CCheat12StaminaCheatEv"},
  {"weaponSkills",      "_ZN6CCheat17WeaponSkillsCheatEv"},
  {"vehicleSkills",     "_ZN6CCheat18VehicleSkillsCheatEv"},
  {"muscle",            "_ZN6CCheat11MuscleCheatEv"},
  {"fat",               "_ZN6CCheat8FatCheatEv"},
  {"skinny",            "_ZN6CCheat11SkinnyCheatEv"},
  {"sunny",             "_ZN6CCheat17SunnyWeatherCheatEv"},
  {"cloudy",            "_ZN6CCheat18CloudyWeatherCheatEv"},
  {"foggy",             "_ZN6CCheat17FoggyWeatherCheatEv"},
  {"storm",             "_ZN6CCheat10StormCheatEv"},
  {"slowTime",          "_ZN6CCheat13SlowTimeCheatEv"},
  {"mayhem",            "_ZN6CCheat11MayhemCheatEv"},
  {"godToggle",         "_ZN6CCheat25TogglePlayerInvincibilityEv"},
};
const int kCheatN = (int)(sizeof(kCheats) / sizeof(kCheats[0]));

void* playerPed() { return pFindPlayerPed ? pFindPlayerPed(-1) : nullptr; }

}  // namespace

namespace game {

bool init() {
  if (g_resolved) return true;
  if (!g_lib) g_lib = dlopen("libGTASA.so", RTLD_NOW | RTLD_NOLOAD);
  if (!g_lib) return false;   // oyun kutuphanesi henuz yuklenmedi

  pFindPlayerPed = (FindPlayerPed_t)sym("_Z13FindPlayerPedi");
  pSetWanted     = (SetWanted_t)sym("_ZN10CPlayerPed14SetWantedLevelEi");
  pGiveWeapon    = (GiveWeapon_t)sym("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
  pSetAmmo       = (SetAmmo_t)sym("_ZN4CPed7SetAmmoE11eWeaponTypej");
  pVehicleCheat  = (VehicleCheat_t)sym("_ZN6CCheat12VehicleCheatEi");
  pMoneyCheat    = (VoidFn_t)sym("_ZN6CCheat22MoneyArmourHealthCheatEv");
  g_gameProcess  = sym("_ZN5CGame7ProcessEv");

  g_resolved = (g_gameProcess && pFindPlayerPed);
  LOGI("libGTASA.so baglandi, hook noktasi=%p", g_gameProcess);
  return g_resolved;
}

void* gameProcessAddr() { return g_gameProcess; }
bool playerReady() { return playerPed() != nullptr; }

bool setWanted(int level) {
  void* p = playerPed();
  if (!p || !pSetWanted) return false;
  if (level < 0) level = 0;
  if (level > 6) level = 6;
  pSetWanted(p, level);
  return true;
}

bool giveWeapon(int id, unsigned ammo) {
  void* p = playerPed();
  if (!p || !pGiveWeapon || id < 1 || id > 46) return false;
  pGiveWeapon(p, id, ammo, false);
  return true;
}

bool setAmmo(int id, unsigned ammo) {
  void* p = playerPed();
  if (!p || !pSetAmmo || id < 1 || id > 46) return false;
  pSetAmmo(p, id, ammo);
  return true;
}

bool addMoney(long amount) {
  if (!playerReady() || !pMoneyCheat || amount <= 0) return false;
  long times = (amount + 249999) / 250000;
  if (times > 400) times = 400;
  for (long i = 0; i < times; ++i) pMoneyCheat();
  return true;
}

bool spawnCar(int model) {
  if (!playerReady() || !pVehicleCheat || model < 400 || model > 611) return false;
  pVehicleCheat(model);
  return true;
}

bool cheat(const char* name) {
  if (!playerReady() || !name) return false;
  for (int i = 0; i < kCheatN; ++i) {
    if (strcmp(kCheats[i].name, name) == 0) {
      VoidFn_t f = (VoidFn_t)dlsym(g_lib, kCheats[i].mangled);
      if (!f) { LOGE("cheat sembolu yok: %s", kCheats[i].mangled); return false; }
      f();
      return true;
    }
  }
  return false;
}

int cheatCount() { return kCheatN; }
const char* cheatName(int i) { return (i >= 0 && i < kCheatN) ? kCheats[i].name : ""; }

}  // namespace game
