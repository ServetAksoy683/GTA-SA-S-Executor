#!/usr/bin/env bash
# Java arayuzunu derler (javac + d8) ve native/payload.h icine gomer.
set -e
cd "$(dirname "$0")/.."
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-/usr/local/lib/android/sdk}}"
BT="$(ls -d "$SDK"/build-tools/* | sort -V | tail -1)"
PLAT="$(ls -d "$SDK"/platforms/android-[0-9]* | sort -V | tail -1)"
JAR="$PLAT/android.jar"
echo "build-tools: $BT"
echo "android.jar: $JAR"
test -f "$JAR"
rm -rf build/ui && mkdir -p build/ui/classes build/ui/dex
javac -encoding UTF-8 --release 8 -Xlint:-options -cp "$JAR" -d build/ui/classes $(find java -name '*.java')
"$BT/d8" --release --min-api 24 --lib "$JAR" --output build/ui/dex $(find build/ui/classes -name '*.class')
python3 scripts/embed_dex.py build/ui/dex/classes.dex native/payload.h
