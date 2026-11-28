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
target_compile_definitions(lua54 PRIVATE LUA_USE_POSIX)
set_target_properties(lua54 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---- Dobby (statik) ----
set(DOBBY_GENERATE_SHARED OFF CACHE BOOL "" FORCE)
set(DOBBY_DEBUG OFF CACHE BOOL "" FORCE)
set(Plugin.SymbolResolver OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/Dobby EXCLUDE_FROM_ALL)

# ---- S-Executor ----
add_library(sexecutor SHARED
  native/sexecutor.cpp
  native/game.cpp
  native/lua_engine.cpp
  native/log.cpp)
target_include_directories(sexecutor PRIVATE native)
target_link_libraries(sexecutor lua54 dobby log dl)
