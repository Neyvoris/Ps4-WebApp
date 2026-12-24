#!/usr/bin/env bash
# The kit's sysroot (libc++ 21, zlib, libpng, OpenSSL) and OrbisWeb's libraries, media, aria2 and libarchive.
# What a run finished is kept (the .done files), so a run after a failure goes on from there.
source "$(dirname "$0")/common.sh"
source "$HOME/ps4-kit/toolchain/env.sh"
DONE="$PSB/build/.done"; mkdir -p "$DONE" "$PSB/src" "$PSB/logs"

prune() {  # what the next steps (and a run after a failure) don't need: unpacked sources and object files
    find "$WB/src" "$PSB/src" -mindepth 1 -maxdepth 1 -type d ! -name mesa -exec rm -rf {} + 2>/dev/null || true
    find "$WB/build" "$PSB/build" -mindepth 1 -maxdepth 2 -type d ! -name .done ! -path "$WB/build/deps" \
        ! -path "$WB/build/media" ! -path "$WB/build/archive" -exec rm -rf {} + 2>/dev/null || true
    [ ! -f "$DONE/all" ] || rm -rf "$HOME/pschrome-build" "$WB"/src/*.tar.* "$PSB"/src/*.t*z*
}
trap prune EXIT

step() {  # step <name> <function>: once; its log's end when it fails
    [ -f "$DONE/$1" ] && return 0
    echo "== $1"
    set +e
    ( set -euo pipefail; "$2" ) > "$PSB/logs/$1.log" 2>&1
    local rc=$?
    set -e
    if [ $rc -ne 0 ]; then echo "!! $1 failed"
        grep -E -A6 "error:|Error at" "$PSB/logs/$1.log" | cut -c1-300 | head -60 || true
        echo "-- the end of its log"; tail -12 "$PSB/logs/$1.log" | cut -c1-300; exit 1; fi
    touch "$DONE/$1"
}
unpack() {  # unpack <file>: a new folder in $PSB/src with what the archive's one folder holds
    fetch "$1" "$PSB/src"
    local d="$PSB/src/${1%.tar.*}"
    rm -rf "$d"; mkdir -p "$d"; tar xf "$PSB/src/$1" -C "$d" --strip-components=1
    cd "$d"
}
# C as generic Unix, no headers of the build machine (OrbisWeb's scripts/env.sh says why)
CFLAGS_KIT="--target=$PS4_TARGET -D_GNU_SOURCE -D__PS4__ -D__OPENORBIS__ -D__ORBIS__ -DPS4 -D__BSD_VISIBLE -D_BSD_SOURCE \
 -U__FreeBSD__ -fPIC -funwind-tables -march=btver2 -isysroot $OPENORBIS -nostdlibinc -isystem $PS4_SYSROOT/libc-overlay \
 -isystem $PS4_SYSROOT/include -isystem $OPENORBIS/include -O2 -g1 -ffunction-sections -fdata-sections"

libcxx() { bash "$HOME/ps4-kit/toolchain/build-libcxx.sh"; }
zlib() {
    unpack zlib-1.3.1.tar.gz
    CC="$PS4_CC" AR="$PS4_AR" RANLIB="$PS4_RANLIB" CFLAGS="$CFLAGS_KIT" \
        ./configure --static --uname=FreeBSD --prefix="$PS4_SYSROOT"
    make -j"$JOBS" libz.a
    make install
}
png() {
    unpack libpng-1.6.50.tar.xz
    ps4_cmake -G Ninja -S . -B build -DCMAKE_INSTALL_PREFIX="$PS4_SYSROOT" -DCMAKE_INSTALL_LIBDIR=lib \
        -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_TOOLS=OFF \
        -DZLIB_INCLUDE_DIR="$PS4_SYSROOT/include" -DZLIB_LIBRARY="$PS4_SYSROOT/lib/libz.a"
    ninja -C build -j"$JOBS" install
}
ssl() {  # (aria2 and glib-networking use it; the legacy provider built in, no programs and no modules)
    unpack openssl-3.5.0.tar.gz
    # the C library is musl: strerror_r is POSIX's, whatever _GNU_SOURCE says
    sed -i -e 's/^#elif defined(_GNU_SOURCE)$/#elif defined(_GNU_SOURCE) \&\& !defined(__PS4__)/' \
        -e 's/^#elif (defined(_POSIX_C_SOURCE) \&\& _POSIX_C_SOURCE >= 200112L) || \\$/#elif defined(__PS4__) || (defined(_POSIX_C_SOURCE) \&\& _POSIX_C_SOURCE >= 200112L) || \\/' \
        crypto/o_str.c
    grep -c __PS4__ crypto/o_str.c
    # its seed: ps4-kit's getentropy (the PS4 kernel's random numbers). A weak reference would not take it from
    # an archive, and create-fself refuses one that stays open
    sed -i '/extern int getentropy(/s/ __attribute__((weak))//' providers/implementations/rands/seeding/rand_unix.c
    grep -n 'extern int getentropy(.*length);$' providers/implementations/rands/seeding/rand_unix.c
    env -u CFLAGS -u CXXFLAGS -u CPPFLAGS -u LDFLAGS \
        ./Configure BSD-x86_64 no-shared no-module no-dso no-tests no-docs no-apps no-async no-quic no-engine enable-legacy \
        --prefix="$PS4_SYSROOT" --libdir=lib --openssldir=/app0/wisp/ssl \
        CC="$PS4_CC" AR="$PS4_AR" RANLIB="$PS4_RANLIB" $CFLAGS_KIT
    make -k -j"$JOBS" build_libs
    make install_dev
}
headers() {  # Khronos' headers from Mesa's tree, as build-deps.sh takes them
    fetch mesa-include-26.0.8.tar.gz "$PSB/src"
    rm -rf "$PSB/src/mesa"; mkdir -p "$PSB/src/mesa"
    tar xf "$PSB/src/mesa-include-26.0.8.tar.gz" -C "$PSB/src/mesa" --strip-components=1
    ls "$PSB/src/mesa/include"
}
icuhost() {  # ICU's own tools for the build machine: a cross build of ICU needs them
    fetch icu4c-77_1-src.tgz "$PSB/src"
    local h="$HOME/pschrome-build"
    rm -rf "$h"; mkdir -p "$h/src" "$h/build/icu-host"
    tar xf "$PSB/src/icu4c-77_1-src.tgz" -C "$h/src"
    # its data's file list is written into a folder that a parallel make may not have made yet
    sed -i 's|^\$(PKGDATA_LIST): .*|&\n\t@mkdir -p $(TMP_DIR)|' "$h/src/icu/source/data/Makefile.in"
    grep -n -A2 '^$(PKGDATA_LIST)' "$h/src/icu/source/data/Makefile.in"
    cd "$h/build/icu-host"
    CC=gcc CXX=g++ "$h/src/icu/source/runConfigureICU" Linux --disable-tests --disable-samples --disable-extras \
        --with-data-packaging=archive
    make -j"$JOBS"
}
tree() {
    mkdir -p "$WB/host/bin"
    ln -sf /usr/bin/glib-compile-resources "$WB/host/bin/glib-compile-resources"
    bash "$HOME/wisp/scripts/setup-tree.sh"
}

step libcxx libcxx
step zlib zlib
step png png
step ssl-2 ssl     # (-2: built again where a kept build has the one before)
step headers headers
step icu-host icuhost
step tree tree

for f in brotli-1.1.0.tar.gz expat-2.7.1.tar.xz libffi-3.4.8.tar.gz pcre2-10.45.tar.bz2 glib-2.86.5.tar.xz \
         libpsl-0.21.5.tar.gz nghttp2-1.65.0.tar.xz sqlite-autoconf-3500100.tar.gz libsoup-3.6.6.tar.xz \
         glib-networking-2.80.1.tar.xz libxml2-2.14.4.tar.xz libtasn1-4.21.0.tar.gz libgpg-error-1.61.tar.bz2 \
         libgcrypt-1.12.4.tar.bz2 freetype-2.13.3.tar.xz harfbuzz-11.2.1.tar.xz fontconfig-2.16.0.tar.xz \
         libjpeg-turbo-3.1.0.tar.gz libwebp-1.5.0.tar.gz xkbcommon-1.10.0.tar.gz libepoxy-1.5.10.tar.gz; do
    fetch "$f" "$WB/src"
done
bash "$HOME/wisp/scripts/build-deps.sh"
bash "$HOME/wisp/scripts/build-media.sh"
[ -f "$WB/aria2/lib/libaria2.a" ] || bash "$HOME/wisp/scripts/build-aria2.sh"
bash "$HOME/wisp/scripts/build-archive.sh"
touch "$DONE/all"
