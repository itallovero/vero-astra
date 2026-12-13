#!/usr/bin/env bash
# Publish the verified static ZIP to the existing Pages source. Never force-push.
set -euo pipefail
test "$(git remote get-url origin)" = https://github.com/itallovero/vero-astra.git || test "$(git remote get-url origin)" = https://github.com/itallovero/vero-astra
git fetch origin refs/heads/gh-pages:refs/remotes/origin/gh-pages
previous=$(git rev-parse refs/remotes/origin/gh-pages)
stage=$(mktemp -d)
mkdir -p "$stage/html"
(cd build && sha256sum -c SHA256SUMS.txt)
unzip -q build/VERO-CITY-Web.zip -d "$stage/html"
test -s "$stage/html/play/city.wasm"
test -e "$stage/html/.nojekyll"
cmp "$stage/html/play/orla.bin" build/web/play/orla.bin
tree=$(
  export GIT_INDEX_FILE="$stage/index" GIT_DIR="$(git rev-parse --absolute-git-dir)" GIT_WORK_TREE="$stage/html"
  cd "$stage/html"
  git read-tree --empty
  git add -f -- .
  git write-tree
)
if test "$tree" = "$(git rev-parse "$previous^{tree}")"; then
    echo "O site já está em gh-pages."
    exit 0
fi
git diff --stat "$previous" "$tree"
if test "${1:-}" = "--publish"; then
    next=$(git commit-tree "$tree" -p "$previous" -m "Web Edition de $(git rev-parse --short HEAD)")
    git push origin "$next:refs/heads/gh-pages"
    # GITHUB_TOKEN pushes don't dispatch the conventional branch workflow automatically.
    if test "${GITHUB_ACTIONS:-}" = true; then
        gh api -X POST repos/itallovero/vero-astra/pages/builds
    fi
fi
