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

vst3_bundle="$(find "$build_dir" -type d -name 'CHUVE DYNATONE.vst3' -print -quit)"
if [[ -z "$vst3_bundle" ]]; then
    echo "Could not find CHUVE DYNATONE.vst3 in $build_dir." >&2
    echo "Build the CHUVE_DYNATONE_VST3 target first." >&2
    exit 1
fi

stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
package_dir="$stage/CHUVE-DYNATONE-Linux-VST3"
mkdir -p "$package_dir"
cp -a "$vst3_bundle" "$package_dir/"

cat > "$package_dir/README.txt" <<'EOF'
CHUVE DYNATONE for Linux (VST3)

Install for the current user by running:
  ./install.sh

The script copies the plug-in to ~/.vst3. Restart or rescan plug-ins in your DAW.
EOF

cat > "$package_dir/install.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
script_dir="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/.vst3"
if [[ -e "$HOME/.vst3/CHUVE DYNATONE.vst3" ]]; then
    backup="$HOME/.vst3/CHUVE DYNATONE.vst3.backup.$(date +%Y%m%d-%H%M%S)"
    mv "$HOME/.vst3/CHUVE DYNATONE.vst3" "$backup"
    echo "Previous version saved as $backup"
fi
cp -a "$script_dir/CHUVE DYNATONE.vst3" "$HOME/.vst3/"
echo "Installed to $HOME/.vst3/CHUVE DYNATONE.vst3"
EOF
chmod +x "$package_dir/install.sh"

tar -C "$stage" -czf "$output_dir/CHUVE-DYNATONE-Linux-VST3.tar.gz" "CHUVE-DYNATONE-Linux-VST3"
echo "Created $output_dir/CHUVE-DYNATONE-Linux-VST3.tar.gz"
