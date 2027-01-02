#!/bin/bash
# last.sh <artifact> <folder>: the newest one of that name of any run, unpacked; nothing if there is none (GH_TOKEN)
id=$(gh api "repos/$GITHUB_REPOSITORY/actions/artifacts?name=$1&per_page=50" --jq '[.artifacts[] | select(.expired | not)] | sort_by(.created_at) | last | .id // empty'); [ -n "$id" ] || exit 0
mkdir -p "$2"; z=$(mktemp -u "${RUNNER_TEMP:-/tmp}/a.XXXXXX"); gh api "repos/$GITHUB_REPOSITORY/actions/artifacts/$id/zip" > "$z" && unzip -q -o "$z" -d "$2"; rm -f "$z"; echo "$1: $(find "$2" -type f | wc -l) files"
