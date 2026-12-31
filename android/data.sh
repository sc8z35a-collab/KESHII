#!/bin/bash
# Packs the big files, which seldom change, into a package of their own that is installed once.
#   android/data.sh <name> <version> <output.apk>        android/data.sh names: which there are        (one file can be handed over only up to 400 MB)
# world = the surfaces of the places; light = their shapes and light, the things and the sky; voice = the cries and noises, the dictionary and the recordings. What went into it is written to android/data/<name>.lock;
# android/build.sh then puts only those files into the game itself that have changed since. Raise the version only when the package has
# to be installed anew.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# <package> <file>: what lies where. Surfaces and recordings are cut into packages of at most 380 MB: world, world2, ...
files() {
    cd "$ROOT/assets"
    split_() { awk -v n="$1" '{ if (s + $1 > 380e6) { k++; s = 0 } s += $1; print n (k ? k + 1 : "") "\t" $2 }'; }
    find world -type f -name 't*' -printf '%s %p\n' | sort -V -k2 | split_ world
    find . -type f ! -name '*.pack' ! -name 'words.dic' ! -path './world/t*' -printf 'light\t%P\n' | LC_ALL=C sort
    find . -type f \( -name 'sounds*.pack' -o -name 'words.dic' -o -name 'takes*.pack' \) -printf '%s %P\n' | LC_ALL=C sort -k2 | split_ voice
}
if [ "${1:-}" = names ]; then files | cut -f1 | uniq; exit; fi
NAME=$1 VERSION=$2 APK=$(realpath -m "$3")
SDK=${ANDROID_HOME:-/opt/android-sdk}
BT=$SDK/build-tools/37.0.0
. "$ROOT/android/signer.sh"
JAR=$SDK/platforms/android-37.0/android.jar
W=$(mktemp -d "${TMPDIR:-/tmp}/keshii-data.XXXXXX")
trap 'rm -rf "${W:?}"' EXIT
mkdir "$W/assets"
cd "$ROOT/assets"
LIST=$(files | awk -F'\t' -v n="$NAME" '$1 == n { print $2 }')
[ -n "$LIST" ] || { echo "there is no $NAME; $(files | cut -f1 | uniq | tr '\n' ' ')"; exit 1; }
while read -r f; do mkdir -p "$W/assets/$(dirname "$f")"; cp -l "$f" "$W/assets/$f" 2>/dev/null || cp "$f" "$W/assets/$f"; done <<< "$LIST"
{ echo "version $VERSION"; xargs -d '\n' sha256sum <<< "$LIST"; } > "$W/lock"
sed "s/NAME/$NAME/g" "$ROOT/android/data/AndroidManifest.xml" > "$W/AndroidManifest.xml"
"$BT/aapt2" link -o "$W/base.apk" -I "$JAR" --manifest "$W/AndroidManifest.xml" --min-sdk-version 37 --target-sdk-version 37 \
  --version-code "$VERSION" --version-name "$VERSION" -A "$W/assets" -0 pack -0 dic
"$BT/zipalign" -f -P 16 4 "$W/base.apk" "$W/aligned.apk"
"$BT/apksigner" sign "${SIGN[@]}" --out "$APK" "$W/aligned.apk"
. "$ROOT/android/signer.sh" check "$APK"
cp "$W/lock" "$ROOT/android/data/$NAME.lock"
ls -l "$APK"
