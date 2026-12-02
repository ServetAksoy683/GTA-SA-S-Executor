cmake_minimum_required(VERSION 3.18)
project(sexecutor C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

# ---- Lua 5.4 (statik) ----
file(GLOB LUA_SRC ${CMAKE_SOURCE_DIR}/third_party/lua/src/*.c)
list(FILTER LUA_SRC EXCLUDE REGEX ".*/(lua|luac)\\.c$")
add_library(lua54 STATIC ${LUA_SRC})
target_include_directories(lua54 PUBLIC ${CMAKE_SOURCE_DIR}/third_party/lua/src)
# LUA_USE_POSIX kapali: eski Android API'de fseeko yok. mkstemp acik.
target_compile_definitions(lua54 PRIVATE LUA_USE_MKSTEMP)
target_compile_options(lua54 PRIVATE -Wno-deprecated-declarations)
set_target_properties(lua54 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---- S-Executor ----
add_library(sexecutor SHARED
  native/sexecutor.cpp
  native/game.cpp
  native/hook.cpp
  native/lua_engine.cpp
  native/ui_bridge.cpp
  native/cars.cpp
  native/crash.cpp
  native/diag.cpp
  native/log.cpp)
target_include_directories(sexecutor PRIVATE native)
target_link_libraries(sexecutor lua54 log dl)
