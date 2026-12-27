#!/usr/bin/env bash

set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: $0 /path/to/package-root" >&2
    exit 2
fi

PACKAGE_ROOT="$1"
INSTALLER="${PACKAGE_ROOT}/Install MU-12Z.command"

[[ -x "${INSTALLER}" ]] || { echo "Installer is missing or not executable" >&2; exit 1; }
[[ -f "${PACKAGE_ROOT}/README.txt" ]] || { echo "README.txt is missing" >&2; exit 1; }
[[ -d "${PACKAGE_ROOT}/AU/MU-12Z.component" ]] || { echo "AU payload is missing" >&2; exit 1; }
[[ -d "${PACKAGE_ROOT}/VST3/MU-12Z.vst3" ]] || { echo "VST3 payload is missing" >&2; exit 1; }

INSTALL_TEST_HOME="$(mktemp -d "${TMPDIR:-/tmp}/mu-12z-installer-test.XXXXXX")"
cleanup() { rm -rf "${INSTALL_TEST_HOME}"; }
trap cleanup EXIT

HOME="${INSTALL_TEST_HOME}" "${INSTALLER}"

[[ -d "${INSTALL_TEST_HOME}/Library/Audio/Plug-Ins/Components/MU-12Z.component" ]] || {
    echo "AU was not installed" >&2
    exit 1
}
[[ -d "${INSTALL_TEST_HOME}/Library/Audio/Plug-Ins/VST3/MU-12Z.vst3" ]] || {
    echo "VST3 was not installed" >&2
    exit 1
}

echo "PASS"
