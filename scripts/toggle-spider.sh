#!/usr/bin/env bash
set -euo pipefail

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(cd "$(dirname "${SCRIPT_PATH}")" && pwd)"
REPO_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BIN="${DESKTOP_SPIDER_BIN:-${REPO_DIR}/build/desktop-spider}"
PROC_NAME="desktop-spider"
LOCK_FILE="${XDG_RUNTIME_DIR:-/tmp}/desktop-spider-toggle-${UID}.lock"

is_running() {
    pgrep -u "${UID}" -x "${PROC_NAME}" >/dev/null 2>&1
}

start_spider() {
    if [[ ! -x "${BIN}" ]]; then
        echo "desktop-spider binary not found at ${BIN}" >&2
        exit 1
    fi
    setsid -f "${BIN}" "$@" </dev/null >/dev/null 2>&1 9>&-
}

stop_spider() {
    pkill -TERM -u "${UID}" -x "${PROC_NAME}" >/dev/null 2>&1 || true
    # Wait briefly for clean exit
    for _ in 1 2 3 4 5 6 7 8 9 10; do
        if ! is_running; then
            return 0
        fi
        sleep 0.05
    done
}

cmd="${1:-toggle}"

exec 9>"${LOCK_FILE}"
flock -n 9 || exit 0

case "${cmd}" in
    status)
        if is_running; then
            echo "on"
        else
            echo "off"
        fi
        ;;
    on)
        if ! is_running; then
            start_spider
        fi
        echo "on"
        ;;
    off)
        if is_running; then
            stop_spider
        fi
        echo "off"
        ;;
    reset)
        stop_spider
        start_spider --reset
        echo "on"
        ;;
    toggle)
        if is_running; then
            stop_spider
            echo "off"
        else
            start_spider
            echo "on"
        fi
        ;;
    *)
        echo "Usage: $0 [toggle|on|off|status|reset]" >&2
        exit 2
        ;;
esac
