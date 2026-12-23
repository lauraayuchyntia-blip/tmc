#!/usr/bin/env python3
"""
Integrates the custom C++17 OpenGL ES 3.0 Picori Launcher (libpicori_launcher.so)
and custom-themed TouchControllerOverlayView into a cloned samyost1/tmc-android tree,
applying Infinix Hot 9 Play (Android 10 / XOS 6.0) packaging & signing compatibility.
"""
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC_MOD = ROOT / "launcher_module" / "app" / "src" / "main"
TARGET = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "tmc-android"
ANDROID_APP = TARGET / "android" / "app"
APP_MAIN = ANDROID_APP / "src" / "main"

KOTLIN_VERSION = "1.9.24"


def copy_tree(src: Path, dst: Path) -> None:
    if not src.exists():
        raise FileNotFoundError(f"Missing source directory: {src}")
    dst.mkdir(parents=True, exist_ok=True)
    for item in src.rglob("*"):
        rel = item.relative_to(src)
        out = dst / rel
        if item.is_dir():
            out.mkdir(parents=True, exist_ok=True)
        else:
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(item, out)


def patch_root_gradle(root_gradle: Path) -> None:
    if not root_gradle.exists():
        print(f"WARN: {root_gradle} not found")
        return
    txt = root_gradle.read_text(encoding="utf-8")

    # Case 1: modern plugins { ... } block
    if "org.jetbrains.kotlin.android" not in txt and "kotlin-gradle-plugin" not in txt:
        if re.search(r'\bplugins\s*\{', txt):
            txt = re.sub(
                r'(\bplugins\s*\{)',
                rf"\1\n    id 'org.jetbrains.kotlin.android' version '{KOTLIN_VERSION}' apply false",
                txt,
                count=1,
            )
        # Case 2: legacy buildscript { dependencies { ... } } block
        elif re.search(r'classpath\s+["\']com\.android\.tools\.build:gradle:', txt):
            txt = re.sub(
                r'(classpath\s+["\']com\.android\.tools\.build:gradle:[^"\']+["\'])',
                rf"\1\n        classpath 'org.jetbrains.kotlin:kotlin-gradle-plugin:{KOTLIN_VERSION}'",
                txt,
                count=1,
            )
        else:
            # Prepend a buildscript block safely
            txt = (
                "buildscript {\n"
                "    repositories { google(); mavenCentral() }\n"
                "    dependencies {\n"
                f"        classpath 'org.jetbrains.kotlin:kotlin-gradle-plugin:{KOTLIN_VERSION}'\n"
                "    }\n"
                "}\n\n" + txt
            )
        root_gradle.write_text(txt, encoding="utf-8")
        print(f"Patched root gradle with Kotlin {KOTLIN_VERSION}: {root_gradle}")
    else:
        print(f"Root gradle already has Kotlin plugin: {root_gradle}")


def patch_build_gradle(gradle_path: Path) -> None:
    if not gradle_path.exists():
        print(f"WARN: {gradle_path} not found, skipping gradle patch")
        return
    txt = gradle_path.read_text(encoding="utf-8")

    # Apply Kotlin plugin supporting both modern plugins{} and legacy apply plugin:
    has_kotlin = any(
        token in txt
        for token in (
            "kotlin-android",
            "org.jetbrains.kotlin.android",
            "kotlin.android",
        )
    )
    if not has_kotlin:
        if re.search(r"id\s+['\"]com\.android\.application['\"]", txt):
            txt = re.sub(
                r"(id\s+['\"]com\.android\.application['\"])",
                r"\1\n    id 'org.jetbrains.kotlin.android'",
                txt,
                count=1,
            )
        elif re.search(r'id\(\s*["\']com\.android\.application["\']\s*\)', txt):
            txt = re.sub(
                r'(id\(\s*["\']com\.android\.application["\']\s*\))',
                r'\1\n    id("org.jetbrains.kotlin.android")',
                txt,
                count=1,
            )
        elif re.search(r"apply\s+plugin\s*:\s*['\"]com\.android\.application['\"]", txt):
            txt = re.sub(
                r"(apply\s+plugin\s*:\s*['\"]com\.android\.application['\"])",
                r"\1\napply plugin: 'kotlin-android'",
                txt,
                count=1,
            )
        else:
            txt = "apply plugin: 'kotlin-android'\n" + txt

    # Ensure minSdk 26 for Android 8+ / Android 10 (Infinix Hot 9 Play) stability
    txt = re.sub(r"minSdkVersion\s+\d+", "minSdkVersion 26", txt)
    txt = re.sub(r"minSdk\s*=?\s*\d+", "minSdk 26", txt)

    # Append a separate android { ... } block instead of injecting inside the first one
    # so we never accidentally break compileSdk/namespace/defaultConfig evaluation.
    extra_block = """
// --- Added by Picori Native Launcher integrator ---
android {
    externalNativeBuild {
        cmake {
            path "src/main/cpp/CMakeLists.txt"
        }
    }
    packaging {
        jniLibs {
            useLegacyPackaging true
        }
    }
    signingConfigs {
        debug {
            v1SigningEnabled true
            v2SigningEnabled true
        }
    }
}

tasks.withType(org.jetbrains.kotlin.gradle.tasks.KotlinCompile).configureEach {
    kotlinOptions {
        jvmTarget = "17"
    }
}
"""
    if "src/main/cpp/CMakeLists.txt" not in txt:
        txt = txt.rstrip() + "\n" + extra_block

    gradle_path.write_text(txt, encoding="utf-8")
    print(f"Patched app build.gradle: {gradle_path}")


def patch_manifest(manifest_path: Path) -> None:
    if not manifest_path.exists():
        print(f"WARN: {manifest_path} not found, skipping manifest patch")
        return
    txt = manifest_path.read_text(encoding="utf-8")

    # Add VIBRATE permission & OpenGL ES 3.0 feature
    if "android.permission.VIBRATE" not in txt:
        txt = txt.replace(
            "<application",
            '    <uses-permission android:name="android.permission.VIBRATE" />\n'
            '    <uses-feature android:glEsVersion="0x00030000" android:required="true" />\n\n    <application',
            1,
        )

    # Infinix Hot 9 Play / XOS 6.0 Android 10 compatibility
    if "android:extractNativeLibs=" in txt:
        txt = re.sub(
            r'android:extractNativeLibs="[^"]*"',
            'android:extractNativeLibs="true"',
            txt,
        )
    else:
        txt = txt.replace(
            "<application",
            '<application android:extractNativeLibs="true"',
            1,
        )

    # Remove existing MAIN/LAUNCHER intent-filter from TMCActivity so LauncherActivity opens first
    txt = re.sub(
        r'<intent-filter>\s*<action\s+android:name="android\.intent\.action\.MAIN"\s*/>\s*'
        r'<category\s+android:name="android\.intent\.category\.LAUNCHER"\s*/>\s*</intent-filter>',
        "",
        txt,
        flags=re.DOTALL,
    )

    activities = """
        <activity
            android:name="com.picori.launcher.LauncherActivity"
            android:exported="true"
            android:screenOrientation="sensorLandscape"
            android:configChanges="orientation|screenSize|keyboardHidden|smallestScreenSize|screenLayout">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>
        <activity
            android:name="com.picori.launcher.GameOverlayActivity"
            android:exported="false"
            android:screenOrientation="sensorLandscape"
            android:configChanges="orientation|screenSize|keyboardHidden|smallestScreenSize|screenLayout|navigation|uiMode" />
"""
    if "com.picori.launcher.LauncherActivity" not in txt:
        txt = txt.replace("</application>", activities + "\n    </application>", 1)

    manifest_path.write_text(txt, encoding="utf-8")
    print(f"Patched manifest: {manifest_path}")


def main() -> None:
    if not ANDROID_APP.exists():
        raise FileNotFoundError(f"tmc-android Android app not found at {ANDROID_APP}")

    copy_tree(SRC_MOD / "cpp", APP_MAIN / "cpp")
    copy_tree(SRC_MOD / "java", APP_MAIN / "java")
    print(f"Copied C++17 GLES3 launcher & Kotlin files into {APP_MAIN}")

    patch_root_gradle(TARGET / "android" / "build.gradle")
    patch_build_gradle(ANDROID_APP / "build.gradle")
    patch_manifest(APP_MAIN / "AndroidManifest.xml")
    print("Integration complete.")


if __name__ == "__main__":
    main()
