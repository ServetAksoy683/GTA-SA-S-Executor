#pragma once
#include <string>
namespace lua_engine {
bool init();                                                   // klasorleri + Lua'yi hazirlar
void tick();                                                   // oyun thread'inde her karede
void runString(const std::string& code, const std::string& name);  // thread-safe, siraya alir
void runFile(const std::string& path);                         // thread-safe
const std::string& baseDir();
}
