#!/bin/bash
# Packs the big files, which seldom change, into a package of their own that is installed once.
#   android/data.sh world|light|voice <version> <output.apk>        (one file can be handed over only up to 400 MB)
# world = the surfaces of the places; light = their shapes and light, the things and the sky; voice = the cries and noises, the dictionary and the throats. What went into it is written to android/data/<name>.lock;
# android/build.sh then puts only those files into the game itself that have changed since. Raise the version only when the package has
# to be installed anew.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
NAME=$1 VERSION=$2 APK=$3
SDK=${ANDROID_HOME:-/opt/android-sdk}
BT=$SDK/build-tools/37.0.0
JAR=$SDK/platforms/android-37.0/android.jar
W=$(mktemp -d "${TMPDIR:-/tmp}/keshii-data.XXXXXX")
trap 'rm -rf "${W:?}"' EXIT
mkdir "$W/assets"
cd "$ROOT/assets"
case $NAME in
    world) LIST=$(find world -type f -name 't*' | LC_ALL=C sort) ;;
    light) LIST=$(find . -type f ! -name '*.pack' ! -name 'words.dic' ! -name 'voice.net' ! -path './world/t*' | sed 's,^\./,,' | LC_ALL=C sort) ;;
    voice) LIST=$(find . -type f \( -name 'sounds*.pack' -o -name 'words.dic' -o -name 'voice.net' \) | sed 's,^\./,,' | LC_ALL=C sort) ;;
    *) echo "world, light or voice"; exit 1 ;;
esac
while read -r f; do mkdir -p "$W/assets/$(dirname "$f")"; cp -l "$f" "$W/assets/$f" 2>/dev/null || cp "$f" "$W/assets/$f"; done <<< "$LIST"
{ echo "version $VERSION"; xargs -d '\n' sha256sum <<< "$LIST"; } > "$W/lock"
sed "s/NAME/$NAME/g" "$ROOT/android/data/AndroidManifest.xml" > "$W/AndroidManifest.xml"
"$BT/aapt2" link -o "$W/base.apk" -I "$JAR" --manifest "$W/AndroidManifest.xml" --min-sdk-version 37 --target-sdk-version 37 \
  --version-code "$VERSION" --version-name "$VERSION" -A "$W/assets" -0 pack -0 net
"$BT/zipalign" -f -P 16 4 "$W/base.apk" "$W/aligned.apk"
"$BT/apksigner" sign --ks "$KEYSTORE" --ks-key-alias keshii --ks-pass env:KEYSTORE_PASS --key-pass env:KEYSTORE_PASS --out "$APK" "$W/aligned.apk"
"$BT/apksigner" verify --min-sdk-version 37 "$APK"
cp "$W/lock" "$ROOT/android/data/$NAME.lock"
ls -l "$APK"
