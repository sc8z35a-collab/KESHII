#!/bin/bash
# apk.sh [data]: the packages into apk/. K = the secret KESHII_SIGN_KEY; without it everything is made the same and signed by nobody.
# Surfaces (artifact "surfaces") and recordings ("voice-packs") that are too big for the repository are put in first; what the data packages hold is
# kept as artifact "locks", so that later packages of the game leave it out.
set -uo pipefail
DATA_VERSION=${DATA_VERSION:-$((($(date +%s) - 1767225600) / 600))}        # grows by itself: ten minutes each
mkdir -p fail apk; read -r VERSION_CODE VERSION_NAME < android/version; export VERSION_CODE VERSION_NAME BUILD_DIR=$RUNNER_TEMP/apk SIGN_KEY=$RUNNER_TEMP/sign.der
trap 'rm -f "$SIGN_KEY"' EXIT
if [ -n "${K:-}" ]; then (umask 077; base64 -d <<< "$K" > "$SIGN_KEY" 2> /dev/null)
    if [ "$(openssl pkey -inform DER -in "$SIGN_KEY" -pubout 2> /dev/null)" = "$(openssl x509 -in android/keshii_cert.pem -noout -pubkey)" ]; then echo "::notice title=key::yes, the key belongs to the certificate"
    else echo "::error title=key::no, the key does not belong to the certificate"; echo "the signing key does not belong to android/keshii_cert.pem" > fail/key.txt; exit 0; fi
else echo "::notice title=apk::no signing key, the package is only compiled"; openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out n.pem; openssl pkcs8 -topk8 -nocrypt -in n.pem -outform DER -out "$SIGN_KEY"; rm n.pem; openssl req -x509 -key "$SIGN_KEY" -keyform DER -subj /CN=nobody -days 2 -out android/keshii_cert.pem; fi
unset K
no() { grep -E 'error|FAIL|rror:|undefined|not found|No such' "$1" | cut -c1-300 | head -30 > "fail/$2.txt"; [ -s "fail/$2.txt" ] || tail -n 15 "$1" | cut -c1-300 > "fail/$2.txt"; }
if [ "${1:-}" = data ]; then
    tools/ci/last.sh surfaces new && cp new/*.ktex assets/world/ 2> /dev/null; tools/ci/last.sh voice-packs assets; rm -rf new assets/counts.txt android/data/*.lock
    for n in $(android/data.sh names); do android/data.sh "$n" "$DATA_VERSION" "apk/KESHII-$n-$DATA_VERSION.apk" > data.log 2>&1 || no data.log "data-$n"; tail -n 1 data.log; done
    mkdir -p locks; cp android/data/*.lock locks/
else
    tools/ci/last.sh locks locks; if ls locks/*.lock > /dev/null 2>&1; then rm -f android/data/*.lock; cp locks/*.lock android/data/; rm -f assets/world/t*.ktex; fi
fi
android/build.sh "apk/KESHII-$VERSION_NAME.apk" > apk.log 2>&1 || no apk.log apk
rm -f apk/*.idsig; grep "in the game itself" apk.log; ls -l apk; cat fail/* 2> /dev/null; true
