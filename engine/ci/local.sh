#!/usr/bin/env bash
# The whole build on one's own machine: Ubuntu 24.04 (WSL 2 too), sudo without a password, about 60 GB free.
#   local.sh [folder]   the finished files are copied there as well (such as /mnt/g/Ps4-WebApp-build/out)
# A run after a failure goes on from there. The logs: ~/logs
source "$(dirname "$0")/common.sh"
# WSL adds Windows' PATH, whose programs and spaces a configure script trips over
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
mkdir -p "$HOME/logs"

part() {  # part <name> <command...>
    local name="$1" t=$SECONDS; shift
    echo "[$(date +%H:%M)] $name"
    if ! "$@" > "$HOME/logs/$name.log" 2>&1; then
        echo "!! $name failed; the end of ~/logs/$name.log:"
        tail -60 "$HOME/logs/$name.log" | cut -c1-300
        exit 1
    fi
    echo "[$(date +%H:%M)] $name: done in $(((SECONDS - t) / 60)) min"
}

part tools bash "$CI/tools.sh"
# (libraries.sh tidies the build folders when it ends, WebKit's too: never again once it is through)
[ -f "$PSB/build/.done/all" ] || part libraries bash "$CI/libraries.sh"
part webkit bash "$CI/webkit.sh" 0
part app bash "$CI/app.sh"
grep -h "^not pinned:" "$HOME"/logs/*.log | sort -u || true
if [ -n "${1:-}" ]; then mkdir -p "$1"; cp "$HOME"/out/* "$1/"; fi
ls -l "$HOME/out"
