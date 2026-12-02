#include "lua_engine.h"
#include "game.h"
#include "log.h"
#include "builtin_lua.h"
#include "cars.h"
#include "crash.h"
#include "diag.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <map>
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
struct Task { lua_State* co; int ref; double wake; std::string name; bool dead; bool chunk; };
std::vector<Task> g_tasks;

bool g_neverWanted = false;
bool g_infAmmo = false;
std::set<int> g_weapons;          // giveWeapon ile verilenler (sinirsiz mermi icin)
bool g_autorunDone = false;
bool g_runFilesOff = false;
double g_nextPoll = 0, g_nextWanted = 0, g_nextAmmo = 0, g_nextInit = 0;

// ---- anlik (immediate-mode) arayuz: Lua -> kare metni -> Java ----
std::mutex g_uiMu;
std::set<std::string> g_clicks;            // basilan dugmeler (id)
std::map<std::string, bool> g_checks;      // Java'dan gelen yeni checkbox degerleri
std::map<std::string, double> g_sliders;   // Java'dan gelen yeni slider degerleri
std::set<std::string> g_closedWins;        // X ile kapatilan pencereler
std::set<std::string> g_held;              // basili tutulan dugmeler
std::string g_uiFrame;                     // yayinlanan son kare
bool g_uiDirty = false;
std::string g_frameBuf;                    // olusturulan kare
bool g_inFrame = false, g_inWin = false;
std::string g_winTitle;
int g_ordB = 0, g_ordC = 0, g_ordS = 0;

struct FrameCb { std::string name; int ref; bool dead; };
std::vector<FrameCb> g_frameCbs;

std::atomic<int> g_fps{0};
std::atomic<int> g_taskCount{0};
std::atomic<int> g_ready{0};          // oyuncu oyunda mi (arayuz izin istegini buna bakar)
int g_ticks = 0;
double g_fpsNext = 0;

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
  g_tasks.push_back({co, ref, 0.0, name, false, true});
  { std::lock_guard<std::mutex> l(g_uiMu); g_closedWins.clear(); }   // yeniden calistirinca pencereler geri gelir
  LOGI("[lua] basladi: %s", name.c_str());
}

// MoonLoader tarzi: script govdesi bitince tanimli main() ayri gorev olarak baslar.
void launchMain(const std::string& scriptName) {
  lua_getglobal(L, "main");
  if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
  lua_State* co = lua_newthread(L);
  int ref = luaL_ref(L, LUA_REGISTRYINDEX);   // thread'i registry'ye al (yigindan cikar)
  lua_xmove(L, co, 1);                        // main fonksiyonu thread'e tasi
  g_tasks.push_back({co, ref, 0.0, scriptName + ":main", false, false});
  lua_pushnil(L);
  lua_setglobal(L, "main");
  LOGI("[lua] main() basladi: %s", scriptName.c_str());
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
      else {
        LOGI("[lua] bitti: %s", g_tasks[i].name.c_str());
        if (g_tasks[i].chunk) launchMain(g_tasks[i].name);
      }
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
  g_tasks.push_back({co, ref, 0.0, "spawn", false, false});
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

int l_getSpeed(lua_State* S) {
  float v[3];
  if (!game::getSpeed(v)) { lua_pushnumber(S, 0); lua_pushnumber(S, 0); lua_pushnumber(S, 0); return 3; }
  lua_pushnumber(S, v[0]); lua_pushnumber(S, v[1]); lua_pushnumber(S, v[2]);
  return 3;
}

int l_setSpeed(lua_State* S) {
  float x = (float)luaL_checknumber(S, 1);
  float y = (float)luaL_checknumber(S, 2);
  float z = (float)luaL_checknumber(S, 3);
  lua_pushboolean(S, game::setSpeed(x, y, z));
  return 1;
}

int l_getPos(lua_State* S) {
  float v[3] = {0, 0, 0};
  game::getPos(v);
  lua_pushnumber(S, v[0]); lua_pushnumber(S, v[1]); lua_pushnumber(S, v[2]);
  return 3;
}

int l_getHeading(lua_State* S) {
  float h = 0;
  game::getHeading(&h);
  lua_pushnumber(S, h);
  return 1;
}

// ---------- anlik arayuz ----------
std::string cleanText(const char* s) {
  std::string r = s ? s : "";
  for (auto& c : r) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
  return r;
}

int l_ui_begin_window(lua_State* S) {
  const char* t = luaL_checkstring(S, 1);
  if (!g_inFrame) { lua_pushboolean(S, 0); return 1; }
  std::string title = cleanText(t);
  bool closed;
  { std::lock_guard<std::mutex> l(g_uiMu); closed = g_closedWins.count(title) > 0; }
  if (closed) { g_inWin = false; lua_pushboolean(S, 0); return 1; }
  g_frameBuf += "W\t" + title + "\n";
  g_inWin = true;
  g_winTitle = title;
  g_ordB = g_ordC = g_ordS = 0;
  lua_pushboolean(S, 1);
  return 1;
}

int l_ui_end_window(lua_State*) { g_inWin = false; return 0; }

int l_ui_window_closed(lua_State* S) {
  std::string title = cleanText(luaL_checkstring(S, 1));
  std::lock_guard<std::mutex> l(g_uiMu);
  lua_pushboolean(S, g_closedWins.count(title) > 0);
  return 1;
}

int l_ui_text(lua_State* S) {
  const char* t = luaL_checkstring(S, 1);
  if (g_inWin) g_frameBuf += "T\t" + cleanText(t) + "\n";
  return 0;
}

int l_ui_header(lua_State* S) {
  const char* t = luaL_checkstring(S, 1);
  if (g_inWin) g_frameBuf += "H\t" + cleanText(t) + "\n";
  return 0;
}

int l_ui_separator(lua_State*) {
  if (g_inWin) g_frameBuf += "L\t\n";
  return 0;
}

int l_ui_checkbox(lua_State* S) {
  const char* label = luaL_checkstring(S, 1);
  bool value = lua_toboolean(S, 2) != 0;
  if (!g_inWin) { lua_pushboolean(S, value); return 1; }
  std::string id = g_winTitle + "|C" + std::to_string(g_ordC++);
  {
    std::lock_guard<std::mutex> l(g_uiMu);
    auto it = g_checks.find(id);
    if (it != g_checks.end()) { value = it->second; g_checks.erase(it); }
  }
  g_frameBuf += "C\t" + id + "\t" + cleanText(label) + "\t" + (value ? "1" : "0") + "\n";
  lua_pushboolean(S, value);
  return 1;
}

int l_ui_button(lua_State* S) {
  const char* label = luaL_checkstring(S, 1);
  if (!g_inWin) { lua_pushboolean(S, 0); return 1; }
  std::string id = g_winTitle + "|B" + std::to_string(g_ordB++);
  bool clicked;
  { std::lock_guard<std::mutex> l(g_uiMu); clicked = g_clicks.erase(id) > 0; }
  g_frameBuf += "B\t" + id + "\t" + cleanText(label) + "\n";
  lua_pushboolean(S, clicked);
  return 1;
}

int l_ui_slider(lua_State* S) {
  const char* label = luaL_checkstring(S, 1);
  double value = luaL_checknumber(S, 2);
  double mn = luaL_optnumber(S, 3, 0.0);
  double mx = luaL_optnumber(S, 4, 1.0);
  if (!g_inWin) { lua_pushnumber(S, value); return 1; }
  std::string id = g_winTitle + "|S" + std::to_string(g_ordS++);
  {
    std::lock_guard<std::mutex> l(g_uiMu);
    auto it = g_sliders.find(id);
    if (it != g_sliders.end()) { value = it->second; g_sliders.erase(it); }
  }
  if (value < mn) value = mn;
  if (value > mx) value = mx;
  char nums[96];
  snprintf(nums, sizeof nums, "%.4f\t%.4f\t%.4f", value, mn, mx);
  g_frameBuf += "S\t" + id + "\t" + cleanText(label) + "\t" + nums + "\n";
  lua_pushnumber(S, value);
  return 1;
}

// ui_hold(etiket): dugme basili tutuldugu surece true
int l_ui_hold(lua_State* S) {
  const char* label = luaL_checkstring(S, 1);
  if (!g_inWin) { lua_pushboolean(S, 0); return 1; }
  std::string id = g_winTitle + "|B" + std::to_string(g_ordB++);
  bool held;
  { std::lock_guard<std::mutex> l(g_uiMu); held = g_held.count(id) > 0; g_clicks.erase(id); }
  g_frameBuf += "B\t" + id + "\t" + cleanText(label) + "\n";
  lua_pushboolean(S, held);
  return 1;
}

// ui_same_line(): sonraki bilesen ayni satira gelir
int l_ui_same_line(lua_State*) {
  if (g_inWin) g_frameBuf += "J\t\n";
  return 0;
}

int l_setPos(lua_State* S) {
  float x = (float)luaL_checknumber(S, 1);
  float y = (float)luaL_checknumber(S, 2);
  float z = (float)luaL_checknumber(S, 3);
  lua_pushboolean(S, game::teleport(x, y, z));
  return 1;
}

// ui_reopen_window(baslik): X ile kapatilmis pencereyi yeniden acilabilir yapar
int l_ui_reopen_window(lua_State* S) {
  std::string title = cleanText(luaL_checkstring(S, 1));
  std::lock_guard<std::mutex> l(g_uiMu);
  g_closedWins.erase(title);
  return 0;
}

int l_inCar(lua_State* S) { lua_pushboolean(S, game::inCar()); return 1; }

int l_replaceCar(lua_State* S) {
  int id = (int)luaL_checkinteger(S, 1);
  const char* dff = luaL_checkstring(S, 2);
  const char* txd = luaL_optstring(S, 3, "");
  cars::set(id, dff, txd);
  return 0;
}

int l_restoreCar(lua_State* S) {
  cars::clear((int)luaL_checkinteger(S, 1));
  return 0;
}

int l_runBuiltin(lua_State* S) {
  lua_engine::runBuiltin(luaL_checkstring(S, 1));
  return 0;
}

// register_frame("ad", fn): ayni adla tekrar kaydedilirse eskisinin yerine gecer
int l_register_frame(lua_State* S) {
  const char* name = luaL_checkstring(S, 1);
  luaL_checktype(S, 2, LUA_TFUNCTION);
  std::string n = name;
  lua_pushvalue(S, 2);
  int ref = luaL_ref(S, LUA_REGISTRYINDEX);
  for (auto& cb : g_frameCbs) {
    if (cb.name == n && !cb.dead) {
      luaL_unref(S, LUA_REGISTRYINDEX, cb.ref);
      cb.ref = ref;
      return 0;
    }
  }
  g_frameCbs.push_back({n, ref, false});
  return 0;
}

int l_unregister_frame(lua_State* S) {
  std::string n = luaL_checkstring(S, 1);
  for (auto& cb : g_frameCbs) if (cb.name == n) cb.dead = true;
  return 0;
}

// Yigindaki 0 argumanli fonksiyonu korumali cagirir (sonsuz donguye karsi sayac ile).
bool pcallLimited(const char* what) {
  lua_sethook(L, limitHook, LUA_MASKCOUNT, kInstrLimit);
  int st = lua_pcall(L, 0, 0, 0);
  lua_sethook(L, nullptr, 0, 0);
  if (st != LUA_OK) {
    LOGE("[lua] %s hata: %s (kapatildi)", what, lua_tostring(L, -1));
    lua_pop(L, 1);
    return false;
  }
  return true;
}

void runFrameCallbacks() {
  g_frameBuf.clear();
  g_inWin = false;
  g_inFrame = true;

  lua_getglobal(L, "on_frame");
  if (lua_isfunction(L, -1)) {
    if (!pcallLimited("on_frame")) { lua_pushnil(L); lua_setglobal(L, "on_frame"); }
  } else {
    lua_pop(L, 1);
  }
  for (size_t i = 0; i < g_frameCbs.size(); ++i) {
    if (g_frameCbs[i].dead) continue;
    std::string nm = g_frameCbs[i].name;
    lua_rawgeti(L, LUA_REGISTRYINDEX, g_frameCbs[i].ref);
    if (!pcallLimited(nm.c_str())) g_frameCbs[i].dead = true;
  }
  g_inFrame = false;
  g_inWin = false;

  for (auto& cb : g_frameCbs) if (cb.dead && cb.ref != LUA_NOREF) { luaL_unref(L, LUA_REGISTRYINDEX, cb.ref); cb.ref = LUA_NOREF; }
  g_frameCbs.erase(std::remove_if(g_frameCbs.begin(), g_frameCbs.end(),
                                  [](const FrameCb& c) { return c.dead; }),
                   g_frameCbs.end());

  std::lock_guard<std::mutex> l(g_uiMu);
  if (g_frameBuf != g_uiFrame) { g_uiFrame = g_frameBuf; g_uiDirty = true; }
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
  crash::setFile(g_base + "/crash.txt");
  diag::init(g_base);
  LOGI("S-Executor 0.5 | klasor: %s", g_base.c_str());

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
  reg("getSpeed", l_getSpeed);
  reg("setSpeed", l_setSpeed);
  reg("getPos", l_getPos);
  reg("getHeading", l_getHeading);
  reg("register_frame", l_register_frame);
  reg("unregister_frame", l_unregister_frame);
  reg("ui_begin_window", l_ui_begin_window);
  reg("ui_end_window", l_ui_end_window);
  reg("ui_window_closed", l_ui_window_closed);
  reg("ui_text", l_ui_text);
  reg("ui_header", l_ui_header);
  reg("ui_separator", l_ui_separator);
  reg("ui_checkbox", l_ui_checkbox);
  reg("ui_button", l_ui_button);
  reg("ui_slider", l_ui_slider);
  reg("ui_hold", l_ui_hold);
  reg("ui_same_line", l_ui_same_line);
  reg("inCar", l_inCar);
  reg("setPos", l_setPos);
  reg("ui_reopen_window", l_ui_reopen_window);
  reg("replaceCar", l_replaceCar);
  reg("restoreCar", l_restoreCar);
  reg("runBuiltin", l_runBuiltin);

  lua_pushstring(L, "0.5");
  lua_setglobal(L, "S_VERSION");
  lua_pushstring(L, g_base.c_str());
  lua_setglobal(L, "S_DIR");

  std::string pp = "package.path = S_DIR..'/scripts/?.lua;'..package.path";
  luaL_dostring(L, pp.c_str());
  if (luaL_dostring(L, kPrelude) != LUA_OK) {
    LOGE("[lua] uyumluluk katmani yuklenemedi: %s", lua_tostring(L, -1));
    lua_pop(L, 1);
  }
  cars::init(g_base);
  return true;
}

bool pollUi(std::string& out) {
  std::lock_guard<std::mutex> l(g_uiMu);
  if (!g_uiDirty) return false;
  out = g_uiFrame;
  g_uiDirty = false;
  return true;
}

void uiEvent(const std::string& kind, const std::string& id, const std::string& val) {
  std::lock_guard<std::mutex> l(g_uiMu);
  if (kind == "click") g_clicks.insert(id);
  else if (kind == "check") g_checks[id] = (val == "1");
  else if (kind == "slider") g_sliders[id] = atof(val.c_str());
  else if (kind == "down") g_held.insert(id);
  else if (kind == "up") g_held.erase(id);
  else if (kind == "close") {
    g_closedWins.insert(id);
    for (auto it = g_held.begin(); it != g_held.end();) {
      if (it->compare(0, id.size() + 1, id + "|") == 0) it = g_held.erase(it); else ++it;
    }
  }
  else if (kind == "open") g_closedWins.erase(id);
}

std::string stats() {
  return std::to_string(g_fps.load()) + "|" + std::to_string(g_taskCount.load()) + "|" + std::to_string(g_ready.load());
}

void runBuiltin(const std::string& name) {
  if (name == "smod") runString(kBuiltinSMod, "S-Mod");
  else if (name == "fly") runString(kBuiltinFly, "Fly GUI");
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
  runFrameCallbacks();
  cars::tick();

  ++g_ticks;
  if (t >= g_fpsNext) { g_fps = g_ticks; g_ticks = 0; g_fpsNext = t + 1.0; }
  g_taskCount = (int)g_tasks.size();
  g_ready = game::playerReady() ? 1 : 0;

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
