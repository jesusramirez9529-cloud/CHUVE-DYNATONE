#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "Usage: $0 <cmake-build-directory> [output-directory]" >&2
    exit 2
fi

build_dir="$(cd "$1" && pwd)"
output_dir="${2:-$PWD/dist}"
mkdir -p "$output_dir"
output_dir="$(cd "$output_dir" && pwd)"

find_bundle() {
    local format="$1"
    find "$build_dir" -type d -path "*/CHUVE DYNATONE.${format}" -print -quit
}

vst3_bundle="$(find_bundle vst3)"
au_bundle="$(find_bundle component)"
if [[ -z "$vst3_bundle" || -z "$au_bundle" ]]; then
    echo "Could not find both CHUVE DYNATONE.vst3 and CHUVE DYNATONE.component in $build_dir." >&2
    echo "Build the CHUVE_DYNATONE_VST3 and CHUVE_DYNATONE_AU targets first." >&2
    exit 1
fi

stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/Library/Audio/Plug-Ins/VST3" "$stage/Library/Audio/Plug-Ins/Components"
ditto "$vst3_bundle" "$stage/Library/Audio/Plug-Ins/VST3/CHUVE DYNATONE.vst3"
ditto "$au_bundle" "$stage/Library/Audio/Plug-Ins/Components/CHUVE DYNATONE.component"

pkgbuild \
    --root "$stage" \
    --identifier "com.chuveplugins.dynatone" \
    --version "1.0.0" \
    --install-location "/" \
    "$output_dir/CHUVE-DYNATONE-macOS-unsigned.pkg"

echo "Created $output_dir/CHUVE-DYNATONE-macOS-unsigned.pkg"
echo "This package is unsigned. macOS may require approval in Privacy & Security."
