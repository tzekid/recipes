#!/usr/bin/env bash
# The Caddy site is installed once. Publishing thereafter changes only a symlink.
set -euo pipefail
cd "$(dirname "$0")/.."
host=${1:?Pass the SSH host for the configured site}
root=/etc/caddy/conf.d/recipes-site
revision=$(git rev-parse --verify HEAD)
test "$(git branch --show-current)" = master
test -z "$(git status --porcelain)"
make clean all
release=$(ssh "$host" "mkdir -p $root/releases && mktemp -d $root/releases/$revision.XXXXXX")
COPYFILE_DISABLE=1 tar --format=ustar --no-xattrs -C build/site -czf - . | ssh "$host" "tar -xzf - -C '$release' && chmod -R a+rX '$release'"
ssh "$host" "ln -s '$release' '$release.link' && mv -Tf '$release.link' '$root/current'"
echo "Published $revision"
