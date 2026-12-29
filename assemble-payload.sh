#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
ROOT="$(pwd -P)"
NAME=harbour-ragtime-racer
VERSION=1.0.0
ENGINE="$ROOT/build/native/cmake-engine/tuxracer8020"
WORK="$ROOT/build/package/rebuilt-v1.0.0"
test -x "$ENGINE"
readelf -h "$ENGINE" | grep 'Machine:.*AArch64'
test ! -e "$WORK"
test ! -L "$WORK"
mkdir -p "$(dirname "$WORK")"
TMP="$(mktemp -d "$(dirname "$WORK")/.rebuild-rpm.XXXXXX")"
trap 'rm -rf -- "$TMP"' EXIT
PAYLOAD="$TMP/$NAME-$VERSION-payload"
TOP="$TMP/rpmbuild"
mkdir -p "$PAYLOAD" "$TOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
cp -a "$ROOT/runtime/usr" "$PAYLOAD/"
install -m 755 "$ENGINE" "$PAYLOAD/usr/bin/$NAME-engine"
# The original candidate notice describes the accepted reference ELF.
# Record the independently built executable's checksum separately.
(
    cd "$PAYLOAD"
    sha256sum "usr/bin/$NAME-engine" > "usr/share/doc/$NAME/rebuilt-engine.sha256"
    find usr -type f -print0 | sort -z | xargs -0 sha256sum > "$TMP/payload.sha256"
    sha256sum -c "$TMP/payload.sha256" >/dev/null
)
tar -C "$TMP" -czf "$TOP/SOURCES/$NAME-$VERSION-payload.tar.gz" "$NAME-$VERSION-payload"
install -m 644 "$ROOT/rpm/$NAME.spec" "$TOP/SPECS/$NAME.spec"
mv -T "$TMP" "$WORK"
trap - EXIT
echo "Rebuilt RPM inputs: $WORK"
