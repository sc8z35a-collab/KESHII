S=/tmp/claude-0/s/409333587856/scratchpad; cd /home/user/KESHII; V=${1:-0.6-dev1} C=${2:-7}
export KEYSTORE=$S/keys/keshii.jks KEYSTORE_PASS=$(cat $S/keys/pass)
A=$S/apk/KESHII-$V.apk; B=/opt/android-sdk/build-tools/37.0.0
BUILD_DIR=$S/apk/arm VERSION_CODE=$C VERSION_NAME=$V ./android/build.sh $A > $S/t/apk.log 2>&1; echo "apk $?"; grep "in the game itself" $S/t/apk.log
$B/apksigner verify --print-certs $A 2>/dev/null | grep SHA-256 | cut -c1-80
$B/aapt2 dump badging $A | grep -E "^package|native-code"
# every file is there, in the game or in a package, and it is the newest one
(cd assets && find . -type f | sed 's,^\./,,' | LC_ALL=C sort | xargs -d '\n' sha256sum) > $S/t/now.lock
unzip -l $A | grep -o 'assets/.*' | sed 's,assets/,,' > $S/t/inside.txt; unzip -p $A assets/packages.txt
grep -vxFf <(cat android/data/*.lock) $S/t/now.lock | cut -c67- | grep -vxFf $S/t/inside.txt && echo "MISSING"; ls -la $A
