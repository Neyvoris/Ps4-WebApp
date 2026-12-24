# Shared by the build steps (source it). Where things are on the build machine:
#   ~/OrbisWeb      OrbisWeb's sources at engine/UPSTREAM with engine/patches (~/wisp links to it)
#   ~/ps4-kit       ps4-kit at the commit OrbisWeb names, with OrbisWeb's patch
#   ~/ps4kit-build  the kit's sysroot; ~/wisp-build: the libraries', WebKit's and the app's builds
set -euo pipefail
CI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENGINE="$(cd "$CI/.." && pwd)"
export CLANG_VER=21 DEBIAN_FRONTEND=noninteractive
export WISP_JOBS="${WISP_JOBS:-$(nproc)}" WISP_MEDIA_JOBS="${WISP_MEDIA_JOBS:-$(nproc)}" JOBS="${JOBS:-$(nproc)}"
export OPENORBIS=/opt/pacbrew/ps4/openorbis
export WB="$HOME/wisp-build" PSB="$HOME/ps4kit-build"

say() { echo "::group::$*"; }
end() { echo "::endgroup::"; }

fetch() {  # fetch <file> <folder>: a source of sources.txt, checked against its sum
    local line url sum
    line="$(grep -F "$1|" "$CI/sources.txt")"
    IFS='|' read -r _ url sum <<<"$line"
    mkdir -p "$2"
    if [ ! -f "$2/$1" ]; then
        curl -fL --retry 5 --retry-all-errors -sS -o "$2/.$1.part" "$url"
        mv "$2/.$1.part" "$2/$1"
    fi
    if [ "$sum" = - ]; then
        echo "not pinned: $1|$url|$(sha256sum "$2/$1" | cut -d' ' -f1)"
    else
        echo "$sum  $2/$1" | sha256sum -c --quiet -
    fi
}
