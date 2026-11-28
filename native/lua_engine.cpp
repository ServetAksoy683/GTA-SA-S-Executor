#include "lua_engine.h"
#include "game.h"
#include "log.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <set>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

double nowSec() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

lua_State* L = nullptr;
std::string g_base;

struct Pending { std::string name, code; };
std::mutex g_mu;
std::deque<Pending> g_pending;

// Her script bir coroutine: wait() ile durup sonraki karelerde devam eder.
struct Task { lua_State* co; int ref; double wake; std::string name; bool dead; };
std::vector<Task> g_tasks;

bool g_neverWanted = false;
bool g_infAmmo = false;
std::set<int> g_weapons;          // giveWeapon ile verilenler (sinirsiz mermi icin)
bool g_autorunDone = false;
bool g_runFilesOff = false;
double g_nextPoll = 0, g_nextWanted = 0, g_nextAmmo = 0, g_nextInit = 0;

const int kInstrLimit = 5000000;  // wait() olmadan sonsuz donguye karsi koruma

// ---------- dosya yardimcilari ----------
bool mkdirs(const std::string& p) {
  std::string cur;
  for (size_t i = 0; i < p.size(); ++i) {
    cur += p[i];
    if ((p[i] == '/' && i > 0) || i + 1 == p.size()) mkdir(cur.c_str(), 0777);
  }
  struct stat st;
  return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool dirWritable(const std::string& d) {
  std::string t = d + "/.w";
  FILE* f = fopen(t.c_str(), "w");
  if (!f) return false;
  fclose(f);
  unlink(t.c_str());
  return true;
}

bool readFile(const std::string& path, std::string& out) {
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) return false;
  char buf[4096];
  size_t n;
  out.clear();
  while ((n = fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
  fclose(f);
  return true;
}

// ---------- Lua gorev yonetimi ----------
void limitHook(lua_State* S, lua_Debug*) {
  lua_sethook(S, nullptr, 0, 0);
  luaL_error(S, "script cok uzun calisti, dongude wait() kullan");
}

void startChunk(const std::string& code, const std::string& name) {
  lua_State* co = lua_newthread(L);
  int ref = luaL_ref(L, LUA_REGISTRYINDEX);   // thread'i registry'de tutar
  std::string chunk = "@" + name;
  if (luaL_loadbuffer(co, code.data(), code.size(), chunk.c_str()) != LUA_OK) {
    LOGE("[lua] %s", lua_tostring(co, -1));
    luaL_unref(L, LUA_REGISTRYINDEX, ref);
    return;
  }
  g_tasks.push_back({co, ref, 0.0, name, false});
  LOGI("[lua] basladi: %s", name.c_str());
}

void stepTasks() {
  double t = nowSec();
  for (size_t i = 0; i < g_tasks.size(); ++i) {
    if (g_tasks[i].dead || g_tasks[i].wake > t) continue;
    lua_State* co = g_tasks[i].co;
    lua_sethook(co, limitHook, LUA_MASKCOUNT, kInstrLimit);
    int nres = 0;
    int st = lua_resume(co, L, 0, &nres);
    lua_sethook(co, nullptr, 0, 0);
    if (st == LUA_YIELD) {
      double w = 0;
      if (nres > 0 && lua_isnumber(co, -nres)) w = lua_tonumber(co, -nres);
      if (w < 0) w = 0;
      lua_pop(co, nres);
      g_tasks[i].wake = t + w;
    } else {
      if (st != LUA_OK) LOGE("[lua] %s: %s", g_tasks[i].name.c_str(), lua_tostring(co, -1));
      else LOGI("[lua] bitti: %s", g_tasks[i].name.c_str());
      g_tasks[i].dead = true;
    }
  }
  for (auto& k : g_tasks)
    if (k.dead) luaL_unref(L, LUA_REGISTRYINDEX, k.ref);
  g_tasks.erase(std::remove_if(g_tasks.begin(), g_tasks.end(),
                               [](const Task& k) { return k.dead; }),
                g_tasks.end());
}

// ---------- Lua API ----------
int l_print(lua_State* S) {
  int n = lua_gettop(S);
  char buf[1024];
  size_t pos = 0;
  buf[0] = 0;
  for (int i = 1; i <= n; ++i) {
    size_t len;
    const char* s = luaL_tolstring(S, i, &len);
    size_t room = sizeof buf - pos - 2;
    if (len > room) len = room;
    memcpy(buf + pos, s, len);
    pos += len;
    buf[pos++] = (i < n) ? '\t' : 0;
    buf[pos] = 0;
    lua_pop(S, 1);
  }
  LOGI("[lua] %s", buf);
  return 0;
}

int l_wait(lua_State* S) {
  lua_Number s = luaL_optnumber(S, 1, 0);
  lua_pushnumber(S, s);
  return lua_yield(S, 1);
}

int l_spawn(lua_State* S) {
  luaL_checktype(S, 1, LUA_TFUNCTION);
  lua_State* co = lua_newthread(S);
  lua_pushvalue(S, 1);
  lua_xmove(S, co, 1);
  int ref = luaL_ref(S, LUA_REGISTRYINDEX);
  g_tasks.push_back({co, ref, 0.0, "spawn", false});
  return 0;
}

int l_isReady(lua_State* S) { lua_pushboolean(S, game::playerReady()); return 1; }

int l_setWanted(lua_State* S) {
  int n = (int)luaL_checkinteger(S, 1);
  lua_pushboolean(S, game::setWanted(n));
  return 1;
}

int l_copsIgnore(lua_State* S) {
  g_neverWanted = lua_isnone(S, 1) ? true : (lua_toboolean(S, 1) != 0);
  return 0;
}

int l_giveWeapon(lua_State* S) {
  int id = (int)luaL_checkinteger(S, 1);
  int ammo = (int)luaL_optinteger(S, 2, 500);
  bool ok = game::giveWeapon(id, ammo < 0 ? 0u : (unsigned)ammo);
  if (ok) g_weapons.insert(id);
  lua_pushboolean(S, ok);
  return 1;
}

int l_infiniteAmmo(lua_State* S) {
  g_infAmmo = lua_isnone(S, 1) ? true : (lua_toboolean(S, 1) != 0);
  return 0;
}

int l_addMoney(lua_State* S) {
  lua_Integer n = luaL_checkinteger(S, 1);
  lua_pushboolean(S, game::addMoney((long)n));
  return 1;
}

int l_spawnCar(lua_State* S) {
  int m = (int)luaL_checkinteger(S, 1);
  lua_pushboolean(S, game::spawnCar(m));
  return 1;
}

int l_cheat(lua_State* S) {
  const char* name = luaL_checkstring(S, 1);
  lua_pushboolean(S, game::cheat(name));
  return 1;
}

int l_cheats(lua_State* S) {
  lua_newtable(S);
  for (int i = 0; i < game::cheatCount(); ++i) {
    lua_pushstring(S, game::cheatName(i));
    lua_rawseti(S, -2, i + 1);
  }
  return 1;
}

void reg(const char* name, lua_CFunction f) {
  lua_pushcfunction(L, f);
  lua_setglobal(L, name);
}

// ---------- komut dosyalari ----------
std::string trim(std::string s) {
  size_t a = s.find_first_not_of(" \t\r\n");
  if (a == std::string::npos) return "";
  size_t b = s.find_last_not_of(" \t\r\n");
  return s.substr(a, b - a + 1);
}

void consumeRunFile(const char* fname, bool isNameFile) {
  std::string p = g_base + "/" + fname;
  if (access(p.c_str(), F_OK) != 0) return;
  std::string content;
  if (!readFile(p, content)) return;
  std::string done = p + ".done";
  unlink(done.c_str());
  if (rename(p.c_str(), done.c_str()) != 0 && unlink(p.c_str()) != 0) {
    LOGE("%s silinemedi, run dosyalari kapatildi", fname);
    g_runFilesOff = true;
    return;
  }
  if (!isNameFile) { startChunk(content, fname); return; }
  std::string name = trim(content);
  if (name.empty()) return;
  std::string path = (name[0] == '/') ? name : g_base + "/scripts/" + name;
  if (path.size() < 4 || path.compare(path.size() - 4, 4, ".lua") != 0) path += ".lua";
  std::string code;
  if (!readFile(path, code)) { LOGE("script bulunamadi: %s", path.c_str()); return; }
  startChunk(code, name);
}

void runAutorun() {
  std::string dir = g_base + "/autorun";
  DIR* d = opendir(dir.c_str());
  if (!d) return;
  std::vector<std::string> names;
  while (dirent* e = readdir(d)) {
    std::string n = e->d_name;
    if (n.size() > 4 && n.compare(n.size() - 4, 4, ".lua") == 0) names.push_back(n);
  }
  closedir(d);
  std::sort(names.begin(), names.end());
  for (auto& n : names) {
    std::string code;
    if (readFile(dir + "/" + n, code)) startChunk(code, "autorun/" + n);
  }
}

}  // namespace

namespace lua_engine {

const std::string& baseDir() { return g_base; }

bool init() {
  if (L) return true;
  const char* cands[] = {
    "/sdcard/S-Executor",
    "/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/S-Executor",
  };
  for (const char* c : cands) {
    if (mkdirs(c) && dirWritable(c)) { g_base = c; break; }
  }
  if (g_base.empty()) {
    LOGE("yazilabilir klasor bulunamadi (depolama izni?)");
    return false;
  }
  mkdirs(g_base + "/scripts");
  mkdirs(g_base + "/autorun");
  slog::setFile(g_base + "/log.txt");
  LOGI("S-Executor 0.2 (faz 2) | klasor: %s", g_base.c_str());

  L = luaL_newstate();
  if (!L) return false;
  luaL_openlibs(L);

  reg("print", l_print);
  reg("log", l_print);
  reg("wait", l_wait);
  reg("spawn", l_spawn);
  reg("isReady", l_isReady);
  reg("setWanted", l_setWanted);
  reg("copsIgnore", l_copsIgnore);
  reg("neverWanted", l_copsIgnore);
  reg("giveWeapon", l_giveWeapon);
  reg("infiniteAmmo", l_infiniteAmmo);
  reg("addMoney", l_addMoney);
  reg("spawnCar", l_spawnCar);
  reg("cheat", l_cheat);
  reg("cheats", l_cheats);

  lua_pushstring(L, "0.2");
  lua_setglobal(L, "S_VERSION");
  lua_pushstring(L, g_base.c_str());
  lua_setglobal(L, "S_DIR");

  std::string pp = "package.path = S_DIR..'/scripts/?.lua;'..package.path";
  luaL_dostring(L, pp.c_str());
  return true;
}

void runString(const std::string& code, const std::string& name) {
  std::lock_guard<std::mutex> l(g_mu);
  g_pending.push_back({name, code});
}

void runFile(const std::string& path) {
  std::string code;
  if (!readFile(path, code)) { LOGE("dosya okunamadi: %s", path.c_str()); return; }
  size_t s = path.find_last_of('/');
  runString(code, s == std::string::npos ? path : path.substr(s + 1));
}

void tick() {
  double t = nowSec();
  if (!L) {                       // klasor/izin sonradan gelebilir: 2 sn'de bir tekrar dene
    if (t < g_nextInit) return;
    g_nextInit = t + 2.0;
    if (!init()) return;
  }

  std::deque<Pending> local;
  { std::lock_guard<std::mutex> l(g_mu); local.swap(g_pending); }
  for (auto& p : local) startChunk(p.code, p.name);

  if (!g_runFilesOff && t >= g_nextPoll) {
    g_nextPoll = t + 0.5;
    consumeRunFile("run.lua", false);
    consumeRunFile("run.txt", true);
  }

  if (!g_autorunDone && game::playerReady()) {
    g_autorunDone = true;
    runAutorun();
  }

  stepTasks();

  if (g_neverWanted && t >= g_nextWanted) {
    g_nextWanted = t + 0.1;
    game::setWanted(0);
  }
  if (g_infAmmo && t >= g_nextAmmo) {
    g_nextAmmo = t + 0.25;
    for (int id : g_weapons) game::setAmmo(id, 9999);
  }
}

}  // namespace lua_engine
