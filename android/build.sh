#!/bin/bash
# Builds, aligns and signs the APK without Gradle: cmake, javac, d8, aapt2, zipalign, apksigner.
#   android/build.sh [output.apk]
# ANDROID_HOME   SDK with platforms;android-37.0, build-tools;37.0.0 and ndk;30.0.16248370
# SIGN_KEY       signing key, PKCS8 DER, belonging to android/keshii_cert.pem. Keep it: updates install only over the same key, and the game takes
#                its data packages only from the same signer. The older way: KEYSTORE, KEYSTORE_PASS (alias "keshii")
# WHOLE=1        everything in one APK; otherwise only the files that are not (or no longer) the same as in the data packages, see data.sh
# ABI            arm64-v8a (default); x86_64 only for the emulator
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SDK=${ANDROID_HOME:-/opt/android-sdk}
NDK=${ANDROID_NDK:-$SDK/ndk/30.0.16248370}
BT=$SDK/build-tools/37.0.0
. "$ROOT/android/signer.sh"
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
rm -rf "$OUT/assets" && mkdir -p "$OUT/assets"
(cd "$ROOT/assets" && find . -type f | sed 's,^\./,,' | LC_ALL=C sort | xargs -d '\n' sha256sum > "$OUT/now.lock")
if [ -n "${WHOLE:-}" ]; then
  CHANGED=$(cut -c67- "$OUT/now.lock")
else
  # what the packages hold already stays out; the game asks for the packages by the versions written here
  cat "$ROOT"/android/data/*.lock | grep -v '^version ' | LC_ALL=C sort > "$OUT/packed.lock"
  CHANGED=$(LC_ALL=C sort "$OUT/now.lock" | LC_ALL=C comm -23 - "$OUT/packed.lock" | cut -c67-)
  for l in "$ROOT"/android/data/*.lock; do echo "$(basename "$l" .lock) $(sed -n 's/^version //p' "$l")"; done > "$OUT/assets/packages.txt"
fi
while read -r f; do [ -z "$f" ] || { mkdir -p "$OUT/assets/$(dirname "$f")"; cp "$ROOT/assets/$f" "$OUT/assets/$f"; }; done <<< "$CHANGED"
echo "in the game itself: $(du -sh "$OUT/assets" | cut -f1), $(find "$OUT/assets" -type f | wc -l) files"
"$BT/aapt2" link -o "$OUT/base.apk" -I "$JAR" --manifest "$ROOT/android/AndroidManifest.xml" --min-sdk-version 37 --target-sdk-version 37 \
  --version-code "$CODE" --version-name "$NAME" -A "$OUT/assets" -0 so -0 net -0 pack "$OUT/res.zip"
cp "$OUT/dex/classes.dex" "$OUT/stage/"
(cd "$OUT/stage" && zip -q -r -0 "$OUT/base.apk" lib && zip -q -9 "$OUT/base.apk" classes.dex)
"$BT/zipalign" -f -P 16 4 "$OUT/base.apk" "$OUT/aligned.apk"
"$BT/apksigner" sign "${SIGN[@]}" --out "$APK" "$OUT/aligned.apk"
"$BT/zipalign" -c -P 16 4 "$APK"
. "$ROOT/android/signer.sh" check "$APK"
ls -l "$APK"
