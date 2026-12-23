#!/usr/bin/env python3
"""
Inspects samyost1/tmc-android's actual headers (include/save.h, include/player.h, src/main.c)
at CI build time, generates src/picori_cheats.c using verified struct fields,
registers it in xmake.lua, and hooks PicoriCheats_Tick() into AgbMain().
"""
import re
import sys
from pathlib import Path

TARGET = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("tmc-android")


def detect_field(text: str, candidates: list[str]) -> str | None:
    for c in candidates:
        if re.search(rf'\b{re.escape(c)}\b', text):
            return c
    return None


def main() -> None:
    save_h = TARGET / "include" / "save.h"
    player_h = TARGET / "include" / "player.h"
    entity_h = TARGET / "include" / "entity.h"
    main_c = TARGET / "src" / "main.c"
    xmake_lua = TARGET / "xmake.lua"

    if not save_h.exists() or not main_c.exists() or not xmake_lua.exists():
        print("WARN: expected tmc-android files missing; skipping cheat hook")
        return

    save_txt = save_h.read_text(encoding="utf-8", errors="replace")
    player_txt = player_h.read_text(encoding="utf-8", errors="replace") if player_h.exists() else ""
    entity_txt = entity_h.read_text(encoding="utf-8", errors="replace") if entity_h.exists() else ""

    f_health = detect_field(save_txt, ["health"])
    f_max_hp = detect_field(save_txt, ["maxHealth"])
    f_rupees = detect_field(save_txt, ["rupees"])
    f_bombs = detect_field(save_txt, ["bombCount", "bombs"])
    f_arrows = detect_field(save_txt, ["arrowCount", "arrows"])
    f_iframes = detect_field(entity_txt + "\n" + player_txt, ["iframes", "invulnerabilityTimer"])
    f_speed = detect_field(entity_txt, ["speed"])

    print(f"Detected fields: health={f_health}, maxHealth={f_max_hp}, rupees={f_rupees}, "
          f"bombs={f_bombs}, arrows={f_arrows}, iframes={f_iframes}, speed={f_speed}")

    body_lines = []
    if f_health and f_max_hp:
        body_lines.append(f"    if (s_inf_hp && gSave.stats.{f_max_hp} > 0) gSave.stats.{f_health} = gSave.stats.{f_max_hp};")
    if f_rupees:
        body_lines.append(f"    if (s_max_rupees && gSave.stats.{f_rupees} < 999) gSave.stats.{f_rupees} = 999;")
    if f_bombs:
        body_lines.append(f"    if (s_inf_bombs && gSave.stats.{f_bombs} < 99) gSave.stats.{f_bombs} = 99;")
    if f_arrows:
        body_lines.append(f"    if (s_inf_arrows && gSave.stats.{f_arrows} < 99) gSave.stats.{f_arrows} = 99;")
    if f_iframes:
        body_lines.append(f"    if (s_invincible && gPlayerEntity.base.{f_iframes} < 4) gPlayerEntity.base.{f_iframes} = 4;")
    # Guard speed safely only on simple scalar speed field (u16/s16)
    if f_speed and re.search(rf'\b(?:u16|s16|u32|s32)\s+{re.escape(f_speed)}\s*;', entity_txt):
        body_lines.append(
            f"    if (s_speed && gPlayerEntity.base.{f_speed} > 0 && gPlayerEntity.base.{f_speed} < 0x200) "
            f"gPlayerEntity.base.{f_speed} = 0x200;"
        )

    use_base = "gPlayerEntity.base."
    if "struct PlayerEntity" not in player_txt and "PlayerEntity" not in player_txt:
        use_base = "gPlayerEntity."
        body_lines = [ln.replace("gPlayerEntity.base.", use_base) for ln in body_lines]
    # Also handle if gPlayerEntity is typed directly as Entity (no .base)
    if re.search(r'extern\s+Entity\s+gPlayerEntity\s*;', player_txt + "\n" + entity_txt):
        body_lines = [ln.replace("gPlayerEntity.base.", "gPlayerEntity.") for ln in body_lines]

    includes = ['#include <stdio.h>', '#include <stdlib.h>', '#include <string.h>', '#include "save.h"']
    if player_h.exists():
        includes.append('#include "player.h"')

    cheat_c = TARGET / "src" / "picori_cheats.c"
    code = "\n".join(includes) + """

static int s_init = 0;
static int s_frame = 0;
static int s_inf_hp = 0;
static int s_max_rupees = 0;
static int s_inf_bombs = 0;
static int s_inf_arrows = 0;
static int s_invincible = 0;
static int s_speed = 0;

static void PicoriCheats_Reload(void) {
    const char* paths[2] = {
        "/storage/emulated/0/Android/data/dev.picori.tmc/files/launcher_config.cfg",
        "launcher_config.cfg"
    };
    FILE* f = NULL;
    for (int i = 0; i < 2 && !f; ++i) {
        f = fopen(paths[i], "r");
    }
    if (!f) return;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\\0';
        int val = atoi(eq + 1);
        if (strcmp(line, "cheat_inf_hp") == 0) s_inf_hp = val;
        else if (strcmp(line, "cheat_max_rupees") == 0) s_max_rupees = val;
        else if (strcmp(line, "cheat_inf_bombs") == 0) s_inf_bombs = val;
        else if (strcmp(line, "cheat_inf_arrows") == 0) s_inf_arrows = val;
        else if (strcmp(line, "cheat_invincible") == 0) s_invincible = val;
        else if (strcmp(line, "cheat_speed") == 0) s_speed = val;
    }
    fclose(f);
}

void PicoriCheats_Tick(void) {
    if (!s_init || (++s_frame >= 60)) {
        s_init = 1;
        s_frame = 0;
        PicoriCheats_Reload();
    }
""" + "\n".join(body_lines) + "\n}\n"

    cheat_c.write_text(code, encoding="utf-8")
    print(f"Generated {cheat_c} ({len(body_lines)} active cheat hooks)")

    # Hook into src/main.c right after ReadKeyInput();
    mt = main_c.read_text(encoding="utf-8", errors="replace")
    if "PicoriCheats_Tick" not in mt:
        mt = "extern void PicoriCheats_Tick(void);\n" + mt
        if "ReadKeyInput();" in mt:
            mt = mt.replace("ReadKeyInput();", "ReadKeyInput();\n        PicoriCheats_Tick();", 1)
            main_c.write_text(mt, encoding="utf-8")
            print("Hooked PicoriCheats_Tick() into src/main.c")
        else:
            print("WARN: ReadKeyInput(); not found in src/main.c; cheat tick not hooked")

    # Register src/picori_cheats.c in xmake.lua inside target("tmc_pc")
    xt = xmake_lua.read_text(encoding="utf-8", errors="replace")
    if "src/picori_cheats.c" not in xt:
        m = re.search(r'add_files\(\s*"src/main\.c"\s*\)', xt)
        if m:
            xt = xt[:m.end()] + '\n    add_files("src/picori_cheats.c")' + xt[m.end():]
        else:
            # Fallback: add inside target("tmc_pc")
            t = re.search(r'target\(\s*"tmc_pc"\s*\)', xt)
            if t:
                xt = xt[:t.end()] + '\n    add_files("src/picori_cheats.c")' + xt[t.end():]
        xmake_lua.write_text(xt, encoding="utf-8")
        print("Registered src/picori_cheats.c in xmake.lua")


if __name__ == "__main__":
    main()
