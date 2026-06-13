# Release Checklist

This project currently ships a Linux x86_64 dynamic Qt build.

## Required Local Tooling

- CMake 3.16 or newer
- C++17 compiler
- Qt 5.15 Widgets, SerialPort, and Test development packages
- `ctest`, `timeout`, `tar`, and `sha256sum`

## One Command Package

```bash
scripts/package_release.sh
```

The script performs the release gate in this order:

1. Configure CMake.
2. Build the normal executable.
3. Run the full CTest suite.
4. Build `NekoCom.stripped`.
5. Run offscreen startup checks for both executables.
6. Copy binaries into `dist/`.
7. Create `dist/NekoCom-current-linux-x86_64.tar.gz`.
8. Create `dist/NekoCom-current-linux-x86_64.tar.gz.sha256`.
9. Print byte sizes and archive contents.

`timeout` returning `124` is expected in startup checks because the GUI starts successfully and keeps running.

## Manual Verification Commands

```bash
cmake -S . -B build
cmake --build build -j4
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
cmake --build build --target nekocom_stripped
QT_QPA_PLATFORM=offscreen timeout 3s ./build/NekoCom
QT_QPA_PLATFORM=offscreen timeout 3s ./build/NekoCom.stripped
```

## Release Artifacts

- `dist/NekoCom`
- `dist/NekoCom.stripped`
- `dist/README.txt`
- `dist/LICENSE`
- `dist/THIRD_PARTY_NOTICES.md`
- `dist/NekoCom-current-linux-x86_64.tar.gz`
- `dist/NekoCom-current-linux-x86_64.tar.gz.sha256`

The archive contains only:

```text
NekoCom
NekoCom.stripped
README.txt
LICENSE
THIRD_PARTY_NOTICES.md
```

`third_party/`, `docs/`, `tests/`, and build outputs are not included in the runtime archive.

## Runtime Dependencies

This package is dynamically linked and expects compatible system libraries, including Qt 5 Widgets and Qt 5 SerialPort.
Check the exact local dependency list with:

```bash
ldd dist/NekoCom.stripped
```
