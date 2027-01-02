#!/bin/bash
# apk.sh: the package into apk/. K = the secret KESHII_SIGN_KEY; without it everything is made the same and signed by nobody.
set -uo pipefail
mkdir -p fail apk; read -r VERSION_CODE VERSION_NAME < android/version; export VERSION_CODE VERSION_NAME BUILD_DIR=$RUNNER_TEMP/apk SIGN_KEY=$RUNNER_TEMP/sign.der
trap 'rm -f "$SIGN_KEY"' EXIT
if [ -n "${K:-}" ]; then (umask 077; base64 -d <<< "$K" > "$SIGN_KEY" 2> /dev/null)
    if [ "$(openssl pkey -inform DER -in "$SIGN_KEY" -pubout 2> /dev/null)" = "$(openssl x509 -in android/keshii_cert.pem -noout -pubkey)" ]; then echo "::notice title=key::yes, the key belongs to the certificate"
    else echo "::error title=key::no, the key does not belong to the certificate"; echo "the signing key does not belong to android/keshii_cert.pem" > fail/key.txt; exit 0; fi
else echo "::notice title=apk::no signing key, the package is only compiled"; openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out n.pem; openssl pkcs8 -topk8 -nocrypt -in n.pem -outform DER -out "$SIGN_KEY"; rm n.pem; openssl req -x509 -key "$SIGN_KEY" -keyform DER -subj /CN=nobody -days 2 -out android/keshii_cert.pem; fi
unset K
no() { grep -E 'error|FAIL|rror:|undefined|not found|No such' "$1" | cut -c1-300 | head -30 > "fail/$2.txt"; [ -s "fail/$2.txt" ] || tail -n 15 "$1" | cut -c1-300 > "fail/$2.txt"; }
# One file with everything in it (A-79), never more than 650 MB (679). What is too big for the repository comes from the newest artifacts: skins, clothes
# and cars (surfaces-living), and the cries (cries-pack; the recorded sentences, voice-packs, stay out: they are made on the phone, A-81).
tools/ci/last.sh surfaces-living new; cp new/*.ktex assets/world/ 2> /dev/null; tools/ci/last.sh cries-pack packs; cp packs/sounds*.pack assets/ 2> /dev/null; rm -rf new packs
python3 tools/ci/slim.py assets 1024 > slim.log 2>&1 || no slim.log slim; cat slim.log; export WHOLE=1
android/build.sh "apk/KESHII-$VERSION_NAME.apk" > apk.log 2>&1 || no apk.log apk
S=$(stat -c %s "apk/KESHII-$VERSION_NAME.apk" 2> /dev/null || echo 0); echo "::notice title=size::$((S / 1000000)) MB: $(cd assets; for k in "the voice:voice.net words.dic" "cries and noises:sounds*.pack" "surfaces:world/t*" "shapes:*.kwld *.kmsh" "light:*_lm*.ktex world/*_*.ktex world/c*.ktex sky*.ktex"; do echo -n "${k%%:*} $(tar c ${k#*:} 2> /dev/null | gzip -6 | wc -c | awk '{print int($1 / 1e6)}') "; done)"
[ "$S" -le 650000000 ] || echo "the package has $((S / 1000000)) MB, more than 650" > fail/size.txt
rm -f apk/*.idsig; grep "in the game itself" apk.log; ls -l apk; cat fail/* 2> /dev/null; true
