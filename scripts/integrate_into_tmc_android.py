#!/usr/bin/env python3
"""
Integrates the custom C++17 OpenGL ES 3.0 Picori Launcher (libpicori_launcher.so)
and custom-themed TouchControllerOverlayView into a cloned samyost1/tmc-android tree,
applying Infinix Hot 9 Play (Android 10 / XOS 6.0) packaging & signing compatibility.
"""
import os
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC_MOD = ROOT / "launcher_module" / "app" / "src" / "main"
TARGET = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "tmc-android"
ANDROID_APP = TARGET / "android" / "app"
APP_MAIN = ANDROID_APP / "src" / "main"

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

def patch_build_gradle(gradle_path: Path) -> None:
    if not gradle_path.exists():
        print(f"WARN: {gradle_path} not found, skipping gradle patch")
        return
    txt = gradle_path.read_text(encoding="utf-8")

    # Ensure Kotlin plugin is applied
    if "kotlin-android" not in txt and "org.jetbrains.kotlin.android" not in txt:
        if "id 'com.android.application'" in txt:
            txt = txt.replace(
                "id 'com.android.application'",
                "id 'com.android.application'\n    id 'org.jetbrains.kotlin.android'"
            )
        elif 'id("com.android.application")' in txt:
            txt = txt.replace(
                'id("com.android.application")',
                'id("com.android.application")\n    id("org.jetbrains.kotlin.android")'
            )

    # Set minSdk 26 for Android 8+ / Android 10 stability
    txt = re.sub(r'minSdk(?:Version)?\s*=?\s*\d+', 'minSdk 26', txt)

    # Add CMake externalNativeBuild + legacy jniLibs + v1/v2 signing if missing
    extra_android_block = """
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
    kotlinOptions {
        jvmTarget = '17'
    }
    signingConfigs {
        debug {
            v1SigningEnabled true
            v2SigningEnabled true
        }
    }
"""
    if "src/main/cpp/CMakeLists.txt" not in txt:
        idx = txt.find("android {")
        if idx != -1:
            brace = txt.find("{", idx) + 1
            txt = txt[:brace] + "\n" + extra_android_block + txt[brace:]

    # Ensure kotlin sourceSet includes src/main/java
    gradle_path.write_text(txt, encoding="utf-8")
    print(f"Patched {gradle_path}")

def patch_root_gradle(root_gradle: Path) -> None:
    if not root_gradle.exists():
        return
    txt = root_gradle.read_text(encoding="utf-8")
    if "org.jetbrains.kotlin.android" not in txt and "kotlin-gradle-plugin" not in txt:
        if "plugins {" in txt:
            txt = txt.replace(
                "plugins {",
                "plugins {\n    id 'org.jetbrains.kotlin.android' version '1.9.24' apply false"
            )
        root_gradle.write_text(txt, encoding="utf-8")
        print(f"Patched {root_gradle}")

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
            1
        )

    # Infinix Hot 9 Play / XOS 6.0 Android 10 compatibility
    if 'android:extractNativeLibs=' in txt:
        txt = re.sub(r'android:extractNativeLibs="[^"]*"', 'android:extractNativeLibs="true"', txt)
    else:
        txt = txt.replace("<application", '<application android:extractNativeLibs="true"', 1)

    # Remove existing MAIN/LAUNCHER intent-filter from TMCActivity so LauncherActivity opens first
    txt = re.sub(
        r'<intent-filter>\s*<action\s+android:name="android\.intent\.action\.MAIN"\s*/>\s*'
        r'<category\s+android:name="android\.intent\.category\.LAUNCHER"\s*/>\s*</intent-filter>',
        '',
        txt,
        flags=re.DOTALL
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
    print(f"Patched {manifest_path}")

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
