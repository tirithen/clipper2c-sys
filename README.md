# clipper2c-sys

[![crates.io](https://img.shields.io/crates/v/clipper2c-sys.svg)](https://crates.io/crates/clipper2c-sys)
[![docs.rs](https://docs.rs/clipper2c-sys/badge.svg)](https://docs.rs/clipper2c-sys)
[![CI](https://img.shields.io/github/actions/workflow/status/tirithen/clipper2c-sys/test.yml?branch=main&label=CI)](https://github.com/tirithen/clipper2c-sys/actions/workflows/test.yml)

Raw Rust FFI bindings to [Clipper2](https://github.com/AngusJohnson/Clipper2),
Angus Johnson's C++ library for 2D polygon clipping and offsetting.

> **Looking for a safe, idiomatic API?** Use the higher-level
> [`clipper2`](https://crates.io/crates/clipper2) crate.

The canonical Clipper2 C++ source is vendored into this repository for
reproducible offline builds. The C ABI bridge started as a fork of
[songhuaixu/clipper2c](https://github.com/songhuaixu/clipper2c) (Boost
Software License 1.0, preserved in `clipper2c/LICENSE`) and has since
been substantially rewritten — most notably for zero-copy. See
[docs.rs/clipper2c-sys](https://docs.rs/clipper2c-sys) for the
stateless slice API, opaque-handle memory model, `_64` vs `_D`
tradeoffs, and Cargo features (`serde`, `generate-bindings`).

Requires a C++17 compiler and Rust 1.85+. For browser WebAssembly
(`wasm32-unknown-unknown`), install [WASI SDK](https://github.com/WebAssembly/wasi-sdk)
and run `WASI_SDK_PATH=/path/to/wasi-sdk cargo build --target wasm32-unknown-unknown --release`
— the crate supplies weak C++/math shims so the output `.wasm` is
self-contained with no `wasi_snapshot_preview1` imports.

Upstream Clipper2 version is
recorded in
[`clipper.version.h`](https://github.com/tirithen/clipper2c-sys/blob/main/clipper2c/vendor/Clipper2/CPP/Clipper2Lib/include/clipper2/clipper.version.h).
See
[CHANGELOG.md](https://github.com/tirithen/clipper2c-sys/blob/main/CHANGELOG.md)
for release notes and
[CONTRIBUTING.md](https://github.com/tirithen/clipper2c-sys/blob/main/CONTRIBUTING.md)
for development, toolchains, and versioning.

## License

Licensed under either of
[Apache License, Version 2.0](https://github.com/tirithen/clipper2c-sys/blob/main/LICENSE-APACHE.md)
or
[MIT license](https://github.com/tirithen/clipper2c-sys/blob/main/LICENSE-MIT.md)
at your option.

Unless you explicitly state otherwise, any contribution intentionally
submitted for inclusion in clipper2c-sys by you, as defined in the
Apache-2.0 license, shall be dual licensed as above, without any
additional terms or conditions.
