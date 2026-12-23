#!/usr/bin/env python3
"""
Disables upstream samyost1/tmc-android's built-in on-screen touch controller
and corner menu/screen buttons so ONLY Picori Native Launcher's custom-themed
TouchControllerOverlayView (with live Joystick) renders on top of the game.

Runs BEFORE `xmake -y` and `./gradlew assembleDebug` in GitHub Actions.
Also prints every matched file/line so CI logs show exact transparency.
"""
import re
import sys
from pathlib import Path

TARGET = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("tmc-android")
JAVA_DIR = TARGET / "android" / "app" / "src" / "main" / "java" / "dev" / "picori" / "tmc"
PORT_DIR = TARGET / "port"


def patch_java_dir() -> None:
    if not JAVA_DIR.exists():
        print(f"WARN: Java dir not found: {JAVA_DIR}")
        return
    print(f"=== Scanning upstream Java/Kotlin files in {JAVA_DIR} ===")
    for p in sorted(JAVA_DIR.rglob("*")):
        if p.suffix not in (".java", ".kt"):
            continue
        txt = p.read_text(encoding="utf-8", errors="replace")
        orig = txt
        name_l = p.name.lower()

        # 1. If a class file is specifically a touch/overlay/gamepad/controls view, make onDraw() a no-op
        #    and disable touch handling so it never draws or intercepts touches.
        if any(k in name_l for k in ("touch", "overlay", "gamepad", "controller", "control", "virtual")):
            print(f"  [MATCH FILE] {p.relative_to(TARGET)}")
            # Short-circuit onDraw(Canvas)
            txt = re.sub(
                r'(protected|public)?\s*void\s+onDraw\s*\(\s*(?:final\s+)?Canvas\s+\w+\s*\)\s*\{',
                r'\g<0>\n        return; // disabled by Picori Native Launcher v5\n',
                txt,
            )
            txt = re.sub(
                r'override\s+fun\s+onDraw\s*\(\s*\w+\s*:\s*Canvas\s*\??\s*\)\s*\{',
                r'\g<0>\n        return // disabled by Picori Native Launcher v5\n',
                txt,
            )
            # Short-circuit onTouchEvent(MotionEvent)
            txt = re.sub(
                r'public\s+boolean\s+onTouchEvent\s*\(\s*(?:final\s+)?MotionEvent\s+\w+\s*\)\s*\{',
                r'\g<0>\n        return false; // disabled by Picori Native Launcher v5\n',
                txt,
            )
            txt = re.sub(
                r'override\s+fun\s+onTouchEvent\s*\(\s*\w+\s*:\s*MotionEvent\s*\??\s*\)\s*:\s*Boolean\s*\{',
                r'\g<0>\n        return false // disabled by Picori Native Launcher v5\n',
                txt,
            )
            # Short-circuit any helper that adds/attaches overlay or sets VISIBLE
            txt = txt.replace("View.VISIBLE", "View.GONE")

        # 2. In TMCActivity itself, prevent showing/adding built-in touch overlay views
        if "tmcactivity" in name_l:
            print(f"  [INSPECT TMCActivity] {p.relative_to(TARGET)}")
            for line in txt.splitlines():
                if any(k in line.lower() for k in ("touch", "overlay", "control", "gamepad", "addcontentview", "mLayout.addView".lower())):
                    print(f"    > {line.strip()[:140]}")
            # Guard common addView calls for touch/overlay/menu buttons inside TMCActivity
            txt = re.sub(
                r'(\b(?:mLayout|root|container)\.addView\s*\(\s*[^;]*(?:[Tt]ouch|[Oo]verlay|[Cc]ontrol|[Bb]utton|[Mm]enu|[Pp]ad)[^;]*\)\s*;)',
                r'// disabled by Picori v5: \1',
                txt,
            )
            # Disable show/setVisible calls on touch control fields
            txt = re.sub(
                r'((?:[Tt]ouch|[Oo]verlay|[Cc]ontrol|[Bb]utton|[Mm]enu)[A-Za-z0-9_]*\s*\.\s*setVisibility\s*\()\s*View\.VISIBLE(\s*\))',
                r'\1View.GONE\2',
                txt,
            )

        if txt != orig:
            p.write_text(txt, encoding="utf-8")
            print(f"  [PATCHED] {p.relative_to(TARGET)}")


def patch_port_dir() -> None:
    if not PORT_DIR.exists():
        print(f"WARN: port dir not found: {PORT_DIR}")
        return
    print(f"=== Scanning upstream C/C++ touch overlay code in {PORT_DIR} ===")
    for p in sorted(PORT_DIR.rglob("*")):
        if p.suffix not in (".c", ".cpp"):
            continue
        name_l = p.name.lower()
        if any(k in name_l for k in ("touch", "overlay", "vpad", "gamepad_ui")):
            txt = p.read_text(encoding="utf-8", errors="replace")
            orig = txt
            print(f"  [MATCH C/C++] {p.relative_to(TARGET)}")
            # Short-circuit common void Render/Draw touch overlay functions
            txt = re.sub(
                r'(void\s+[A-Za-z0-9_]*(?:Touch|Overlay|VirtualPad|VPad)[A-Za-z0-9_]*(?:Render|Draw|Present)[A-Za-z0-9_]*\s*\([^)]*\)\s*\{)',
                r'\1\n    return; /* disabled by Picori Native Launcher v5 */\n',
                txt,
            )
            if txt != orig:
                p.write_text(txt, encoding="utf-8")
                print(f"  [PATCHED] {p.relative_to(TARGET)}")


def main() -> None:
    patch_java_dir()
    patch_port_dir()
    print("Upstream touch overlay patch pass finished.")


if __name__ == "__main__":
    main()
