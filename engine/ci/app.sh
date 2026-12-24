#!/usr/bin/env bash
# The UI process with the tab screen, and the package: OrbisWeb's release with our eboot.bin, name and icon.
#   app.sh   -> ~/out/PS4-WebApp-<version>.pkg and SHA256SUMS
source "$(dirname "$0")/common.sh"
source "$HOME/wisp/scripts/env.sh"
VERSION="$(cat "$ENGINE/VERSION")"                     # 0.2.0
IFS=. read -r major minor patch <<<"$VERSION"
APP_VER="$(printf '%02d.%d%d' "$major" "$minor" "$patch")"   # 00.20: what the PS4 compares
TITLE_ID=WEBA00001
export CONTENT_ID=IV0000-WEBA00001_00-PS4WEBAPP0000000
B="$WB/build/app"
OUT="$HOME/out"
mkdir -p "$B" "$OUT" "$WISP_LOGS"

say "Compile the UI"
tar -C "$WB" -xf "$HOME/webkit-ui/webkit-ui.tar.zst" --use-compress-program=zstd
# the UI's two header-only libraries, which OrbisWeb expects in the kit's sysroot
headers() {  # headers <file> <folder in it>
    fetch "$1" "$PSB/src"
    tar xf "$PSB/src/$1" -C "$PS4_SYSROOT/include" --strip-components=2 --wildcards "*/include/$2/*"
}
headers fmt-11.2.0.tar.gz fmt
headers rapidjson-24b5e7a.tar.gz rapidjson
# libpng's CMake doesn't count the PS4 as Unix and names its library otherwise than its own .pc file does
[ -e "$PS4_SYSROOT/lib/libpng16.a" ] || ln -s "$(basename "$(readlink -f "$PS4_SYSROOT/lib/libpng.a")")" "$PS4_SYSROOT/lib/libpng16.a"
env -u CFLAGS -u CXXFLAGS -u CPPFLAGS -u LDFLAGS -u LIBS \
    cmake -S "$WISP/app" -B "$B" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$WISP/scripts/wisp-toolchain.cmake" \
    -DWISP_NO_POISON=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DWISP_VERSION="$APP_VER" \
    -DWISP_UI_ONLY=ON -DPS4_KIT_NETFS=OFF
ninja -C "$B" -k 20 -j"$WISP_JOBS" wisp_eboot
ls -l "$B/wisp" "$B/wisp_eboot"
end

say "Package"
# PkgTool.Core needs OpenSSL 1.1, which Ubuntu 24.04 no longer has: 20.04's, unpacked beside
if [ ! -f "$HOME/openssl11/libssl.so.1.1" ]; then
    fetch libssl1.1_1.1.1f-1ubuntu2_amd64.deb "$HOME/openssl11"
    dpkg-deb --fsys-tarfile "$HOME"/openssl11/*.deb | tar x -C "$HOME/openssl11" --strip-components=4 --wildcards '*.so.1.1'
fi
export LD_LIBRARY_PATH="$HOME/openssl11${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
PKGTOOL="$OPENORBIS/bin/linux/PkgTool.Core"
REL="$HOME/release"
fetch OrbisWeb-v01.10.pkg "$REL"
STAGE="$B/stage"
rm -rf "$REL/x" "$STAGE"; mkdir -p "$REL/x"
"$PKGTOOL" pkg_extract "$REL/OrbisWeb-v01.10.pkg" "$REL/x" > /dev/null
mv "$REL/x/uroot" "$STAGE"
rm -rf "$STAGE/sce_sys"; mkdir -p "$STAGE/sce_sys" "$STAGE/wisp/licenses" "$STAGE/wisp/no-gio-modules"
touch "$STAGE/wisp/no-gio-modules/.keep"               # (an empty folder is lost in a package)
cp "$B/wisp_eboot/eboot.bin" "$STAGE/eboot.bin"
cp "$ENGINE/../assets/icon0.png" "$STAGE/sce_sys/icon0.png"
cp "$WISP/LICENSE" "$STAGE/wisp/licenses/OrbisWeb-GPL-2.0.txt"
cp "$ENGINE/CREDITS.txt" "$STAGE/wisp/licenses/CREDITS.txt"
PKG="$(NO_RIGHT_SPRX=1 bash "$HOME/ps4-kit/scripts/make-pkg.sh" "$STAGE" "$TITLE_ID" "PS4 WebApp" "$APP_VER" \
    PS4WEBAPP0000000 "$B/pkg" | tail -1)"
mv "$PKG" "$OUT/PS4-WebApp-$VERSION.pkg"
"$PKGTOOL" pkg_validate "$OUT/PS4-WebApp-$VERSION.pkg" | tail -30
(cd "$OUT" && sha256sum *.pkg | tee SHA256SUMS)
# the program with its symbols: a crash log is read against it
zstd -q -T0 -f "$B/wisp" -o "$OUT/eboot-$VERSION.elf.zst"
ls -l "$OUT"
end
