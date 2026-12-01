#include "game.h"
#include "crash.h"
#include "log.h"
#include <cmath>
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
typedef void (*RequestModel_t)(int, int);
typedef float* (*FindPlayerSpeed_t)(int);
typedef void (*FindPlayerCoors_t)(float*, int);   // CVector sret: r0 = cikis, r1 = playerId
typedef float (*FindPlayerHeading_t)(int);
typedef void* (*FindPlayerVehicle_t)(int, bool);
typedef void (*PedTeleport_t)(void*, float, float, float, unsigned char);   // CVector r1-r3, uchar yigin

FindPlayerPed_t pFindPlayerPed = nullptr;
SetWanted_t     pSetWanted     = nullptr;
GiveWeapon_t    pGiveWeapon    = nullptr;
SetAmmo_t       pSetAmmo       = nullptr;
VehicleCheat_t  pVehicleCheat  = nullptr;
VoidFn_t        pMoneyCheat    = nullptr;
VoidFn_t        pLoadRequested = nullptr;   // CStreaming::LoadRequestedModels
VoidFn_t        pFlushChannels = nullptr;   // CStreaming::FlushChannels
RequestModel_t  pRequestModel  = nullptr;
FindPlayerSpeed_t   pPlayerSpeed   = nullptr;
FindPlayerCoors_t   pPlayerCoors   = nullptr;
FindPlayerHeading_t pPlayerHeading = nullptr;
FindPlayerVehicle_t pPlayerVehicle = nullptr;
PedTeleport_t pTeleport = nullptr;
int* pFocus = nullptr;   // CWorld::PlayerInFocus
void*           g_gameProcess  = nullptr;

// Silah tipi -> model id. Model yuklu degilken silah verilirse elde gorunmez ve atesle oyun coker.
const short kWeaponModel[47] = {
  0, 331, 333, 334, 335, 336, 337, 338, 339, 341,   // 0-9
  321, 322, 323, 324, 325, 326, 342, 343, 344, 0,   // 10-19
  0, 0, 346, 347, 348, 349, 350, 351, 352, 353,     // 20-29
  355, 356, 372, 357, 358, 359, 360, 361, 362, 363, // 30-39
  364, 365, 366, 367, 368, 369, 371                 // 40-46
};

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
  {"jetpack",           "_ZN6CCheat12JetpackCheatEv"},
  {"parachute",         "_ZN6CCheat14ParachuteCheatEv"},
  {"fastTime",          "_ZN6CCheat13FastTimeCheatEv"},
  {"rainy",             "_ZN6CCheat17RainyWeatherCheatEv"},
  {"midnight",          "_ZN6CCheat13MidnightCheatEv"},
  {"sandstorm",         "_ZN6CCheat14SandstormCheatEv"},
};
const int kCheatN = (int)(sizeof(kCheats) / sizeof(kCheats[0]));

void* playerPed() { return pFindPlayerPed ? pFindPlayerPed(-1) : nullptr; }

// Bazi FindPlayer* fonksiyonlari -1'i "odaktaki oyuncu" diye cevirmiyor ve Players[-1]'e
// erisip cokuyor (crash.txt: FindPlayerHeading). Bu yuzden gercek oyuncu numarasini veriyoruz.
int playerIdx() {
  if (!pFocus) return 0;
  int v = *pFocus;
  return (v >= 0 && v < 4) ? v : 0;
}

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
  pRequestModel  = (RequestModel_t)sym("_ZN10CStreaming12RequestModelEii");
  pLoadRequested = (VoidFn_t)sym("_ZN10CStreaming19LoadRequestedModelsEv");
  pFlushChannels = (VoidFn_t)sym("_ZN10CStreaming13FlushChannelsEv");
  pPlayerSpeed   = (FindPlayerSpeed_t)sym("_Z15FindPlayerSpeedi");
  pPlayerCoors   = (FindPlayerCoors_t)sym("_Z15FindPlayerCoorsi");
  pPlayerHeading = (FindPlayerHeading_t)sym("_Z17FindPlayerHeadingi");
  pPlayerVehicle = (FindPlayerVehicle_t)sym("_Z17FindPlayerVehicleib");
  pTeleport      = (PedTeleport_t)sym("_ZN4CPed8TeleportE7CVectorh");
  pFocus         = (int*)sym("_ZN6CWorld13PlayerInFocusE");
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
  crash::step("giveWeapon: model isteniyor");
  int model = kWeaponModel[id];
  if (model > 0 && pRequestModel) {
    // Modeli iste, yuklenmesini bekle ve bellekte tut (GAME_REQUIRED = 2); sonra silahi ver.
    pRequestModel(model, 2);
    if (pLoadRequested) pLoadRequested();
    if (pFlushChannels) pFlushChannels();
  }
  crash::step("giveWeapon: GiveWeapon");
  pGiveWeapon(p, id, ammo, false);
  crash::step("giveWeapon: bitti");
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
  crash::step("spawnCar: VehicleCheat");
  pVehicleCheat(model);
  crash::step("spawnCar: bitti");
  return true;
}

bool getSpeed(float out[3]) {
  if (!playerReady() || !pPlayerSpeed) return false;
  float* v = pPlayerSpeed(playerIdx());
  if (!v) return false;
  out[0] = v[0]; out[1] = v[1]; out[2] = v[2];
  return true;
}

bool setSpeed(float x, float y, float z) {
  if (!playerReady() || !pPlayerSpeed) return false;
  if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) { LOGE("setSpeed: gecersiz deger (NaN/sonsuz) reddedildi"); return false; }
  if (x > 2.0f) x = 2.0f;
  if (x < -2.0f) x = -2.0f;      // asiri hiz fizigi bozar
  if (y > 2.0f) y = 2.0f;
  if (y < -2.0f) y = -2.0f;
  if (z > 2.0f) z = 2.0f;
  if (z < -2.0f) z = -2.0f;
  crash::step("setSpeed: FindPlayerSpeed");
  float* v = pPlayerSpeed(playerIdx());
  if (!v) return false;
  v[0] = x; v[1] = y; v[2] = z;
  return true;
}

bool getPos(float out[3]) {
  if (!playerReady() || !pPlayerCoors) return false;
  crash::step("getPos: FindPlayerCoors");
  pPlayerCoors(out, playerIdx());
  return true;
}

bool teleport(float x, float y, float z) {
  void* p = playerPed();
  if (!p || !pTeleport) return false;
  if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
  if (inCar()) return false;                       // aracta ped'i isinlamak bozar
  crash::step("teleport: CPed::Teleport");
  pTeleport(p, x, y, z, 0);
  return true;
}

bool inCar() {
  if (!playerReady() || !pPlayerVehicle) return false;
  return pPlayerVehicle(playerIdx(), false) != nullptr;
}

bool getHeading(float* h) {
  if (!playerReady() || !pPlayerHeading) return false;
  crash::step("getHeading: FindPlayerHeading");
  float r = pPlayerHeading(playerIdx());
  if (!std::isfinite(r)) return false;
  *h = r;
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
