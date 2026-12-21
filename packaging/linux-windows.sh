#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
[[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
deps=${DEPS:-/tmp/stand}
mkdir -p dist
for suffix in Windows-x64.zip Linux-x64.tar.gz macOS-universal.zip; do
  cp "Downloads/Chispa-$suffix" "dist/Chispa-$v-$suffix"
done
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Chispa --platform linux
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Chispa --platform windows
makensis -V2 "-DVERSION=$v" "-DSDL_DLL=$(realpath "$deps/win/SDL2.dll")" packaging/windows.nsi

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 755 "$root"
mkdir -p "$root"/{DEBIAN,usr/lib/chispa-timbales/vst3,usr/share/doc/chispa}
install -m755 packaging/debian/config "$root/DEBIAN/"
sh Source/vendor/pulso/common/tools/build/debian/hooks.sh "$root" Chispa chispa-timbales "$v"
install -m644 packaging/debian/templates "$root/DEBIAN/"
cat > "$root/DEBIAN/control" <<CONTROL
Package: chispa-timbales
Version: $v
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Chispa contributors <100535891+lambdawalker@users.noreply.github.com>
Depends: debconf, libc6, libstdc++6, libgcc-s1, libasound2t64 | libasound2, libx11-6, libx11-xcb1, libxcb1, libxext6, libxrandr2, libcairo2
Description: Chispa physical modeling timbales instrument
 Standalone application and stereo and multi-output VST3 and CLAP plug-ins.
CONTROL
mkdir -p "$root/usr/bin"
install -Dm755 Source/standalone/out/Chispa "$root/usr/lib/chispa-timbales/Chispa"
install -Dm644 "$deps/linux/libSDL2-2.0.so" "$root/usr/lib/chispa-timbales/libSDL2-2.0.so.0"
ln -s ../lib/chispa-timbales/Chispa "$root/usr/bin/chispa"
install -Dm644 packaging/chispa.desktop "$root/usr/share/applications/chispa.desktop"
cp -r bin/{Chispa,ChispaMulti}-"$v".vst3 "$root/usr/lib/chispa-timbales/vst3/"
cp Source/standalone/PLAY.txt "$root/usr/share/doc/chispa/"
notices="$root/usr/share/doc/chispa/copyright"
cat Source/standalone/out/Chispa.app/Contents/Resources/Notices.txt > "$notices"
for license in Source/DPF/LICENSE Source/DPF/dgl/src/pugl-upstream/COPYING Source/vendor/{bx,bgfx,bimg}/LICENSE; do
  printf '\n%s\n' "$license" >> "$notices"
  cat "$license" >> "$notices"
done
mkdir -p "$root/usr/lib/clap"
cp bin/{Chispa,ChispaMulti}-"$v".clap "$root/usr/lib/clap/"
dpkg-deb --root-owner-group --build "$root" "dist/Chispa-${v}-Linux-amd64.deb"
uv run -m zipfile -c "dist/Chispa-$v-Linux-VST3.zip" bin/{Chispa,ChispaMulti}-"$v".vst3 "$notices" Source/standalone/PLAY.txt
