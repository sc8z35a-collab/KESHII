#!/bin/bash
# Builds, aligns and signs the APK without Gradle: cmake, javac, d8, aapt2, zipalign, apksigner.
#   android/build.sh [output.apk]
# ANDROID_HOME   SDK with platforms;android-37.0, build-tools;37.0.0 and ndk;30.0.16248370
# KEYSTORE, KEYSTORE_PASS   signing key (alias "keshii"). Keep it: updates install only over the same key.
# ABI            arm64-v8a (default); x86_64 only for the emulator
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SDK=${ANDROID_HOME:-/opt/android-sdk}
NDK=${ANDROID_NDK:-$SDK/ndk/30.0.16248370}
BT=$SDK/build-tools/37.0.0
JAR=$SDK/platforms/android-37.0/android.jar
ABI=${ABI:-arm64-v8a}
OUT=${BUILD_DIR:-$ROOT/build/android-$ABI}
APK=${1:-$OUT/KESHII.apk}
CODE=${VERSION_CODE:-1}
NAME=${VERSION_NAME:-0.1}
mkdir -p "$OUT"

cmake -S "$ROOT/native" -B "$OUT/native" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI="$ABI" -DANDROID_PLATFORM=android-37 -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release > "$OUT/cmake.log"
cmake --build "$OUT/native" | { grep -E "error|warning:|FAILED|undefined" || true; }
rm -rf "$OUT/stage" && mkdir -p "$OUT/stage/lib/$ABI" "$OUT/classes" "$OUT/dex"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$OUT/stage/lib/$ABI/libkeshii.so" "$OUT/native/libkeshii.so"

javac -nowarn -Xlint:-options --release 21 -cp "$JAR" -d "$OUT/classes" "$ROOT"/android/java/game/keshii/*.java
"$BT/d8" --release --min-api 37 --lib "$JAR" --output "$OUT/dex" "$OUT"/classes/game/keshii/*.class
"$BT/aapt2" compile --dir "$ROOT/android/res" -o "$OUT/res.zip"
"$BT/aapt2" link -o "$OUT/base.apk" -I "$JAR" --manifest "$ROOT/android/AndroidManifest.xml" --min-sdk-version 37 --target-sdk-version 37 \
  --version-code "$CODE" --version-name "$NAME" -A "$ROOT/assets" -0 so "$OUT/res.zip"
cp "$OUT/dex/classes.dex" "$OUT/stage/"
(cd "$OUT/stage" && zip -q -r -0 "$OUT/base.apk" lib && zip -q -9 "$OUT/base.apk" classes.dex)
"$BT/zipalign" -f -P 16 4 "$OUT/base.apk" "$OUT/aligned.apk"
"$BT/apksigner" sign --ks "$KEYSTORE" --ks-key-alias keshii --ks-pass env:KEYSTORE_PASS --key-pass env:KEYSTORE_PASS --out "$APK" "$OUT/aligned.apk"
"$BT/zipalign" -c -P 16 4 "$APK"
"$BT/apksigner" verify --min-sdk-version 37 "$APK"
ls -l "$APK"
