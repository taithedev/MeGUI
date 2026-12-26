//! Builds the native core with CMake, then links it. No build dependencies.
use std::{env, path::Path, process::Command};

fn run(command: &mut Command) {
    match command.status() {
        Ok(status) if status.success() => {}
        Ok(status) => panic!("{command:?} failed with {status}"),
        Err(e) => panic!("Could not start CMake ({e}). Install CMake 3.16 or newer, or set CMAKE to its path."),
    }
}

fn main() {
    println!("cargo:rerun-if-changed=native");
    for var in ["CMAKE", "MEGUI_GLFW_DIR"] {
        println!("cargo:rerun-if-env-changed={var}");
    }
    if env::var_os("DOCS_RS").is_some() {
        return;
    }
    let build = Path::new(&env::var("OUT_DIR").unwrap()).join("b");
    let lib = build.join("lib");
    let cmake = env::var_os("CMAKE").unwrap_or_else(|| "cmake".into());
    let app = env::var_os("CARGO_FEATURE_APP").is_some();
    let os = env::var("CARGO_CFG_TARGET_OS").unwrap();
    let msvc = env::var("CARGO_CFG_TARGET_ENV").unwrap() == "msvc";
    let on = |b: bool| if b { "ON" } else { "OFF" };

    // The core is always optimized. It also has to use the release C runtime, as Rust does.
    let mut configure = Command::new(&cmake);
    configure.args(["-S", "native", "-B"]).arg(&build).args([
        "-DCMAKE_BUILD_TYPE=Release",
        "-DMEGUI_EXAMPLES=OFF",
        "-DMEGUI_TESTS=OFF",
        "-DCMAKE_DISABLE_FIND_PACKAGE_glfw3=ON",
    ]);
    configure.arg(format!("-DMEGUI_APP={}", on(app)));
    for suffix in ["", "_RELEASE"] {
        configure.arg(format!("-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY{suffix}={}", lib.display()));
    }
    if msvc {
        let fixed = env::var("CARGO_CFG_TARGET_FEATURE").unwrap_or_default().split(',').any(|f| f == "crt-static");
        configure.arg("-DCMAKE_POLICY_DEFAULT_CMP0091=NEW");
        configure.arg(format!("-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded{}", if fixed { "" } else { "DLL" }));
    }
    // For offline builds: a folder with the GLFW 3.4 sources.
    if let Ok(dir) = env::var("MEGUI_GLFW_DIR") {
        configure.arg(format!("-DFETCHCONTENT_SOURCE_DIR_GLFW={dir}"));
    }
    run(&mut configure);
    run(Command::new(&cmake).arg("--build").arg(&build).args(["--config", "Release", "--target", "megui", "--parallel"]));

    println!("cargo:rustc-link-search=native={}", lib.display());
    println!("cargo:rustc-link-lib=static=megui");
    if app {
        println!("cargo:rustc-link-lib=static=glfw3");
    }
    let (system, frameworks): (&[&str], &[&str]) = match os.as_str() {
        "windows" if msvc => (&["user32", "gdi32", "shell32"], &[]),
        "windows" => (&["user32", "gdi32", "shell32", "stdc++"], &[]),
        "macos" => (&["c++"], &["Cocoa", "IOKit", "CoreFoundation", "QuartzCore"]),
        _ => (&["stdc++", "dl", "m", "pthread"], &[]),
    };
    for name in system {
        println!("cargo:rustc-link-lib=dylib={name}");
    }
    for name in frameworks {
        println!("cargo:rustc-link-lib=framework={name}");
    }
}
