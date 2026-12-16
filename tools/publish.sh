#!/usr/bin/env bash
# Publish the static explorer without carrying over files from previous builds.
set -euo pipefail
cd "$(dirname "$0")/.."
source_commit=$(git rev-parse --short HEAD)
remote=$(git remote get-url --push origin)
if [[ -n $(git status --porcelain) ]]; then
    echo "Commit or set aside local changes before publishing." >&2
    exit 1
fi

site=$(mktemp -d)
trap 'rm -rf -- "$site"' EXIT
tools/build.sh "$site"
touch "$site/.nojekyll"

cd "$site"
git init -q -b gh-pages
git remote add origin "$remote"
previous=$(git ls-remote --heads origin refs/heads/gh-pages)
if [[ -n "$previous" ]]; then
    git fetch --depth=1 origin gh-pages
    git reset --mixed --quiet FETCH_HEAD
fi
git add --all --force
if git diff --cached --quiet; then
    echo "The published site is up to date."
    exit 0
fi
git commit -m "Publish explorer from $source_commit"
git push origin HEAD:refs/heads/gh-pages
