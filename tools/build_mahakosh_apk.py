#!/usr/bin/env python3
"""Build, Test (C++20), Compile (.so + Kotlin/Compose), Package, Align & Sign Surya-Chandra Mahakosh APK."""

from __future__ import annotations

import shutil
import struct
import subprocess
import zipfile
import zlib
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parent.parent
WORKSPACE = ROOT.parent
TOOLCHAIN = WORKSPACE / ".android_toolchain"
TC_KOTLIN = TOOLCHAIN / "kotlin"
TC_DEPS = TOOLCHAIN / "omni_deps"
EXTRA_DEPS = WORKSPACE / "chyau-rakshak-nepal/.extra_deps"
AAPT2_BIN = "/data/data/com.vscodroid/pc/usr/bin/aapt2"
PC_LIB = Path("/data/data/com.vscodroid/pc/usr/lib")
BUILD_DIR = ROOT / ".local_build"
DIST_DIR = ROOT / "dist"
VERSION_CODE = "1"
VERSION_NAME = "1.0.0"


def run_aapt2(args: list[str]) -> None:
    res = subprocess.run(["pc-run", AAPT2_BIN, "--", *args], capture_output=True, text=True)
    if res.returncode != 0 or ('"exitCode": 0' not in res.stdout and '"exitCode":0' not in res.stdout):
        raise RuntimeError(f"aapt2 failed:\n{res.stdout}\n{res.stderr}")


def _parse_cp_r_fields(data: bytes) -> list[tuple[str, str]]:
    if len(data) < 10 or data[:4] != b"\xca\xfe\xba\xbe":
        return []
    cp_count = struct.unpack(">H", data[8:10])[0]
    pos = 10
    cp: list[tuple | None] = [None] * cp_count
    i = 1
    while i < cp_count:
        tag = data[pos]
        pos += 1
        if tag == 1:
            ln = struct.unpack(">H", data[pos:pos + 2])[0]
            pos += 2
            cp[i] = ("Utf8", data[pos:pos + ln].decode("utf-8", "replace"))
            pos += ln
        elif tag in (3, 4):
            pos += 4
        elif tag in (5, 6):
            pos += 8
            i += 1
        elif tag in (7, 8, 16, 19, 20):
            idx = struct.unpack(">H", data[pos:pos + 2])[0]
            pos += 2
            cp[i] = (tag, idx)
        elif tag in (9, 10, 11, 12, 17, 18):
            a, b = struct.unpack(">HH", data[pos:pos + 4])
            pos += 4
            cp[i] = (tag, a, b)
        elif tag == 15:
            pos += 3
        else:
            break
        i += 1
    out: list[tuple[str, str]] = []
    for item in cp:
        if item and item[0] == 9:
            cls_e = cp[item[1]]
            nat_e = cp[item[2]]
            if cls_e and nat_e and cls_e[0] == 7 and nat_e[0] == 12:
                cls_utf = cp[cls_e[1]]
                fld_utf = cp[nat_e[1]]
                if cls_utf and fld_utf and "/R$" in cls_utf[1]:
                    out.append((cls_utf[1], fld_utf[1]))
    return out


def collect_androidx_r_refs(jars: list[Path]) -> dict[str, dict[str, set[str]]]:
    by_pkg: dict[str, dict[str, set[str]]] = {}
    for jp in jars:
        if not jp.exists():
            continue
        with zipfile.ZipFile(jp, "r") as zf:
            for name in zf.namelist():
                if not name.endswith(".class"):
                    continue
                for cls_name, fld in _parse_cp_r_fields(zf.read(name)):
                    pkg_path, kind = cls_name.split("/R$", 1)
                    pkg = pkg_path.replace("/", ".")
                    if pkg == "np.jyotisha.mahakosh":
                        continue
                    by_pkg.setdefault(pkg, {}).setdefault(kind, set()).add(fld)
    return by_pkg


def emit_androidx_xml_resources(by_pkg: dict[str, dict[str, set[str]]], values_dir: Path) -> None:
    values_dir.mkdir(parents=True, exist_ok=True)
    all_fields: dict[str, set[str]] = {}
    for kinds in by_pkg.values():
        for kind, names in kinds.items():
            all_fields.setdefault(kind, set()).update(names)

    lines = ['<?xml version="1.0" encoding="utf-8"?>', "<resources>"]
    for kind in ("id", "string", "bool", "integer", "color", "dimen"):
        for name in sorted(all_fields.get(kind, set())):
            if kind == "id":
                lines.append(f'    <item type="id" name="{escape(name)}"/>')
            elif kind == "string":
                lines.append(f'    <string name="{escape(name)}">{escape(name)}</string>')
            elif kind == "bool":
                lines.append(f'    <bool name="{escape(name)}">false</bool>')
            elif kind == "integer":
                lines.append(f'    <integer name="{escape(name)}">0</integer>')
            elif kind == "color":
                lines.append(f'    <color name="{escape(name)}">#FF000000</color>')
            elif kind == "dimen":
                lines.append(f'    <dimen name="{escape(name)}">0dp</dimen>')
    for name in sorted(all_fields.get("attr", set())):
        lines.append(f'    <attr name="{escape(name)}" format="string|reference|color|dimension|boolean|integer|float"/>')
    for name in sorted(all_fields.get("style", set())):
        lines.append(f'    <style name="{escape(name)}"/>')
    lines.append("</resources>")
    (values_dir / "androidx_generated.xml").write_text("\n".join(lines), encoding="utf-8")


def fill_missing_r_java_stubs(by_pkg: dict[str, dict[str, set[str]]], gen_dir: Path) -> None:
    for pkg, kinds in by_pkg.items():
        r_java = gen_dir / Path(pkg.replace(".", "/")) / "R.java"
        if not r_java.exists():
            continue
        text = r_java.read_text(encoding="utf-8")
        missing_blocks: list[str] = []
        for kind, fields in kinds.items():
            if f"class {kind}" in text:
                continue
            body = "\n".join(
                f"        public static final int[] {f} = new int[0];" if kind == "styleable"
                else f"        public static final int {f} = 0;"
                for f in sorted(fields)
            )
            missing_blocks.append(f"    public static final class {kind} {{\n{body}\n    }}")
        if missing_blocks:
            idx = text.rfind("}")
            if idx != -1:
                r_java.write_text(text[:idx] + "\n" + "\n".join(missing_blocks) + "\n}\n", encoding="utf-8")


def compile_native_core() -> Path:
    print("[1/6] Compiling Swiss Ephemeris + Argon2id + C++20 core & running unit tests...", flush=True)
    cpp_dir = ROOT / "app/src/main/cpp"
    inc_dir = cpp_dir / "include"
    swe_dir = cpp_dir / "third_party/swisseph"
    arg_dir = cpp_dir / "third_party/argon2"
    obj_dir = BUILD_DIR / "obj"
    obj_dir.mkdir(parents=True, exist_ok=True)

    c_objs: list[str] = []
    for f in ("swecl", "swedate", "swehel", "swehouse", "swejpl", "swemmoon", "swemplan", "sweph", "swephlib"):
        obj = obj_dir / f"{f}.o"
        subprocess.run([
            "clang", "-O2", "-fPIC", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2",
            f"-I{swe_dir}", "-c", str(swe_dir / f"{f}.c"), "-o", str(obj),
        ], check=True)
        c_objs.append(str(obj))

    for f in ("argon2", "core", "thread", "encoding", "ref"):
        obj = obj_dir / f"arg_{f}.o"
        subprocess.run([
            "clang", "-O2", "-fPIC", "-DARGON2_NO_THREADS=0",
            f"-I{arg_dir / 'include'}", f"-I{arg_dir / 'src'}",
            "-c", str(arg_dir / "src" / f"{f}.c"), "-o", str(obj),
        ], check=True)
        c_objs.append(str(obj))

    blake_obj = obj_dir / "arg_blake2b.o"
    subprocess.run([
        "clang", "-O2", "-fPIC",
        f"-I{arg_dir / 'include'}", f"-I{arg_dir / 'src'}",
        "-c", str(arg_dir / "src/blake2/blake2b.c"), "-o", str(blake_obj),
    ], check=True)
    c_objs.append(str(blake_obj))

    core_srcs = [
        str(cpp_dir / "src" / f)
        for f in ("astro.cpp", "calendar.cpp", "jyotish.cpp", "imageproc.cpp", "kdf.cpp")
    ]
    inc_flags = [f"-I{inc_dir}", f"-I{swe_dir}", f"-I{arg_dir / 'include'}"]

    # Run native C++20 unit tests
    test_bin = BUILD_DIR / "test_mk_core"
    subprocess.run([
        "clang++", "-std=c++20", "-O2", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2",
        "-Wformat", "-Wformat-security", "-Wall", "-Wextra",
        *inc_flags, *core_srcs, str(cpp_dir / "tests/test_mk_core.cpp"), *c_objs,
        "-o", str(test_bin), f"-L{PC_LIB}", "-lc++_shared", "-lm",
    ], check=True)
    t_res = subprocess.run(["pc-run", str(test_bin)], capture_output=True, text=True, check=True)
    if '"exitCode": 0' not in t_res.stdout and '"exitCode":0' not in t_res.stdout:
        raise RuntimeError(f"C++20 unit tests failed:\n{t_res.stdout}")
    print("      SwissEph + Argon2id + C++20 unit tests PASSED.", flush=True)

    # Build hardened Android arm64-v8a JNI shared library
    so_out = BUILD_DIR / "jniLibs/arm64-v8a/libsuryachandra.so"
    so_out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([
        "clang++", "-std=c++20", "-shared", "-fPIC", "-O2",
        "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2",
        "-Wformat", "-Wformat-security", "-fvisibility=hidden",
        "-Wl,-z,relro", "-Wl,-z,now", "-Wl,-z,noexecstack",
        *inc_flags, *core_srcs, str(cpp_dir / "src/jni_bridge.cpp"), *c_objs,
        "-o", str(so_out), f"-L{PC_LIB}", "-lc++_shared", "-llog", "-landroid", "-ljnigraphics", "-lm",
    ], check=True)
    shutil.copy2(PC_LIB / "libc++_shared.so", so_out.parent / "libc++_shared.so")
    print(f"      Built {so_out.name} ({so_out.stat().st_size // 1024} KB)", flush=True)
    return so_out.parent


def build_apk() -> Path:
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    BUILD_DIR.mkdir(parents=True)
    DIST_DIR.mkdir(parents=True, exist_ok=True)

    # Ensure offline GeoDB & Play Store icons exist
    subprocess.run(["python3", str(ROOT / "tools/build_geodb.py")], check=True)
    subprocess.run(["python3", str(ROOT / "tools/export_store_icons.py")], check=True)

    jni_arm64_dir = compile_native_core()

    required_dep_names = [
        "activity-compose.jar", "androidx-activity.jar", "androidx-biometric.jar",
        "androidx-core.jar", "androidx-fragment.jar", "annotation.jar",
        "compose-animation-core.jar", "compose-animation.jar", "compose-foundation-layout.jar",
        "compose-foundation.jar", "compose-material3.jar", "compose-runtime-saveable.jar",
        "compose-runtime.jar", "compose-ui-geometry.jar", "compose-ui-graphics.jar",
        "compose-ui-text.jar", "compose-ui-unit.jar", "compose-ui.jar",
        "lifecycle-common.jar", "lifecycle-runtime.jar", "lifecycle-viewmodel.jar",
        "listenablefuture.jar", "savedstate.jar",
    ]
    omni_jars = [TC_DEPS / n for n in required_dep_names if (TC_DEPS / n).exists()]
    extra_jars = sorted(EXTRA_DEPS.glob("*.jar")) if EXTRA_DEPS.exists() else []
    by_pkg = collect_androidx_r_refs(omni_jars + extra_jars)

    print("[2/6] Compiling Android resources & Manifest with aapt2...", flush=True)
    res_stage = BUILD_DIR / "res_stage"
    shutil.copytree(ROOT / "app/src/main/res", res_stage)
    emit_androidx_xml_resources(by_pkg, res_stage / "values")

    res_flat = BUILD_DIR / "res.zip"
    gen_dir = BUILD_DIR / "gen"
    gen_dir.mkdir(parents=True)
    res_ap = BUILD_DIR / "resources.ap_"
    run_aapt2(["compile", "--dir", str(res_stage), "-o", str(res_flat)])
    extra_pkgs_arg = ":".join(sorted(by_pkg.keys()))
    run_aapt2([
        "link",
        "-I", str(TOOLCHAIN / "android-35.jar"),
        "--manifest", str(ROOT / "app/src/main/AndroidManifest.xml"),
        "--java", str(gen_dir),
        "--extra-packages", extra_pkgs_arg,
        "--min-sdk-version", "26",
        "--target-sdk-version", "35",
        "--version-code", VERSION_CODE,
        "--version-name", VERSION_NAME,
        "-o", str(res_ap),
        str(res_flat),
    ])

    fill_missing_r_java_stubs(by_pkg, gen_dir)
    r_classes_dir = BUILD_DIR / "r_classes"
    r_classes_dir.mkdir(parents=True, exist_ok=True)
    r_java_files = [str(p) for p in gen_dir.rglob("*.java")]
    subprocess.run(["javac", "-d", str(r_classes_dir), *r_java_files], check=True)
    r_jar = BUILD_DIR / "r.jar"
    subprocess.run(["jar", "cf", str(r_jar), "-C", str(r_classes_dir), "."], check=True)

    print("[3/6] Compiling Kotlin + Jetpack Compose sources...", flush=True)
    compiler_cp = ":".join(
        str(TC_KOTLIN / j)
        for j in (
            "kotlin-compiler-embeddable.jar", "kotlin-stdlib.jar",
            "kotlin-reflect.jar", "kotlinx-coroutines-core.jar", "annotations.jar",
        )
    )
    dep_jars = sorted(TC_DEPS.glob("*.jar"))
    runtime_cp = [
        str(TOOLCHAIN / "android-35.jar"),
        str(r_jar),
        str(TC_KOTLIN / "kotlin-stdlib.jar"),
        str(TC_KOTLIN / "kotlinx-coroutines-core.jar"),
        str(TC_KOTLIN / "annotations.jar"),
        *[str(j) for j in dep_jars],
        *[str(j) for j in extra_jars],
    ]
    kt_sources = [str(p) for p in (ROOT / "app/src/main/java").rglob("*.kt")]
    app_jar = BUILD_DIR / "mahakosh-app.jar"
    subprocess.run(
        [
            "java", "-Xmx1536m", "-cp", compiler_cp,
            "org.jetbrains.kotlin.cli.jvm.K2JVMCompiler",
            "-no-stdlib", "-no-reflect", "-jvm-target", "17",
            f"-Xplugin={TC_KOTLIN / 'kotlin-compose-plugin.jar'}",
            "-classpath", ":".join(runtime_cp),
            "-d", str(app_jar),
            *kt_sources,
        ],
        check=True,
    )

    print("[4/6] Running Google D8 DEX compiler...", flush=True)
    dex_dir = BUILD_DIR / "dex"
    dex_dir.mkdir(parents=True, exist_ok=True)
    dex_inputs = [
        str(app_jar), str(r_jar),
        str(TC_KOTLIN / "kotlin-stdlib.jar"),
        str(TC_KOTLIN / "kotlinx-coroutines-core.jar"),
        *[str(j) for j in omni_jars],
        *[str(j) for j in extra_jars],
    ]
    subprocess.run(
        [
            "java", "-Xmx1536m", "-cp", str(TOOLCHAIN / "r8.jar"),
            "com.android.tools.r8.D8",
            "--release", "--min-api", "26",
            "--lib", str(TOOLCHAIN / "android-35.jar"),
            "--output", str(dex_dir),
            *dex_inputs,
        ],
        check=True,
    )
    dex_files = sorted(dex_dir.glob("classes*.dex"))
    assert dex_files, "D8 produced no DEX files!"

    print("[5/6] Packaging APK with resources, DEX, assets, and arm64-v8a native .so...", flush=True)
    unsigned_apk = BUILD_DIR / "mahakosh-unsigned.apk"
    entries: list[tuple[str, bytes, bool]] = []
    with zipfile.ZipFile(res_ap, "r") as zin:
        for info in zin.infolist():
            data = zin.read(info.filename)
            store = info.filename == "resources.arsc" or info.filename.endswith(".png")
            entries.append((info.filename, data, store))
    for df in dex_files:
        entries.append((df.name, df.read_bytes(), False))
    for asset_file in (ROOT / "app/src/main/assets").rglob("*"):
        if asset_file.is_file():
            rel = asset_file.relative_to(ROOT / "app/src/main").as_posix()
            entries.append((rel, asset_file.read_bytes(), False))
    for so_file in jni_arm64_dir.glob("*.so"):
        entries.append((f"lib/arm64-v8a/{so_file.name}", so_file.read_bytes(), False))
    for ej in extra_jars:
        with zipfile.ZipFile(ej, "r") as zj:
            for name in zj.namelist():
                if name.startswith("META-INF/services/") and not name.endswith("/"):
                    entries.append((name, zj.read(name), False))

    buf = bytearray()
    central = bytearray()
    for name, data, store in entries:
        name_b = name.encode("utf-8")
        crc = zlib.crc32(data) & 0xFFFFFFFF
        if store:
            method, comp = 0, data
            pad_len = (-(len(buf) + 30 + len(name_b))) % 4
            extra = b"\x00" * pad_len
        else:
            method = 8
            co = zlib.compressobj(9, zlib.DEFLATED, -15)
            comp = co.compress(data) + co.flush()
            extra = b""
        local_off = len(buf)
        buf += struct.pack("<IHHHHHIIIHH", 0x04034B50, 20, 0, method, 0, 0, crc, len(comp), len(data), len(name_b), len(extra))
        buf += name_b + extra + comp
        central += struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, 20, 20, 0, method, 0, 0, crc, len(comp), len(data), len(name_b), 0, 0, 0, 0, 0, local_off)
        central += name_b
    cd_off = len(buf)
    buf += central
    buf += struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, len(entries), len(entries), len(central), cd_off, 0)
    unsigned_apk.write_bytes(bytes(buf))

    print("[6/6] Signing APK with Google apksig (v1+v2+v3)...", flush=True)
    ks_path = ROOT / "mahakosh-release.keystore"
    if not ks_path.exists():
        subprocess.run(
            [
                "keytool", "-genkeypair", "-v",
                "-keystore", str(ks_path),
                "-storetype", "PKCS12",
                "-storepass", "mahakosh2026",
                "-alias", "mahakosh",
                "-keyalg", "RSA", "-keysize", "2048",
                "-validity", "10000",
                "-dname", "CN=Surya-Chandra Mahakosh, O=Jyotisha Nepal, C=NP",
            ],
            check=True,
            capture_output=True,
        )

    signer_dir = BUILD_DIR / "signer"
    signer_dir.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["javac", "-cp", str(TOOLCHAIN / "apksig.jar"), "-d", str(signer_dir), str(WORKSPACE / "tools/ApkSignAndVerify.java")],
        check=True,
    )

    out_apk = DIST_DIR / f"SuryaChandraMahakosh-v{VERSION_NAME}.apk"
    res = subprocess.run(
        [
            "java", "-cp", f"{signer_dir}:{TOOLCHAIN / 'apksig.jar'}",
            "ApkSignAndVerify",
            str(unsigned_apk), str(out_apk), str(ks_path), "mahakosh2026", "mahakosh",
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    print("     ", res.stdout.strip(), flush=True)
    dl = Path("/sdcard/Download")
    if dl.is_dir():
        shutil.copy2(out_apk, dl / out_apk.name)
    print(f"\nSUCCESS! Built & signed APK: {out_apk} ({out_apk.stat().st_size / 1024:.1f} KB)", flush=True)
    return out_apk


if __name__ == "__main__":
    build_apk()
