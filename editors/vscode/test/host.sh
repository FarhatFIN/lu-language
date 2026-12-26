#!/usr/bin/env bash
# Runs VS Code's own extension host under an isolated temporary profile.
# Optional argument: an extracted VSIX extension/ directory to test the package.
set -eu
ext=$(cd "$(dirname "$0")/.." && pwd)
repo=$(cd "$ext/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export LU_VSCODE_FIXTURE="$tmp/workspace"
mkdir -p "$LU_VSCODE_FIXTURE/.vscode" "$LU_VSCODE_FIXTURE/src" "$tmp/extensions"
ln -s "$repo/src/luc" "$LU_VSCODE_FIXTURE/src/luc"
printf '%s\n' '{"lu.diagnostics.enable": false}' > "$LU_VSCODE_FIXTURE/.vscode/settings.json"
test -x "$repo/src/luc"
"${LU_VSCODE_BIN:-code}" --wait --disable-gpu --disable-updates --disable-workspace-trust --skip-welcome \
  --user-data-dir="$tmp/profile" --extensions-dir="$tmp/extensions" \
  --extensionDevelopmentPath="${1:-$ext}" --extensionTestsPath="$ext/test/host.cjs" \
  "$LU_VSCODE_FIXTURE" "${@:2}"
test -f "$tmp/passed" || { echo "Extension Host did not confirm the test result" >&2; exit 1; }
echo LU_HOST_PASS
