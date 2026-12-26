#!/usr/bin/env bash
# Usage: scripts/wasm-check.sh
#
# Build verification for wasm32-unknown-unknown and test execution on
# wasm32-wasip1 (32-bit WASM linear memory) using the WASI SDK clang
# toolchain and Node's built-in node:wasi runtime. Downloads WASI SDK
# into .tmp/ on first run.

set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

WASI_SDK_VERSION="${WASI_SDK_VERSION:-24}"

case "$(uname -s)-$(uname -m)" in
  Linux-x86_64)   wasi_arch="x86_64-linux" ;;
  Linux-aarch64)  wasi_arch="arm64-linux" ;;
  Darwin-x86_64)  wasi_arch="x86_64-macos" ;;
  Darwin-arm64)   wasi_arch="arm64-macos" ;;
  *) echo "wasm-check.sh: unsupported host $(uname -s)-$(uname -m)" >&2; exit 1 ;;
esac

WASI_SDK_DIR=".tmp/wasi-sdk-${WASI_SDK_VERSION}.0-${wasi_arch}"

if [[ ! -d "$WASI_SDK_DIR" ]]; then
  mkdir -p .tmp
  curl -fsSL \
    "https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-${WASI_SDK_VERSION}/wasi-sdk-${WASI_SDK_VERSION}.0-${wasi_arch}.tar.gz" \
    | tar -xz -C .tmp
fi

rustup target add wasm32-unknown-unknown wasm32-wasip1 >/dev/null 2>&1 || true

export CC="$PWD/$WASI_SDK_DIR/bin/clang"
export CXX="$PWD/$WASI_SDK_DIR/bin/clang++"
export AR="$PWD/$WASI_SDK_DIR/bin/llvm-ar"

# WASI SDK ships libc++ only under wasm32-wasip1 sysroot paths. Override
# clang's target so it finds those headers; the generated .o files are
# still link-compatible with the wasm32-unknown-unknown rustc output.
export CFLAGS_wasm32_unknown_unknown="--target=wasm32-wasip1"
export CXXFLAGS_wasm32_unknown_unknown="--target=wasm32-wasip1"

cargo build --target wasm32-unknown-unknown

if command -v node >/dev/null 2>&1; then
  WASI_SYSROOT="$PWD/$WASI_SDK_DIR/share/wasi-sysroot"
  cat > .tmp/wasi-runner.mjs <<'EOF'
import { readFileSync } from "node:fs";
import { WASI } from "node:wasi";

const wasi = new WASI({
  version: "preview1",
  args: process.argv.slice(2),
  env: process.env,
  preopens: { ".": process.cwd() },
});
const wasm = await WebAssembly.compile(readFileSync(process.argv[2]));
const instance = await WebAssembly.instantiate(wasm, wasi.getImportObject());
wasi.start(instance);
EOF
  # Expose only libc++/libc++abi so rust-lld keeps Rust's self-contained
  # wasm32-wasip1 libc.a (which matches std's pthread stubs).
  WASI_CXX_DIR="$PWD/.tmp/wasi-cxx"
  mkdir -p "$WASI_CXX_DIR"
  ln -sf "$WASI_SYSROOT/lib/wasm32-wasip1/libc++.a" "$WASI_CXX_DIR/libc++.a"
  ln -sf "$WASI_SYSROOT/lib/wasm32-wasip1/libc++abi.a" "$WASI_CXX_DIR/libc++abi.a"
  CFLAGS_wasm32_wasip1="--sysroot=$WASI_SYSROOT" \
  CXXFLAGS_wasm32_wasip1="--sysroot=$WASI_SYSROOT" \
  CARGO_TARGET_WASM32_WASIP1_RUNNER="node --no-warnings $PWD/.tmp/wasi-runner.mjs" \
  RUSTFLAGS="${RUSTFLAGS:-} -L native=$WASI_CXX_DIR -l static=c++abi" \
    cargo test --lib --target wasm32-wasip1 --features serde
else
  echo "wasm-check.sh: node not found; skipping wasm32-wasip1 test execution" >&2
fi
