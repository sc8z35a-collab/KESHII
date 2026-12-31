#!/bin/bash
# look.sh <job> <folder>: the pictures that a job wrote into its log (show.py), as files
mkdir -p "$2"; gh api "repos/${GITHUB_REPOSITORY:-sc8z35a-collab/keshii}/actions/jobs/$1/logs" | cut -c30- | tr -d '\r' | awk -v d="$2" '/^PICTURE /{f=d "/" $2 ".b64"; printf "" > f; next} /^END$/{f=""} f{print > f}'
for f in "$2"/*.b64; do base64 -d "$f" > "${f%.b64}.webp" && rm "$f" && ls "${f%.b64}.webp"; done
