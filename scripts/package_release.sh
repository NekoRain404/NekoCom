#!/usr/bin/env sh
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
DIST_DIR="${DIST_DIR:-$ROOT_DIR/dist}"
PACKAGE_NAME="${PACKAGE_NAME:-NekoCom-current-linux-x86_64.tar.gz}"
THREADS="${THREADS:-4}"

cmake -S "$ROOT_DIR" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" -j"$THREADS"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$BUILD_DIR" --output-on-failure
cmake --build "$BUILD_DIR" --target nekocom_stripped

QT_QPA_PLATFORM=offscreen timeout 3s "$BUILD_DIR/NekoCom" || status=$?
if [ "${status:-0}" -ne 124 ]; then
    echo "NekoCom startup check failed with status ${status:-0}" >&2
    exit 1
fi
unset status

QT_QPA_PLATFORM=offscreen timeout 3s "$BUILD_DIR/NekoCom.stripped" || status=$?
if [ "${status:-0}" -ne 124 ]; then
    echo "NekoCom.stripped startup check failed with status ${status:-0}" >&2
    exit 1
fi
unset status

mkdir -p "$DIST_DIR"
cp "$BUILD_DIR/NekoCom" "$DIST_DIR/NekoCom"
cp "$BUILD_DIR/NekoCom.stripped" "$DIST_DIR/NekoCom.stripped"
cp "$ROOT_DIR/LICENSE" "$DIST_DIR/LICENSE"
cp "$ROOT_DIR/THIRD_PARTY_NOTICES.md" "$DIST_DIR/THIRD_PARTY_NOTICES.md"

tar -czf "$DIST_DIR/$PACKAGE_NAME" -C "$DIST_DIR" NekoCom NekoCom.stripped README.txt LICENSE THIRD_PARTY_NOTICES.md
sha256sum "$DIST_DIR/$PACKAGE_NAME" > "$DIST_DIR/$PACKAGE_NAME.sha256"

wc -c "$DIST_DIR/NekoCom" "$DIST_DIR/NekoCom.stripped" "$DIST_DIR/$PACKAGE_NAME"
tar -tzf "$DIST_DIR/$PACKAGE_NAME"
cat "$DIST_DIR/$PACKAGE_NAME.sha256"
