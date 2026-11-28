#!/usr/bin/env bash
# Lua 5.4 kaynagini indirir.
set -e
cd "$(dirname "$0")/.."
mkdir -p third_party
if [ ! -d third_party/lua ]; then
  curl -L --fail -o /tmp/lua.tgz https://www.lua.org/ftp/lua-5.4.7.tar.gz
  tar -xzf /tmp/lua.tgz -C third_party
  mv third_party/lua-5.4.7 third_party/lua
fi
echo "deps ok"
