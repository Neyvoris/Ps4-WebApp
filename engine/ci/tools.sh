#!/usr/bin/env bash
# The build machine's own tools and the two source trees (every job runs this first).
source "$(dirname "$0")/common.sh"

say "Packages"
export NEEDRESTART_SUSPEND=1
apt() { sudo -E apt-get "$@" > /tmp/apt.log 2>&1 || { tail -40 /tmp/apt.log; exit 1; }; }
command -v curl > /dev/null || { apt update; apt install -y curl ca-certificates; }
sudo install -d -m 755 /etc/apt/keyrings
curl -fsSL https://apt.llvm.org/llvm-snapshot.gpg.key | sudo tee /etc/apt/keyrings/llvm.asc > /dev/null
echo "deb [signed-by=/etc/apt/keyrings/llvm.asc] https://apt.llvm.org/noble/ llvm-toolchain-noble-$CLANG_VER main" \
    | sudo tee /etc/apt/sources.list.d/llvm-$CLANG_VER.list > /dev/null
apt update
apt install -y --no-install-recommends clang-$CLANG_VER lld-$CLANG_VER llvm-$CLANG_VER ninja-build gperf \
    unifdef ruby perl bison flex gettext nasm pkg-config python3-venv libglib2.0-dev-bin libglib2.0-dev ccache zstd \
    libarchive-tools libxml2 patch autoconf automake libtool texinfo \
    build-essential cmake git curl ca-certificates xz-utils bzip2 unzip file python3
clang-$CLANG_VER --version | head -1
cmake --version | head -1
end

say "Meson"
mkdir -p "$PSB"/{src,build,logs,host-tools/bin}
[ -x "$PSB/mesa-venv/bin/meson" ] || python3 -m venv "$PSB/mesa-venv"
"$PSB/mesa-venv/bin/pip" install -q "meson==1.9.1" packaging setuptools
"$PSB/mesa-venv/bin/meson" --version
end

say "Sources"
clone() {  # clone <address> <commit> <folder>
    git init -q "$3"
    git -C "$3" fetch -q --depth 1 "$1" "$2"
    git -C "$3" checkout -q FETCH_HEAD
}
[ -d "$HOME/OrbisWeb" ] || {
    clone https://github.com/iHaiDeeZ/OrbisWeb "$(cat "$ENGINE/UPSTREAM")" "$HOME/OrbisWeb"
    git -C "$HOME/OrbisWeb" apply "$ENGINE"/patches/*.patch
}
ln -sfn "$HOME/OrbisWeb" "$HOME/wisp"
[ -d "$HOME/ps4-kit" ] || {
    clone https://github.com/iHaiDeeZ/ps4-kit \
        "$(sed -n 's/^ps4-kit commit the patch applies to: //p' "$HOME/wisp/patches/ps4-kit/BASE")" "$HOME/ps4-kit"
    git -C "$HOME/ps4-kit" apply "$HOME/wisp/patches/ps4-kit/ps4-kit-wisp.patch"
}
chmod +x "$HOME"/ps4-kit/{toolchain,toolchain/bin,scripts,gpu}/* "$HOME"/OrbisWeb/scripts/*.sh 2>/dev/null || true
end

say "OpenOrbis (PacBrew's packages)"
sudo install -d -o "$(id -un)" /opt/pacbrew
if [ ! -f "$OPENORBIS/lib/libkernel.so" ]; then
    base=https://pacman.mydedibox.fr/pacbrew/packages
    tmp="$(mktemp -d)"
    curl -fsSL --retry 5 --retry-all-errors -o "$tmp/pacbrew.db" "$base/pacbrew.db"
    mkdir "$tmp/db"; tar xf "$tmp/pacbrew.db" -C "$tmp/db"
    for p in clang-12.0.1-1 headers-0.5.2-4 musl-1.5-2 libcxx-12.0.1-1 create-fself-1.2-3 create-gp4-1.0-5 \
             readoelf-1.0-2 orbis-lib-gen-1.3-2 pkgtools-0.2.231-5 pkg-config-1.0.0-2 vars-1.1-3; do
        desc="$tmp/db/ps4-openorbis-$p/desc"
        file="$(sed -n '/%FILENAME%/{n;p}' "$desc")"; sum="$(sed -n '/%SHA256SUM%/{n;p}' "$desc")"
        curl -fsSL --retry 5 --retry-all-errors -o "$tmp/$file" "$base/$file"
        echo "$sum  $tmp/$file" | sha256sum -c --quiet -
        echo "$file $sum"
        bsdtar -xf "$tmp/$file" -C /opt/pacbrew --include 'opt/pacbrew/*' --strip-components 2 \
            --no-same-owner --no-same-permissions
    done
    rm -rf "$tmp"
fi
ls "$OPENORBIS" "$OPENORBIS/bin/linux" "$OPENORBIS/samples/piglet/sce_module"
ls "$OPENORBIS/lib" | grep -v '^libSce' | tr '\n' ' '
[ -f "$OPENORBIS/lib/libkernel.so" ]
end
