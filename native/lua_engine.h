#pragma once
#include <string>
namespace lua_engine {
bool init();                                                   // klasorleri + Lua'yi hazirlar
void tick();                                                   // oyun thread'inde her karede
void runString(const std::string& code, const std::string& name);  // thread-safe, siraya alir
void runFile(const std::string& path);                         // thread-safe
const std::string& baseDir();
bool pollUi(std::string& out);                                   // yeni kare varsa true
void uiEvent(const std::string& kind, const std::string& id, const std::string& val);
std::string stats();                                             // "fps|gorev"
void runBuiltin(const std::string& name);
}
