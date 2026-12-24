#!/usr/bin/env bash
# WPE WebKit for the UI process, as OrbisWeb builds it for its UI and network processes: the messages between
# the processes must match those of the release's web process. Then what the app's link takes from it, in
# one file (~/webkit-ui/webkit-ui.tar.zst).
#   webkit.sh <minutes>   stops the compiler after that long (ccache keeps what is done; the next run goes on)
source "$(dirname "$0")/common.sh"
MINUTES="${1:-300}"
source "$HOME/wisp/scripts/env.sh"
export WISP_WEBKIT_FLAGS=-g0
export CCACHE_DIR="$HOME/ccache" CCACHE_MAXSIZE=5G CCACHE_COMPRESSLEVEL=3 CCACHE_COMPILERCHECK=content \
    CCACHE_SLOPPINESS=pch_defines,time_macros,include_file_mtime,include_file_ctime
S="$WISP_SRC/WebKit"
B="$WB/build/webkit-wasm"

if [ ! -f "$S/.ps4" ]; then
    say "WebKit's source"
    fetch wpewebkit-2.54.2.tar.xz "$WB/src"
    rm -rf "$S"; mkdir -p "$S"
    tar xf "$WB/src/wpewebkit-2.54.2.tar.xz" -C "$S" --strip-components=1
    rm "$WB/src/wpewebkit-2.54.2.tar.xz"
    cd "$S"
    for p in "$HOME"/wisp/patches/webkit/*.patch; do
        git apply --whitespace=nowarn "$p" || { echo "!! $(basename "$p")"; exit 1; }
    done
    touch .ps4
    end
fi

cd "$HOME"
ccache -z > /dev/null
say "Build"
rc=0
timeout --signal=INT --kill-after=120 "${MINUTES}m" bash "$HOME/wisp/scripts/build-webkit.sh" || rc=$?
end
ccache -s
tail -3 "$WISP_LOGS/webkit-wasm-build.log" 2>/dev/null || true
df -h / | tail -1
if [ $rc -ne 0 ]; then
    if [ $rc -eq 124 ] || [ $rc -eq 137 ]; then
        echo "out of time: the next run goes on"
        [ -z "${GITHUB_OUTPUT:-}" ] || echo "more=true" >> "$GITHUB_OUTPUT"
        exit 0
    fi
    grep -E -A25 "^FAILED|CMake Error" "$WISP_LOGS/webkit-wasm-build.log" "$WISP_LOGS/webkit-wasm-configure.log" | head -150 || true
    tail -40 "$WISP_LOGS/webkit-wasm-configure.log"
    exit 1
fi

say "Pack"
bash "$HOME/wisp/scripts/pack-webkit.sh"
cd "$B"
# the thin archive names the build folder's objects: a whole one instead, which can leave this machine
printf 'create libwisp-webkit-full.a\naddlib libwisp-webkit.a\nsave\nend\n' | llvm-ar-$CLANG_VER -M
mv libwisp-webkit-full.a libwisp-webkit.a
mkdir -p "$HOME/webkit-ui"
tar -C "$WB" -c --use-compress-program="zstd -T0 -10" -f "$HOME/webkit-ui/webkit-ui.tar.zst" \
    build/webkit-wasm/{CMakeCache.txt,libwisp-webkit.a,lib/libPAL.a,lib/libSkia.a,lib/libxdgmime-wisp.a} \
    build/webkit-wasm/DerivedSources/{WebKit,WPEPlatform} build/webkit-wasm/JavaScriptCoreGLib \
    src/WebKit/Source/WebKit/{WPEPlatform,UIProcess/API} \
    src/WebKit/Source/JavaScriptCore/API/glib   # (JavaScriptCoreGLib/Headers/jsc is a link to it)
ls -l libwisp-webkit.a "$HOME/webkit-ui"
end
[ -z "${GITHUB_OUTPUT:-}" ] || echo "more=false" >> "$GITHUB_OUTPUT"
