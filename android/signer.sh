# How packages are signed; read by build.sh and data.sh.  . signer.sh          sets SIGN      . signer.sh check <apk>      signed at all, and by whom it should be?
if [ "${1:-}" = check ]; then
    "$BT/apksigner" verify --min-sdk-version 37 "$2"
    if [ -n "${SIGN_KEY:-}" ]; then
        want=$(openssl x509 -in "$ROOT/android/keshii_cert.pem" -outform DER | sha256sum | cut -c1-64)
        "$BT/apksigner" verify --min-sdk-version 37 --print-certs "$2" | grep -q "SHA-256 digest: $want" || { echo "FAIL signed by somebody else: $2"; exit 1; }
    fi
elif [ -n "${SIGN_KEY:-}" ]; then SIGN=(--key "$SIGN_KEY" --cert "$ROOT/android/keshii_cert.pem")
else SIGN=(--ks "$KEYSTORE" --ks-key-alias keshii --ks-pass env:KEYSTORE_PASS --key-pass env:KEYSTORE_PASS)
fi
