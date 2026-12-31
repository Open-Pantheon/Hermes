#!/usr/bin/env bash
# Build the static Hestia WebTransport adapter for the host's webtransport feature.
# With --fetch, only download the pinned sources and crates. A later build then
# needs no network.
set -euo pipefail
fetch_only=false
if [[ ${1:-} == --fetch ]]; then
    fetch_only=true
    shift
fi
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
sdk="$(realpath -m -- "${1:-${repo_root}/target/hestia-webtransport}")"
revision=da3f242151c05345be824a9d9c3777f6c2f768ea
features=hermes-abi,browser-websocket
src="$sdk/src"
manifest="$src/crates/hestia-webtransport/Cargo.toml"

[[ -d "$src/.git" ]] || git init -q "$src"
if [[ "$(git -C "$src" rev-parse HEAD 2>/dev/null || true)" != "$revision" ]]; then
    git -C "$src" fetch --depth 1 https://github.com/Open-Pantheon/hestia.git "$revision"
    git -C "$src" checkout --detach FETCH_HEAD
fi
if $fetch_only; then
    cargo fetch --locked --manifest-path "$manifest"
    exit
fi

# Offline when --fetch has run before.
cargo fetch --locked --offline --manifest-path "$manifest" 2>/dev/null ||
    cargo fetch --locked --manifest-path "$manifest"
# makepkg's LTO flags would leave ring's C code without machine code for the host's linker.
CFLAGS="${CFLAGS:-} -fno-lto" CARGO_TARGET_DIR="$sdk/target" \
    cargo rustc --locked --offline --release --manifest-path "$manifest" \
    --features "$features" --lib --crate-type staticlib

install="$sdk/install"
rm -rf -- "$install"
licenses="$install/share/licenses/hestia-webtransport"
install -Dm 644 "$sdk/target/release/libhestia_webtransport.a" "$install/lib/libhestia_webtransport.a"
install -Dm 644 "$src/crates/hestia-webtransport/include/hestia_webtransport.h" "$install/include/hestia_webtransport.h"
install -Dm 644 "$src/LICENSE" "$licenses/LICENSE"

# List every linked crate, then each license text once with the crates that carry it.
target="$(rustc -vV | sed -n 's/^host: //p')"
texts="$(mktemp -d)"
trap 'rm -rf -- "$texts"' EXIT
cargo metadata --locked --offline --format-version 1 --manifest-path "$manifest" --features "$features" > "$texts/metadata.json"
cargo tree --locked --offline --manifest-path "$manifest" --features "$features" --target "$target" \
    -e normal,no-proc-macro --prefix none --format '{p}' | awk '{ print $1, substr($2, 2) }' | sort -u > "$texts/crates"
{
    printf 'Rust crates linked into Hermes with the Hestia WebTransport adapter\n(https://github.com/Open-Pantheon/hestia, commit %s)\n\n' "$revision"
    while read -r name version; do
        crate="$(jq -er --arg name "$name" --arg version "$version" \
            '.packages[] | select(.name == $name and .version == $version) | [.license, .repository, .manifest_path] | join("|")' \
            "$texts/metadata.json")"
        IFS='|' read -r license repository path <<< "$crate"
        printf '%s %s: %s, %s\n' "$name" "$version" "$license" "$repository"
        while IFS= read -r file; do
            sum="$(sha256sum < "$file")"
            cp -- "$file" "$texts/${sum%% *}.text"
            printf '%s %s (%s)\n' "$name" "$version" "${file##*/}" >> "$texts/${sum%% *}.crates"
        done < <(find "$(dirname -- "$path")" -maxdepth 1 -type f -regextype posix-extended \
            -iregex '.*/(licen[cs]e|copying|copyright|notice|unlicense)[^/]*' | sort)
    done < "$texts/crates"
    for text in "$texts"/*.text; do
        printf '\n%s\n' '------------------------------------------------------------------------'
        cat "${text%.text}.crates"
        printf '\n'
        cat "$text"
    done
} > "$licenses/THIRD-PARTY-LICENSES"

# The Rust standard library is linked too. Arch keeps its notice elsewhere.
sysroot="$(rustc --print sysroot)"
for notice in "$sysroot/share/doc/rust/COPYRIGHT-library.html" "$sysroot/share/licenses/rust/COPYRIGHT-library.html"*; do
    if [[ -f $notice ]]; then
        install -m 644 "$notice" "$licenses/Rust-COPYRIGHT-library.html"
        break
    fi
done
test -f "$licenses/Rust-COPYRIGHT-library.html" || echo "No copyright notice for the Rust standard library in $sysroot" >&2

if [[ -n "${GITHUB_ENV:-}" ]]; then
    echo "HERMES_MCPP_WEBTRANSPORT_ARCHIVE=$install/lib/libhestia_webtransport.a" >> "$GITHUB_ENV"
    echo "HERMES_MCPP_WEBTRANSPORT_HEADERS=$install/include" >> "$GITHUB_ENV"
fi
echo "Hestia WebTransport adapter $revision installed in $install"
