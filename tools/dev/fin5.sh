S=/tmp/claude-0/s/409333587856/scratchpad; cd /home/user/KESHII
export KEYSTORE=$S/keys/keshii.jks KEYSTORE_PASS=$(cat $S/keys/pass)
BUILD_DIR=$S/apk/arm VERSION_CODE=6 VERSION_NAME=0.5 ./android/build.sh $S/apk/KESHII-0.5.apk > $S/t/apk.log 2>&1; echo "apk $?"
B=/opt/android-sdk/build-tools/37.0.0; A=$S/apk/KESHII-0.5.apk
$B/zipalign -c -P 16 4 $A; echo "align $?"
$B/apksigner verify --print-certs $A | grep SHA-256 | cut -c1-80
$B/aapt2 dump badging $A | grep -E "^package|minSdk|native-code"
diff <(cd assets; find . -type f | sed 's,^\./,,' | sort) <(unzip -l $A | grep -o 'assets/.*' | sed 's,assets/,,' | sort) | head
unzip -p $A assets/sounds.pack | cmp - assets/sounds.pack && echo "sound same"
for f in assets/sounds?.pack; do [ -e $f ] && unzip -p $A $f | cmp - $f && echo "$f same"; done; ls -la $A
