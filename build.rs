use std::env;
use std::path::{Path, PathBuf};

fn emit_rerun_for_dir(dir: &Path) {
    let mut dirs = vec![dir.to_path_buf()];
    let mut paths: Vec<PathBuf> = Vec::new();
    while let Some(current) = dirs.pop() {
        paths.push(current.clone());
        let Ok(entries) = std::fs::read_dir(&current) else {
            continue;
        };
        for entry in entries.flatten() {
            let path = entry.path();
            if path.is_dir() {
                dirs.push(path);
            } else {
                paths.push(path);
            }
        }
    }
    paths.sort();
    for path in paths {
        println!("cargo:rerun-if-changed={}", path.display());
    }
}

fn find_wasi_sdk() -> Option<PathBuf> {
    let mut candidates: Vec<PathBuf> = Vec::new();
    if let Some(p) = env::var_os("WASI_SDK_PATH") {
        candidates.push(PathBuf::from(p));
    }
    for dir in [
        "/opt/wasi-sdk",
        "/opt/homebrew/opt/wasi-sdk",
        "/usr/local/opt/wasi-sdk",
    ] {
        candidates.push(PathBuf::from(dir));
    }
    for sdk in candidates {
        let has_cxx = sdk.join("bin/clang++").is_file() || sdk.join("bin/clang++.exe").is_file();
        let has_sysroot = sdk.join("share/wasi-sysroot").is_dir();
        if has_cxx && has_sysroot {
            return Some(sdk);
        }
    }
    None
}

fn sdk_root_from_compiler(compiler: &std::ffi::OsStr) -> Option<PathBuf> {
    let path = PathBuf::from(compiler);
    let bin_dir = path.parent()?;
    let sdk_root = bin_dir.parent()?;
    if sdk_root.join("share/wasi-sysroot").is_dir() {
        Some(sdk_root.to_path_buf())
    } else {
        None
    }
}

fn main() {
    emit_rerun_for_dir(Path::new("clipper2c"));
    println!("cargo:rerun-if-env-changed=WASI_SDK_PATH");
    if cfg!(feature = "update-bindings") {
        println!("cargo:rerun-if-changed=generated");
    }

    let target_env = env::var("CARGO_CFG_TARGET_ENV").unwrap();
    let target_arch = env::var("CARGO_CFG_TARGET_ARCH").unwrap_or_default();
    let target_os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    let is_msvc = target_env == "msvc";
    let is_wasm32_unknown = target_arch == "wasm32" && target_os == "unknown";

    let explicit_cxx = env::var_os("CXX_wasm32_unknown_unknown").or_else(|| env::var_os("CXX"));
    let has_explicit_cxxflags = env::var_os("CXXFLAGS_wasm32_unknown_unknown").is_some();
    let detected_wasi_sdk = if is_wasm32_unknown {
        if let Some(ref cxx) = explicit_cxx {
            sdk_root_from_compiler(cxx)
        } else {
            find_wasi_sdk()
        }
    } else {
        None
    };

    let configure_common = |build: &mut cc::Build| {
        build
            .cpp(true)
            .opt_level(3)
            .define("NDEBUG", None)
            .include("clipper2c/vendor/Clipper2/CPP/Clipper2Lib/include/")
            .include("clipper2c/vendor/Clipper2/CPP/Utils/")
            .include("clipper2c/include")
            .include("clipper2c/src");
        if is_wasm32_unknown {
            // Runtime symbols are supplied by `wasm_shims.cpp` + `src/wasm_shims.rs`.
            build.cpp_link_stdlib(None);
            if explicit_cxx.is_none() {
                if let Some(ref sdk) = detected_wasi_sdk {
                    let clangxx = if sdk.join("bin/clang++.exe").is_file() {
                        sdk.join("bin/clang++.exe")
                    } else {
                        sdk.join("bin/clang++")
                    };
                    let ar = if sdk.join("bin/llvm-ar.exe").is_file() {
                        sdk.join("bin/llvm-ar.exe")
                    } else {
                        sdk.join("bin/llvm-ar")
                    };
                    build.compiler(clangxx);
                    if env::var_os("AR_wasm32_unknown_unknown").is_none()
                        && env::var_os("AR").is_none()
                    {
                        build.archiver(ar);
                    }
                }
            }
            if !has_explicit_cxxflags {
                if let Some(ref sdk) = detected_wasi_sdk {
                    // WASI SDK ships libc++ under the wasm32-wasip1 sysroot path;
                    // the emitted objects link cleanly with wasm32-unknown-unknown.
                    let sysroot = sdk.join("share/wasi-sysroot");
                    build
                        .flag("--target=wasm32-wasip1")
                        .flag(format!("--sysroot={}", sysroot.display()));
                }
            }
        }
        // A C++ exception must not unwind into Rust through the C API.
        // Without exceptions Clipper2 reports its errors without throwing
        // (clipper.core.h, DoError). Disable RTTI as well for smaller/faster code.
        if is_msvc {
            build
                .flag("/std:c++17")
                .flag("/EHs-c-")
                .flag("/GR-")
                .define("_HAS_EXCEPTIONS", "0");
        } else {
            build
                .flag_if_supported("-std=c++17")
                .flag_if_supported("-fno-exceptions")
                .flag_if_supported("-fno-rtti")
                .flag_if_supported("-fno-math-errno")
                .flag_if_supported("-fno-trapping-math");
        }
    };

    let finish_compile = |build: &mut cc::Build, lib: &str| {
        if is_wasm32_unknown {
            if let Err(err) = build.try_compile(lib) {
                eprintln!(
                    "error: failed to compile {lib} for wasm32-unknown-unknown: {err}\n\
                     note: compiling Clipper2 C++ for wasm32-unknown-unknown requires WASI SDK.\n\
                     install WASI SDK and set WASI_SDK_PATH=/path/to/wasi-sdk (or place it in /opt/wasi-sdk)."
                );
                std::process::exit(1);
            }
        } else {
            build.compile(lib);
        }
    };

    let mut vendor_build = cc::Build::new();
    configure_common(&mut vendor_build);
    vendor_build
        .file("clipper2c/src/unity_vendor.cpp")
        // Compile clipper.svg.cpp separately so clipper.engine.cpp's MSVC x64
        // math macros (fmin/fmax/nearbyint) cannot leak into it or its headers.
        .file("clipper2c/vendor/Clipper2/CPP/Utils/clipper.svg.cpp");
    finish_compile(&mut vendor_build, "clipper2c_vendor");

    let mut glue_build = cc::Build::new();
    configure_common(&mut glue_build);
    if is_msvc {
        glue_build.flag("/W4");
    } else {
        glue_build.flag("-Wall").flag("-Wextra").flag("-Werror");
    }
    glue_build.files([
        "clipper2c/src/bulk.cpp",
        "clipper2c/src/clipper2c.cpp",
        "clipper2c/src/clipper64.cpp",
        "clipper2c/src/clipperd.cpp",
        "clipper2c/src/clipperoffset.cpp",
        "clipper2c/src/polytree.cpp",
        "clipper2c/src/rect.cpp",
        "clipper2c/src/svg.cpp",
    ]);
    if is_wasm32_unknown {
        glue_build.file("clipper2c/src/wasm_shims.cpp");
    }
    finish_compile(&mut glue_build, "clipper2c");

    #[cfg(feature = "generate-bindings")]
    {
        let builder = bindgen::Builder::default()
            .header("clipper2c/include/clipper2c.h")
            .header("clipper2c/include/types.h")
            .clang_arg("-fparse-all-comments")
            .derive_default(true)
            .derive_partialeq(true)
            .derive_eq(true)
            .derive_hash(true)
            .layout_tests(false)
            .parse_callbacks(Box::new(bindgen::CargoCallbacks::new()))
            .parse_callbacks(Box::new(OpaqueHandlesStayCopy))
            .allowlist_type("ClipperClipperD")
            .allowlist_type("ClipperPathD")
            .allowlist_type("ClipperPathsD")
            .allowlist_type("ClipperPolyTreeD")
            .allowlist_type("ClipperPointD")
            .allowlist_type("ClipperClipper64")
            .allowlist_type("ClipperPath64")
            .allowlist_type("ClipperPaths64")
            .allowlist_type("ClipperPolyTree64")
            .allowlist_type("ClipperPoint64")
            .allowlist_type("ClipperPath64Slice")
            .allowlist_type("ClipperReserveCallback")
            .allowlist_type("ClipperPath64Callback")
            .allowlist_type("ClipperFillRule")
            .allowlist_type("ClipperClipType")
            .allowlist_type("ClipperPathType")
            .allowlist_type("ClipperPointInPolygonResult")
            // PathD Methods
            .allowlist_function("clipper_pathd_size")
            .allowlist_function("clipper_pathd")
            .allowlist_function("clipper_pathd_of_points")
            .allowlist_function("clipper_pathd_add_point")
            .allowlist_function("clipper_pathd_length")
            .allowlist_function("clipper_pathd_get_point")
            .allowlist_function("clipper_delete_pathd")
            .allowlist_function("clipper_pathd_simplify")
            .allowlist_function("clipper_pathd_to_path64")
            .allowlist_function("clipper_point_in_pathd")
            .allowlist_function("clipper_pathd_area")
            // PathsD Methods
            .allowlist_function("clipper_pathsd_size")
            .allowlist_function("clipper_pathsd")
            .allowlist_function("clipper_pathsd_of_paths")
            .allowlist_function("clipper_pathsd_add_path")
            .allowlist_function("clipper_pathsd_add_paths")
            .allowlist_function("clipper_pathsd_get_path")
            .allowlist_function("clipper_pathsd_get_point")
            .allowlist_function("clipper_pathsd_length")
            .allowlist_function("clipper_pathsd_path_length")
            .allowlist_function("clipper_delete_pathsd")
            .allowlist_function("clipper_pathsd_simplify")
            .allowlist_function("clipper_pathsd_inflate")
            .allowlist_function("clipper_pathsd_to_paths64")
            .allowlist_function("clipper_pathsd_area")
            // ClipperD Methods
            .allowlist_function("clipper_clipperd_size")
            .allowlist_function("clipper_clipperd")
            .allowlist_function("clipper_clipperd_add_subject")
            .allowlist_function("clipper_clipperd_add_open_subject")
            .allowlist_function("clipper_clipperd_add_clip")
            .allowlist_function("clipper_clipperd_execute")
            .allowlist_function("clipper_clipperd_execute_tree_with_open")
            .allowlist_function("clipper_clipperd_set_preserve_collinear")
            .allowlist_function("clipper_clipperd_get_preserve_collinear")
            .allowlist_function("clipper_clipperd_set_reverse_solution")
            .allowlist_function("clipper_clipperd_get_reverse_solution")
            .allowlist_function("clipper_clipperd_clear")
            .allowlist_function("clipper_delete_clipperd")
            // PolyTreeD Methods
            .allowlist_function("clipper_polytreed_size")
            .allowlist_function("clipper_polytreed")
            .allowlist_function("clipper_polytreed_parent")
            .allowlist_function("clipper_polytreed_count")
            .allowlist_function("clipper_polytreed_get_child")
            .allowlist_function("clipper_polytreed_set_inv_scale")
            .allowlist_function("clipper_polytreed_inv_scale")
            .allowlist_function("clipper_polytreed_add_child")
            .allowlist_function("clipper_polytreed_is_hole")
            .allowlist_function("clipper_polytreed_polygon")
            .allowlist_function("clipper_polytreed_area")
            .allowlist_function("clipper_polytreed_to_paths")
            .allowlist_function("clipper_delete_polytreed")
            // Path64 Methods
            .allowlist_function("clipper_path64_size")
            .allowlist_function("clipper_path64")
            .allowlist_function("clipper_path64_of_points")
            .allowlist_function("clipper_path64_add_point")
            .allowlist_function("clipper_path64_length")
            .allowlist_function("clipper_path64_get_point")
            .allowlist_function("clipper_delete_path64")
            .allowlist_function("clipper_path64_simplify")
            .allowlist_function("clipper_path64_to_pathd")
            .allowlist_function("clipper_point_in_path64")
            .allowlist_function("clipper_path64_area")
            // Paths64 Methods
            .allowlist_function("clipper_paths64_size")
            .allowlist_function("clipper_paths64")
            .allowlist_function("clipper_paths64_of_paths")
            .allowlist_function("clipper_paths64_add_path")
            .allowlist_function("clipper_paths64_add_paths")
            .allowlist_function("clipper_paths64_get_path")
            .allowlist_function("clipper_paths64_get_point")
            .allowlist_function("clipper_paths64_length")
            .allowlist_function("clipper_paths64_path_length")
            .allowlist_function("clipper_delete_paths64")
            .allowlist_function("clipper_paths64_simplify")
            .allowlist_function("clipper_paths64_inflate")
            .allowlist_function("clipper_paths64_to_pathsd")
            .allowlist_function("clipper_paths64_area")
            // Clipper64 Methods
            .allowlist_function("clipper_clipper64_size")
            .allowlist_function("clipper_clipper64")
            .allowlist_function("clipper_clipper64_add_subject")
            .allowlist_function("clipper_clipper64_add_open_subject")
            .allowlist_function("clipper_clipper64_add_clip")
            .allowlist_function("clipper_clipper64_execute")
            .allowlist_function("clipper_clipper64_execute_tree_with_open")
            .allowlist_function("clipper_clipper64_set_preserve_collinear")
            .allowlist_function("clipper_clipper64_get_preserve_collinear")
            .allowlist_function("clipper_clipper64_set_reverse_solution")
            .allowlist_function("clipper_clipper64_get_reverse_solution")
            .allowlist_function("clipper_clipper64_clear")
            .allowlist_function("clipper_delete_clipper64")
            // PolyTree64 Methods
            .allowlist_function("clipper_polytree64_size")
            .allowlist_function("clipper_polytree64")
            .allowlist_function("clipper_polytree64_parent")
            .allowlist_function("clipper_polytree64_count")
            .allowlist_function("clipper_polytree64_get_child")
            .allowlist_function("clipper_polytree64_add_child")
            .allowlist_function("clipper_polytree64_is_hole")
            .allowlist_function("clipper_polytree64_polygon")
            .allowlist_function("clipper_polytree64_area")
            .allowlist_function("clipper_polytree64_to_paths")
            .allowlist_function("clipper_delete_polytree64")
            // ClipperOffset Methods
            .allowlist_function("clipper_clipperoffset_size")
            .allowlist_function("clipper_clipperoffset")
            .allowlist_function("clipper_clipperoffset_set_miter_limit")
            .allowlist_function("clipper_clipperoffset_set_arc_tolerance")
            .allowlist_function("clipper_clipperoffset_set_preserve_collinear")
            .allowlist_function("clipper_clipperoffset_set_reverse_solution")
            .allowlist_function("clipper_clipperoffset_get_miter_limit")
            .allowlist_function("clipper_clipperoffset_get_arc_tolerance")
            .allowlist_function("clipper_clipperoffset_get_preserve_collinear")
            .allowlist_function("clipper_clipperoffset_get_reverse_solution")
            .allowlist_function("clipper_clipperoffset_error_code")
            .allowlist_function("clipper_clipperoffset_clear")
            .allowlist_function("clipper_clipperoffset_add_path64")
            .allowlist_function("clipper_clipperoffset_add_paths64")
            .allowlist_function("clipper_clipperoffset_execute")
            .allowlist_function("clipper_delete_clipperoffset")
            // Minkowski Methods
            .allowlist_function("clipper_path64_minkowski_sum")
            .allowlist_function("clipper_path64_minkowski_diff")
            .allowlist_function("clipper_pathd_minkowski_sum")
            .allowlist_function("clipper_pathd_minkowski_diff")
            .allowlist_function("clipper_paths64_minkowski_sum")
            .allowlist_function("clipper_paths64_minkowski_diff")
            .allowlist_function("clipper_pathsd_minkowski_sum")
            .allowlist_function("clipper_pathsd_minkowski_diff")
            // Bulk slice and one-shot 64-bit operations
            .allowlist_function("clipper_boolean_op_64_slices")
            .allowlist_function("clipper_inflate_64_slices")
            .allowlist_function("clipper_path64_minkowski_slice")
            .allowlist_function("clipper_paths64_area_slices")
            .allowlist_function("clipper_point_in_path64_slice")
            .allowlist_function("clipper_simplify_paths64_slices")
            // Memory allocation
            .allowlist_function("clipper_allocate")
            .size_t_is_usize(true);

        let bindings = builder.generate().expect("unable to generate bindings");

        let out_path = if cfg!(feature = "update-bindings") {
            std::path::PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap()).join("generated")
        } else {
            std::path::PathBuf::from(env::var("OUT_DIR").unwrap())
        };
        let out_bindings = out_path.join("bindings.rs");

        bindings
            .write_to_file(&out_bindings)
            .expect("couldn't write bindings!");

        let content = std::fs::read_to_string(&out_bindings).expect("couldn't read bindings file");
        let processed_content = content.replace(
            "pub struct ClipperPoint64 {",
            "#[cfg_attr(\n\tfeature = \"serde\",\n\tderive(serde::Serialize, serde::Deserialize)\n)]\npub struct ClipperPoint64 {",
        );

        std::fs::write(&out_bindings, processed_content)
            .expect("couldn't write processed bindings file");
    }
}

/// Keeps `Copy` and `Clone` on the opaque handle types, which bindgen
/// derived for them before 0.73, so the generated API does not change.
#[cfg(feature = "generate-bindings")]
#[derive(Debug)]
struct OpaqueHandlesStayCopy;

#[cfg(feature = "generate-bindings")]
impl bindgen::callbacks::ParseCallbacks for OpaqueHandlesStayCopy {
    fn add_derives(&self, info: &bindgen::callbacks::DeriveInfo<'_>) -> Vec<String> {
        const HANDLES: [&str; 9] = [
            "ClipperClipper64",
            "ClipperClipperD",
            "ClipperClipperOffset",
            "ClipperPath64",
            "ClipperPathD",
            "ClipperPaths64",
            "ClipperPathsD",
            "ClipperPolyTree64",
            "ClipperPolyTreeD",
        ];
        if HANDLES.contains(&info.name) {
            vec!["Copy".into(), "Clone".into()]
        } else {
            Vec::new()
        }
    }
}
