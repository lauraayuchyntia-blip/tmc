#include "launcher_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

static float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

static std::string formatBytesMB(uint64_t bytes) {
    char buf[32];
    double mb = double(bytes) / (1024.0 * 1024.0);
    std::snprintf(buf, sizeof(buf), "%.2f MB", mb);
    return std::string(buf);
}

bool LauncherUI::init(const std::string& configPath, const std::string& defaultRomPath) {
    m_configPath = configPath;
    m_cfg.loadFromFile(configPath);
    if (m_cfg.romPath.empty() && !defaultRomPath.empty()) {
        m_cfg.romPath = defaultRomPath;
    }
    m_rom = GbaRomInfo::inspectFile(m_cfg.romPath);
    if (m_rom.canLaunchNative()) {
        m_statusMsg = "READY · " + m_rom.statusLabel();
        m_statusErr = false;
    } else if (m_rom.status == RomStatus::NoRom) {
        m_statusMsg = "TAP LOAD .GBA TO SELECT MINISH CAP ROM";
        m_statusErr = false;
    } else {
        m_statusMsg = m_rom.statusLabel();
        m_statusErr = true;
    }
    return m_gl.init();
}

void LauncherUI::shutdown() {
    if (m_configDirty && !m_configPath.empty()) {
        m_cfg.saveToFile(m_configPath);
        m_configDirty = false;
    }
    m_gl.shutdown();
}

void LauncherUI::onResize(int width, int height) {
    m_w = std::max(1, width);
    m_h = std::max(1, height);
}

void LauncherUI::onTouch(int action, float x, float y) {
    m_touchX = x;
    m_touchY = y;
    if (action == 0) { // DOWN
        m_touchDown = true;
        m_touchJustDown = true;
        m_lastTouchY = y;
    } else if (action == 1 || action == 3) { // UP / CANCEL
        m_touchDown = false;
        m_touchJustUp = true;
        m_activeSliderId.clear();
        m_draggingCtrl = -1;
    } else if (action == 2) { // MOVE
        if (m_draggingCtrl >= 0) {
            float nx = clampf((x - m_previewBox.x) / std::max(1.0f, m_previewBox.w), 0.06f, 0.94f);
            float ny = clampf((y - m_previewBox.y) / std::max(1.0f, m_previewBox.h), 0.10f, 0.92f);
            ButtonPos* slots[7] = {
                &m_cfg.controller.dpad, &m_cfg.controller.btnA, &m_cfg.controller.btnB,
                &m_cfg.controller.btnL, &m_cfg.controller.btnR,
                &m_cfg.controller.btnSelect, &m_cfg.controller.btnStart
            };
            *slots[m_draggingCtrl] = {nx, ny};
            markDirty();
        }
        m_lastTouchY = y;
    }
}

void LauncherUI::onRomUpdated(const std::string& romPath) {
    m_cfg.romPath = romPath;
    m_rom = GbaRomInfo::inspectFile(romPath);
    markDirty();
    if (m_rom.canLaunchNative()) {
        m_statusMsg = "LOADED · " + m_rom.statusLabel();
        m_statusErr = false;
    } else {
        m_statusMsg = m_rom.statusLabel();
        m_statusErr = true;
    }
}

void LauncherUI::setStatusBanner(const std::string& msg, bool isError) {
    m_statusMsg = msg;
    m_statusErr = isError;
}

void LauncherUI::queueAction(LauncherAction act) {
    if (m_pendingAction == LauncherAction::None) {
        m_pendingAction = act;
    }
}

void LauncherUI::consumeAction() {
    m_pendingAction = LauncherAction::None;
}

void LauncherUI::markDirty() {
    m_configDirty = true;
    if (!m_configPath.empty()) {
        m_cfg.saveToFile(m_configPath);
        m_configDirty = false;
    }
}

float LauncherUI::uiScale() const {
    float base = std::min(float(m_w), float(m_h));
    return clampf(base / 540.0f, 0.85f, 2.2f);
}

bool LauncherUI::button(const std::string& /*id*/, const Rect& r, const std::string& label,
                        bool primary, float s, float radiusOverride) {
    const auto& th = m_cfg.uiTheme;
    bool inside = r.hit(m_touchX, m_touchY);
    bool pressed = inside && m_touchDown;
    float rad = (radiusOverride >= 0.0f) ? radiusOverride : th.cornerRadius * s;

    ColorRGBA fill = primary ? th.accent : th.surface2;
    if (pressed) {
        fill.r = clampf(fill.r * 0.82f, 0.0f, 1.0f);
        fill.g = clampf(fill.g * 0.82f, 0.0f, 1.0f);
        fill.b = clampf(fill.b * 0.82f, 0.0f, 1.0f);
    }
    ColorRGBA border = primary ? th.accent : th.border;
    ColorRGBA txt = primary ? ColorRGBA::fromHexRGB(0x0B100D) : th.text;

    m_gl.drawRoundRect(r.x, r.y, r.w, r.h, rad, fill, th.borderWidth * s, border);
    m_gl.drawTextCentered(label, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.85f * s, txt);

    if (m_touchJustUp && inside && m_activeSliderId.empty() && m_draggingCtrl < 0) {
        if (m_cfg.controller.haptics) queueAction(LauncherAction::Vibrate);
        return true;
    }
    return false;
}

bool LauncherUI::chip(const std::string& /*id*/, const Rect& r, const std::string& label,
                      bool selected, float s) {
    const auto& th = m_cfg.uiTheme;
    bool inside = r.hit(m_touchX, m_touchY);
    ColorRGBA fill = selected ? th.accent : th.surface;
    ColorRGBA txt = selected ? ColorRGBA::fromHexRGB(0x0B100D) : th.textDim;
    ColorRGBA border = selected ? th.accent : th.border;
    m_gl.drawRoundRect(r.x, r.y, r.w, r.h, std::min(th.cornerRadius * s, r.h * 0.45f),
                       fill, th.borderWidth * s, border);
    m_gl.drawTextCentered(label, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.45f * s, txt);
    if (m_touchJustUp && inside && m_activeSliderId.empty() && m_draggingCtrl < 0) {
        return true;
    }
    return false;
}

bool LauncherUI::toggleRow(const std::string& /*id*/, float x, float y, float w, float h,
                           const std::string& label, bool& value, float s) {
    const auto& th = m_cfg.uiTheme;
    Rect row = {x, y, w, h};
    m_gl.drawRoundRect(x, y, w, h, th.cornerRadius * s * 0.8f, th.surface, th.borderWidth * s, th.border);
    m_gl.drawText(label, x + 14.0f * s, y + h * 0.5f - 6.0f * s, 1.6f * s, th.text);

    float swW = 54.0f * s;
    float swH = 26.0f * s;
    float swX = x + w - swW - 14.0f * s;
    float swY = y + (h - swH) * 0.5f;
    m_gl.drawRoundRect(swX, swY, swW, swH, swH * 0.5f,
                       value ? th.accent : th.surface2, th.borderWidth * s, th.border);
    float knobR = swH * 0.36f;
    float knobCx = value ? (swX + swW - swH * 0.5f) : (swX + swH * 0.5f);
    m_gl.drawCircle(knobCx, swY + swH * 0.5f, knobR, ColorRGBA::fromHexRGB(0xF5F8F6));

    if (m_touchJustUp && row.hit(m_touchX, m_touchY) && m_activeSliderId.empty() && m_draggingCtrl < 0) {
        value = !value;
        markDirty();
        return true;
    }
    return false;
}

bool LauncherUI::sliderRow(const std::string& id, float x, float y, float w, float h,
                           const std::string& label, float& value, float minV, float maxV,
                           const std::string& valueText, float s) {
    const auto& th = m_cfg.uiTheme;
    m_gl.drawRoundRect(x, y, w, h, th.cornerRadius * s * 0.8f, th.surface, th.borderWidth * s, th.border);
    m_gl.drawText(label, x + 14.0f * s, y + 10.0f * s, 1.4f * s, th.textDim);
    float tw = m_gl.measureTextWidth(valueText, 1.4f * s);
    m_gl.drawText(valueText, x + w - tw - 14.0f * s, y + 10.0f * s, 1.4f * s, th.accent);

    float trackX = x + 14.0f * s;
    float trackW = w - 28.0f * s;
    float trackY = y + h - 18.0f * s;
    float trackH = 8.0f * s;
    Rect hitBox = {trackX - 8.0f * s, trackY - 12.0f * s, trackW + 16.0f * s, 32.0f * s};

    bool changed = false;
    if (m_touchJustDown && hitBox.hit(m_touchX, m_touchY) && m_draggingCtrl < 0) {
        m_activeSliderId = id;
    }
    if (m_touchDown && m_activeSliderId == id) {
        float t = clampf((m_touchX - trackX) / std::max(1.0f, trackW), 0.0f, 1.0f);
        float nv = minV + t * (maxV - minV);
        if (std::fabs(nv - value) > 0.0005f) {
            value = nv;
            changed = true;
            markDirty();
        }
    }

    float norm = clampf((value - minV) / std::max(0.0001f, maxV - minV), 0.0f, 1.0f);
    m_gl.drawRoundRect(trackX, trackY, trackW, trackH, trackH * 0.5f, th.surface2);
    m_gl.drawRoundRect(trackX, trackY, trackW * norm, trackH, trackH * 0.5f, th.accent);
    m_gl.drawCircle(trackX + trackW * norm, trackY + trackH * 0.5f, 9.0f * s,
                    th.text, 2.0f * s, th.accent);
    return changed;
}

void LauncherUI::drawTopBar(float s) {
    const auto& th = m_cfg.uiTheme;
    float barH = 54.0f * s;
    m_gl.drawRoundRect(0, 0, float(m_w), barH, 0.0f, th.surface, 0.0f, th.border);
    m_gl.drawRoundRect(0, barH - 1.5f * s, float(m_w), 1.5f * s, 0.0f, th.border);

    // Solid minimal triforce-like diamond mark (geometric vector, no emoji)
    m_gl.drawRoundRect(16.0f * s, 14.0f * s, 26.0f * s, 26.0f * s, 6.0f * s, th.accent);
    m_gl.drawTextCentered("M", 29.0f * s, 27.0f * s, 2.0f * s, ColorRGBA::fromHexRGB(0x0B100D));

    m_gl.drawText("PICORI NATIVE LAUNCHER", 52.0f * s, 13.0f * s, 1.9f * s, th.text);
    m_gl.drawText("MINISH CAP  |  GLES 3.0  |  NO EMULATION", 52.0f * s, 32.0f * s, 1.15f * s, th.textDim);

    // Right status pill
    ColorRGBA badgeCol = m_statusErr ? ColorRGBA::fromHexRGB(0xDF5B5B)
                        : (m_rom.canLaunchNative() ? th.accent : th.surface2);
    std::string badgeTxt = m_rom.canLaunchNative() ? "NATIVE READY" : "ROM NEEDED";
    float bw = 136.0f * s;
    float bx = float(m_w) - bw - 14.0f * s;
    m_gl.drawRoundRect(bx, 13.0f * s, bw, 28.0f * s, 14.0f * s, badgeCol);
    ColorRGBA bt = m_rom.canLaunchNative() || m_statusErr ? ColorRGBA::fromHexRGB(0x0E1210) : th.textDim;
    m_gl.drawTextCentered(badgeTxt, bx + bw * 0.5f, 27.0f * s, 1.25f * s, bt);
}

void LauncherUI::drawTabBar(float s) {
    const auto& th = m_cfg.uiTheme;
    float tabH = 48.0f * s;
    float tabY = float(m_h) - tabH;
    m_gl.drawRoundRect(0, tabY, float(m_w), tabH, 0.0f, th.surface);
    m_gl.drawRoundRect(0, tabY, float(m_w), 1.5f * s, 0.0f, th.border);

    const char* labels[6] = {"HOME", "SETTINGS", "CTRL", "THEME", "PAD SKIN", "CHEATS"};
    float gap = 6.0f * s;
    float pad = 10.0f * s;
    float itemW = (float(m_w) - pad * 2.0f - gap * 5.0f) / 6.0f;

    for (int i = 0; i < 6; ++i) {
        Rect r = {pad + i * (itemW + gap), tabY + 7.0f * s, itemW, tabH - 14.0f * s};
        bool sel = (static_cast<int>(m_tab) == i);
        if (chip("tab", r, labels[i], sel, s)) {
            m_tab = static_cast<LauncherTab>(i);
            m_scrollY = 0.0f;
            m_layoutEditMode = false;
        }
    }
}

void LauncherUI::drawHomeTab(float s, float contentY, float contentH) {
    const auto& th = m_cfg.uiTheme;
    float pad = 18.0f * s;
    bool landscape = (m_w > m_h);

    if (landscape) {
        float leftW = (float(m_w) - pad * 3.0f) * 0.56f;
        float rightX = pad * 2.0f + leftW;
        float rightW = float(m_w) - rightX - pad;

        // ROM Card
        Rect card = {pad, contentY + pad * 0.7f, leftW, contentH - pad * 1.4f};
        m_gl.drawRoundRect(card.x, card.y, card.w, card.h, th.cornerRadius * s, th.surface, th.borderWidth * s, th.border);
        m_gl.drawText("GAME CARTRIDGE", card.x + 18.0f * s, card.y + 18.0f * s, 1.3f * s, th.accent);
        std::string titleStr = m_rom.loaded ? m_rom.title : "The Legend of Zelda: The Minish Cap";
        m_gl.drawText(titleStr, card.x + 18.0f * s, card.y + 40.0f * s, 2.0f * s, th.text);

        float infoY = card.y + 78.0f * s;
        float rowH = 26.0f * s;
        m_gl.drawText("CODE: " + (m_rom.loaded ? m_rom.gameCode : std::string("--")), card.x + 18.0f * s, infoY, 1.5f * s, th.textDim);
        m_gl.drawText("MAKER: " + (m_rom.loaded ? m_rom.makerCode : std::string("--")), card.x + 18.0f * s, infoY + rowH, 1.5f * s, th.textDim);
        m_gl.drawText("SIZE: " + (m_rom.loaded ? formatBytesMB(m_rom.sizeBytes) : std::string("--")), card.x + 18.0f * s, infoY + rowH * 2, 1.5f * s, th.textDim);
        m_gl.drawText("STATUS: " + m_rom.statusLabel(), card.x + 18.0f * s, infoY + rowH * 3, 1.45f * s,
                      m_rom.canLaunchNative() ? th.accent : th.textDim);

        std::string shaShort = m_rom.sha1Hex.empty() ? "Not verified yet" : (m_rom.sha1Hex.substr(0, 20) + "...");
        m_gl.drawText("SHA1: " + shaShort, card.x + 18.0f * s, infoY + rowH * 4, 1.25f * s, th.textDim);

        // Hardware strip
        m_gl.drawRoundRect(card.x + 18.0f * s, card.y + card.h - 48.0f * s, card.w - 36.0f * s, 32.0f * s,
                           8.0f * s, th.surface2, 1.0f * s, th.border);
        m_gl.drawTextCentered("NATIVE ARM64  |  POWERVR GE8320  |  OPENGL ES 3.0",
                              card.x + card.w * 0.5f, card.y + card.h - 32.0f * s, 1.15f * s, th.textDim);

        // Right Action Panel
        float btnH = 66.0f * s;
        float topY = contentY + pad * 0.7f;
        Rect loadBtn = {rightX, topY, rightW, btnH};
        if (button("load_gba", loadBtn, "LOAD .GBA / .ZIP", false, s)) {
            queueAction(LauncherAction::PickRom);
        }

        Rect runBtn = {rightX, topY + btnH + 14.0f * s, rightW, btnH + 16.0f * s};
        if (button("run_native", runBtn, m_rom.canLaunchNative() ? "RUN NATIVE" : "RUN (LOAD .GBA)", true, s)) {
            if (m_rom.canLaunchNative()) {
                markDirty();
                queueAction(LauncherAction::RunNative);
            } else {
                setStatusBanner("PLEASE LOAD MINISH CAP .GBA FIRST", true);
                queueAction(LauncherAction::PickRom);
            }
        }

        // Quick summary card
        float sumY = runBtn.y + runBtn.h + 16.0f * s;
        float sumH = (contentY + contentH - pad * 0.7f) - sumY;
        if (sumH > 50.0f * s) {
            m_gl.drawRoundRect(rightX, sumY, rightW, sumH, th.cornerRadius * s, th.surface, th.borderWidth * s, th.border);
            m_gl.drawText("ACTIVE PROFILE", rightX + 16.0f * s, sumY + 14.0f * s, 1.25f * s, th.accent);
            std::string rMode = (m_cfg.settings.rendererMode == 0) ? "GPU GLES 3.0" : "Software PPU";
            std::string aMode = (m_cfg.settings.aspectMode == 0) ? "3:2 Original" :
                                (m_cfg.settings.aspectMode == 1 ? "Widescreen" : "Fullscreen");
            m_gl.drawText("Video: " + rMode + " (" + aMode + ")", rightX + 16.0f * s, sumY + 38.0f * s, 1.3f * s, th.text);
            m_gl.drawText("Theme: " + m_cfg.uiTheme.presetName, rightX + 16.0f * s, sumY + 60.0f * s, 1.3f * s, th.textDim);
            m_gl.drawText("Pad Skin: " + m_cfg.ctrlTheme.presetName, rightX + 16.0f * s, sumY + 82.0f * s, 1.3f * s, th.textDim);
        }
    } else {
        // Portrait layout
        float cw = float(m_w) - pad * 2.0f;
        Rect card = {pad, contentY + pad * 0.6f, cw, 220.0f * s};
        m_gl.drawRoundRect(card.x, card.y, card.w, card.h, th.cornerRadius * s, th.surface, th.borderWidth * s, th.border);
        m_gl.drawText("GAME CARTRIDGE (NATIVE PORT)", card.x + 16.0f * s, card.y + 18.0f * s, 1.3f * s, th.accent);
        m_gl.drawText(m_rom.loaded ? m_rom.title : "Minish Cap (USA)", card.x + 16.0f * s, card.y + 44.0f * s, 2.0f * s, th.text);
        m_gl.drawText("STATUS: " + m_rom.statusLabel(), card.x + 16.0f * s, card.y + 84.0f * s, 1.4f * s,
                      m_rom.canLaunchNative() ? th.accent : th.textDim);
        m_gl.drawText("CODE: " + (m_rom.loaded ? m_rom.gameCode : std::string("--")) +
                      "   SIZE: " + (m_rom.loaded ? formatBytesMB(m_rom.sizeBytes) : std::string("--")),
                      card.x + 16.0f * s, card.y + 114.0f * s, 1.35f * s, th.textDim);
        m_gl.drawText("ENGINE: Project Picori (zeldaret/tmc C/C++)", card.x + 16.0f * s, card.y + 148.0f * s, 1.2f * s, th.textDim);
        m_gl.drawText("DEVICE: Infinix Hot 9 Play | GLES 3.0", card.x + 16.0f * s, card.y + 174.0f * s, 1.2f * s, th.textDim);

        float by = card.y + card.h + 18.0f * s;
        if (button("load_gba", {pad, by, cw, 62.0f * s}, "LOAD .GBA / .ZIP", false, s)) {
            queueAction(LauncherAction::PickRom);
        }
        if (button("run_native", {pad, by + 76.0f * s, cw, 74.0f * s},
                   m_rom.canLaunchNative() ? "RUN NATIVE" : "RUN (LOAD .GBA FIRST)", true, s)) {
            if (m_rom.canLaunchNative()) {
                markDirty();
                queueAction(LauncherAction::RunNative);
            } else {
                queueAction(LauncherAction::PickRom);
            }
        }
    }
}

void LauncherUI::drawSettingsTab(float s, float contentY, float contentH) {
    const auto& th = m_cfg.uiTheme;
    float pad = 16.0f * s;
    float colGap = 14.0f * s;
    bool twoCol = (m_w > m_h);
    float colW = twoCol ? (float(m_w) - pad * 2.0f - colGap) * 0.5f : (float(m_w) - pad * 2.0f);
    float xL = pad;
    float xR = twoCol ? (pad + colW + colGap) : pad;
    float y = contentY + 12.0f * s;
    float rowH = 44.0f * s;
    float gap = 8.0f * s;

    // Video group
    m_gl.drawText("VIDEO & OPENGL ES 3.0", xL, y, 1.3f * s, th.accent);
    y += 20.0f * s;

    // Renderer mode chips
    float hw = (colW - gap) * 0.5f;
    if (chip("r_gpu", {xL, y, hw, 38.0f * s}, "GPU GLES 3.0", m_cfg.settings.rendererMode == 0, s)) {
        m_cfg.settings.rendererMode = 0; markDirty();
    }
    if (chip("r_sw", {xL + hw + gap, y, hw, 38.0f * s}, "SOFTWARE PPU", m_cfg.settings.rendererMode == 1, s)) {
        m_cfg.settings.rendererMode = 1; markDirty();
    }
    y += 46.0f * s;

    // Aspect ratio
    float aw = (colW - gap * 2.0f) / 3.0f;
    if (chip("a_32", {xL, y, aw, 36.0f * s}, "3:2 ORIG", m_cfg.settings.aspectMode == 0, s)) {
        m_cfg.settings.aspectMode = 0; markDirty();
    }
    if (chip("a_ws", {xL + aw + gap, y, aw, 36.0f * s}, "WIDESCREEN", m_cfg.settings.aspectMode == 1, s)) {
        m_cfg.settings.aspectMode = 1; markDirty();
    }
    if (chip("a_fl", {xL + (aw + gap) * 2.0f, y, aw, 36.0f * s}, "FULLSCREEN", m_cfg.settings.aspectMode == 2, s)) {
        m_cfg.settings.aspectMode = 2; markDirty();
    }
    y += 44.0f * s;

    float scaleF = float(m_cfg.settings.resScale);
    char scaleTxt[16];
    std::snprintf(scaleTxt, sizeof(scaleTxt), "%dx", m_cfg.settings.resScale);
    if (sliderRow("res_scale", xL, y, colW, 54.0f * s, "RESOLUTION SCALE", scaleF, 1.0f, 3.0f, scaleTxt, s)) {
        m_cfg.settings.resScale = std::max(1, std::min(3, int(std::round(scaleF))));
        markDirty();
    }
    y += 62.0f * s;

    toggleRow("show_fps", xL, y, colW, rowH, "SHOW FPS COUNTER", m_cfg.settings.showFps, s);
    y += rowH + gap;
    toggleRow("vsync", xL, y, colW, rowH, "VSYNC (ANTI-TEAR)", m_cfg.settings.vsync, s);

    // Right column
    float ry = twoCol ? (contentY + 12.0f * s) : (y + rowH + 14.0f * s);
    m_gl.drawText("AUDIO & SYSTEM", xR, ry, 1.3f * s, th.accent);
    ry += 20.0f * s;
    toggleRow("audio_en", xR, ry, colW, rowH, "AUDIO ENABLE", m_cfg.settings.audioEnabled, s);
    ry += rowH + gap;

    char volTxt[16];
    std::snprintf(volTxt, sizeof(volTxt), "%d%%", int(std::round(m_cfg.settings.audioVolume * 100.0f)));
    sliderRow("audio_vol", xR, ry, colW, 54.0f * s, "MASTER VOLUME", m_cfg.settings.audioVolume, 0.0f, 1.0f, volTxt, s);
    ry += 62.0f * s;

    if (chip("f_near", {xR, ry, hw, 38.0f * s}, "NEAREST SHARP", m_cfg.settings.textureFilter == 0, s)) {
        m_cfg.settings.textureFilter = 0; markDirty();
    }
    if (chip("f_bil", {xR + hw + gap, ry, hw, 38.0f * s}, "BILINEAR", m_cfg.settings.textureFilter == 1, s)) {
        m_cfg.settings.textureFilter = 1; markDirty();
    }
    ry += 46.0f * s;

    toggleRow("low_ram", xR, ry, colW, rowH, "LOW-RAM MODE (4GB)", m_cfg.settings.lowRamMode, s);
    ry += rowH + gap;

    if (ry + 32.0f * s < contentY + contentH) {
        m_gl.drawRoundRect(xR, ry, colW, 38.0f * s, 8.0f * s, th.surface2, 1.0f * s, th.border);
        m_gl.drawText("SAVE: Android/data/dev.picori.tmc/files/baserom.sav", xR + 12.0f * s, ry + 13.0f * s, 1.05f * s, th.textDim);
    }
}

void LauncherUI::drawControllerPreview(const Rect& box, bool draggable, float s) {
    const auto& th = m_cfg.uiTheme;
    const auto& ct = m_cfg.ctrlTheme;
    const auto& cc = m_cfg.controller;
    m_previewBox = box;

    m_gl.drawRoundRect(box.x, box.y, box.w, box.h, th.cornerRadius * s,
                       ColorRGBA::fromHexRGB(0x0A0D0B), th.borderWidth * s, th.border);
    m_gl.drawTextCentered(draggable ? "DRAG BUTTONS TO REPOSITION" : "LIVE CONTROLLER PREVIEW",
                          box.x + box.w * 0.5f, box.y + 18.0f * s, 1.15f * s, th.textDim);

    float sc = cc.globalScale * (box.h / 240.0f);
    float op = cc.globalOpacity;
    auto withOp = [&](ColorRGBA c) { c.a *= op; return c; };

    struct Item { const char* lbl; ButtonPos* pos; float w; float h; ColorRGBA col; float lblScale; };
    Item items[7] = {
        {"+",   &m_cfg.controller.dpad,      60.0f * sc, 60.0f * sc, withOp(ct.dpad),      2.2f * sc},
        {"A",   &m_cfg.controller.btnA,      34.0f * sc, 34.0f * sc, withOp(ct.btnA),      1.6f * sc},
        {"B",   &m_cfg.controller.btnB,      34.0f * sc, 34.0f * sc, withOp(ct.btnB),      1.6f * sc},
        {"L",   &m_cfg.controller.btnL,      44.0f * sc, 20.0f * sc, withOp(ct.triggerLR), 1.25f * sc},
        {"R",   &m_cfg.controller.btnR,      44.0f * sc, 20.0f * sc, withOp(ct.triggerLR), 1.25f * sc},
        {"SEL", &m_cfg.controller.btnSelect, 34.0f * sc, 16.0f * sc, withOp(ct.startSel),  1.0f * sc},
        {"STA", &m_cfg.controller.btnStart,  34.0f * sc, 16.0f * sc, withOp(ct.startSel),  1.0f * sc},
    };

    float strokePx = ct.strokeWidth * (box.h / 240.0f) * 0.65f;
    for (int i = 0; i < 7; ++i) {
        float cx = box.x + items[i].pos->x * box.w;
        float cy = box.y + items[i].pos->y * box.h;
        float bw = items[i].w;
        float bh = items[i].h;
        float rad = (ct.shapeStyle == 0) ? (std::min(bw, bh) * 0.5f)
                  : (ct.shapeStyle == 1 ? std::min(bw, bh) * 0.25f : std::max(2.0f, 2.0f * sc));

        if (draggable && m_touchJustDown && m_activeSliderId.empty()) {
            Rect hr = {cx - bw * 0.55f, cy - bh * 0.55f, bw * 1.1f, bh * 1.1f};
            if (hr.hit(m_touchX, m_touchY)) {
                m_draggingCtrl = i;
            }
        }
        bool isDrag = (m_draggingCtrl == i);
        ColorRGBA fill = isDrag ? ct.pressed : items[i].col;
        if (i == 0) {
            // Render virtual joystick preview matching TouchControllerOverlayView 1:1
            float outerR = bw * 0.5f;
            float innerR = 13.0f * sc;
            float dotOff = 22.0f * sc;
            float dotR   = 2.0f * sc;
            m_gl.drawCircle(cx, cy, outerR, fill, strokePx, withOp(ct.border));
            ColorRGBA dotCol = withOp(ct.label);
            dotCol.a *= 0.45f;
            m_gl.drawCircle(cx, cy - dotOff, dotR, dotCol);
            m_gl.drawCircle(cx, cy + dotOff, dotR, dotCol);
            m_gl.drawCircle(cx - dotOff, cy, dotR, dotCol);
            m_gl.drawCircle(cx + dotOff, cy, dotR, dotCol);
            ColorRGBA knobCol = isDrag ? ct.pressed : withOp(ct.label);
            if (!isDrag) knobCol.a *= 0.85f;
            m_gl.drawCircle(cx, cy, innerR, knobCol, strokePx, withOp(ct.border));
        } else {
            m_gl.drawRoundRect(cx - bw * 0.5f, cy - bh * 0.5f, bw, bh, rad,
                               fill, strokePx, withOp(ct.border));
            m_gl.drawTextCentered(items[i].lbl, cx, cy, items[i].lblScale, withOp(ct.label));
        }
    }
}

void LauncherUI::drawControllerTab(float s, float contentY, float contentH) {
    const auto& th = m_cfg.uiTheme;
    float pad = 16.0f * s;
    float gap = 12.0f * s;
    bool twoCol = (m_w > m_h);

    if (twoCol) {
        float leftW = (float(m_w) - pad * 3.0f) * 0.44f;
        float rightX = pad * 2.0f + leftW;
        float rightW = float(m_w) - rightX - pad;
        float y = contentY + 12.0f * s;

        m_gl.drawText("TOUCH & GAMEPAD", pad, y, 1.3f * s, th.accent);
        y += 20.0f * s;
        toggleRow("c_en", pad, y, leftW, 42.0f * s, "VIRTUAL OVERLAY", m_cfg.controller.enabled, s);
        y += 48.0f * s;

        char scTxt[16];
        std::snprintf(scTxt, sizeof(scTxt), "%.2fx", m_cfg.controller.globalScale);
        sliderRow("c_sc", pad, y, leftW, 52.0f * s, "BUTTON SCALE", m_cfg.controller.globalScale, 0.6f, 1.6f, scTxt, s);
        y += 58.0f * s;

        char opTxt[16];
        std::snprintf(opTxt, sizeof(opTxt), "%d%%", int(std::round(m_cfg.controller.globalOpacity * 100.0f)));
        sliderRow("c_op", pad, y, leftW, 52.0f * s, "OPACITY", m_cfg.controller.globalOpacity, 0.2f, 1.0f, opTxt, s);
        y += 58.0f * s;

        toggleRow("c_hap", pad, y, leftW, 40.0f * s, "HAPTIC FEEDBACK", m_cfg.controller.haptics, s);
        y += 48.0f * s;

        float hw = (leftW - gap) * 0.5f;
        if (chip("dp_cross", {pad, y, hw, 36.0f * s}, "CROSS D-PAD", m_cfg.controller.dpadMode == 0, s)) {
            m_cfg.controller.dpadMode = 0; markDirty();
        }
        if (chip("dp_stick", {pad + hw + gap, y, hw, 36.0f * s}, "FLOAT STICK", m_cfg.controller.dpadMode == 1, s)) {
            m_cfg.controller.dpadMode = 1; markDirty();
        }
        y += 44.0f * s;

        if (button("c_reset", {pad, y, leftW, 40.0f * s}, "RESET DEFAULT LAYOUT", false, s)) {
            m_cfg.resetControllerLayout();
            markDirty();
            setStatusBanner("CONTROLLER LAYOUT RESET", false);
        }

        drawControllerPreview({rightX, contentY + 14.0f * s, rightW, contentH - 28.0f * s}, true, s);
    } else {
        float cw = float(m_w) - pad * 2.0f;
        drawControllerPreview({pad, contentY + 10.0f * s, cw, 220.0f * s}, true, s);
        float y = contentY + 240.0f * s;
        toggleRow("c_en", pad, y, cw, 42.0f * s, "VIRTUAL OVERLAY", m_cfg.controller.enabled, s);
        y += 50.0f * s;
        char scTxt[16];
        std::snprintf(scTxt, sizeof(scTxt), "%.2fx", m_cfg.controller.globalScale);
        sliderRow("c_sc", pad, y, cw, 52.0f * s, "BUTTON SCALE", m_cfg.controller.globalScale, 0.6f, 1.6f, scTxt, s);
        y += 60.0f * s;
        char opTxt[16];
        std::snprintf(opTxt, sizeof(opTxt), "%d%%", int(std::round(m_cfg.controller.globalOpacity * 100.0f)));
        sliderRow("c_op", pad, y, cw, 52.0f * s, "OPACITY", m_cfg.controller.globalOpacity, 0.2f, 1.0f, opTxt, s);
        y += 60.0f * s;
        toggleRow("c_hap", pad, y, cw, 42.0f * s, "HAPTIC FEEDBACK", m_cfg.controller.haptics, s);
        y += 52.0f * s;
        if (button("c_reset", {pad, y, cw, 42.0f * s}, "RESET DEFAULT LAYOUT", false, s)) {
            m_cfg.resetControllerLayout();
            markDirty();
        }
    }
}

ColorRGBA& LauncherUI::activeUiColor() {
    switch (m_uiColorSlot) {
        case 0: return m_cfg.uiTheme.bg;
        case 1: return m_cfg.uiTheme.surface;
        case 2: return m_cfg.uiTheme.accent;
        case 3: return m_cfg.uiTheme.text;
        default: return m_cfg.uiTheme.border;
    }
}

ColorRGBA& LauncherUI::activeCtrlColor() {
    switch (m_ctrlColorSlot) {
        case 0: return m_cfg.ctrlTheme.dpad;
        case 1: return m_cfg.ctrlTheme.btnA;
        case 2: return m_cfg.ctrlTheme.btnB;
        case 3: return m_cfg.ctrlTheme.triggerLR;
        case 4: return m_cfg.ctrlTheme.startSel;
        case 5: return m_cfg.ctrlTheme.pressed;
        case 6: return m_cfg.ctrlTheme.border;
        default: return m_cfg.ctrlTheme.label;
    }
}

void LauncherUI::drawColorEditor(const std::string& prefix, float x, float y, float w,
                                 ColorRGBA& target, float s) {
    char hexBuf[16];
    std::snprintf(hexBuf, sizeof(hexBuf), "#%06X", target.toHexRGB());
    m_gl.drawRoundRect(x, y, w, 34.0f * s, 8.0f * s, target, 1.5f * s, m_cfg.uiTheme.border);
    m_gl.drawTextCentered(hexBuf, x + w * 0.5f, y + 17.0f * s, 1.4f * s,
                          (target.r * 0.3f + target.g * 0.59f + target.b * 0.11f > 0.55f)
                          ? ColorRGBA::fromHexRGB(0x0D0F0E) : ColorRGBA::fromHexRGB(0xF5F7F6));
    y += 42.0f * s;

    char rTxt[12], gTxt[12], bTxt[12];
    std::snprintf(rTxt, sizeof(rTxt), "%d", int(std::round(target.r * 255.0f)));
    std::snprintf(gTxt, sizeof(gTxt), "%d", int(std::round(target.g * 255.0f)));
    std::snprintf(bTxt, sizeof(bTxt), "%d", int(std::round(target.b * 255.0f)));

    sliderRow(prefix + "_r", x, y, w, 50.0f * s, "RED", target.r, 0.0f, 1.0f, rTxt, s);
    y += 56.0f * s;
    sliderRow(prefix + "_g", x, y, w, 50.0f * s, "GREEN", target.g, 0.0f, 1.0f, gTxt, s);
    y += 56.0f * s;
    sliderRow(prefix + "_b", x, y, w, 50.0f * s, "BLUE", target.b, 0.0f, 1.0f, bTxt, s);
}

void LauncherUI::drawThemeTab(float s, float contentY, float /*contentH*/) {
    const auto& th = m_cfg.uiTheme;
    float pad = 16.0f * s;
    float gap = 8.0f * s;
    float cw = float(m_w) - pad * 2.0f;
    float y = contentY + 12.0f * s;

    m_gl.drawText("CUSTOM LAUNCHER THEME PRESETS", pad, y, 1.3f * s, th.accent);
    y += 20.0f * s;

    const char* presets[5] = {"PICORI", "OBSIDIAN", "SLATE", "CRIMSON", "GB CLASSIC"};
    float pw = (cw - gap * 4.0f) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        if (chip("tp", {pad + i * (pw + gap), y, pw, 38.0f * s}, presets[i], false, s)) {
            m_cfg.applyUiPreset(i);
            markDirty();
        }
    }
    y += 48.0f * s;

    const char* slots[5] = {"BACKGROUND", "SURFACE", "ACCENT", "TEXT", "BORDER"};
    for (int i = 0; i < 5; ++i) {
        if (chip("ts", {pad + i * (pw + gap), y, pw, 34.0f * s}, slots[i], m_uiColorSlot == i, s)) {
            m_uiColorSlot = i;
        }
    }
    y += 44.0f * s;

    bool twoCol = (m_w > m_h);
    float leftW = twoCol ? (cw - gap) * 0.52f : cw;
    drawColorEditor("ui_col", pad, y, leftW, activeUiColor(), s);

    float sx = twoCol ? (pad + leftW + gap) : pad;
    float sy = twoCol ? y : (y + 216.0f * s);
    float sw = twoCol ? (cw - leftW - gap) : cw;

    char radTxt[16], bwTxt[16];
    std::snprintf(radTxt, sizeof(radTxt), "%.0f px", m_cfg.uiTheme.cornerRadius);
    std::snprintf(bwTxt, sizeof(bwTxt), "%.1f px", m_cfg.uiTheme.borderWidth);
    sliderRow("ui_rad", sx, sy, sw, 52.0f * s, "CORNER RADIUS", m_cfg.uiTheme.cornerRadius, 0.0f, 22.0f, radTxt, s);
    sliderRow("ui_bw", sx, sy + 60.0f * s, sw, 52.0f * s, "BORDER WIDTH", m_cfg.uiTheme.borderWidth, 0.0f, 4.0f, bwTxt, s);
}

void LauncherUI::drawCtrlThemeTab(float s, float contentY, float contentH) {
    const auto& th = m_cfg.uiTheme;
    float pad = 16.0f * s;
    float gap = 8.0f * s;
    float cw = float(m_w) - pad * 2.0f;
    float y = contentY + 12.0f * s;

    m_gl.drawText("CUSTOM CONTROLLER THEME", pad, y, 1.3f * s, th.accent);
    y += 20.0f * s;

    const char* presets[5] = {"MATTE", "PICORI", "GHOST", "RETRO DMG", "CONTRAST"};
    float pw = (cw - gap * 4.0f) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        if (chip("cp", {pad + i * (pw + gap), y, pw, 36.0f * s}, presets[i], false, s)) {
            m_cfg.applyControllerPreset(i);
            markDirty();
        }
    }
    y += 44.0f * s;

    const char* slots[8] = {"DPAD", "A BTN", "B BTN", "L/R", "STA/SEL", "PRESSED", "BORDER", "LABEL"};
    float sw8 = (cw - gap * 3.0f) / 4.0f;
    for (int i = 0; i < 8; ++i) {
        int col = i % 4;
        int row = i / 4;
        if (chip("cs", {pad + col * (sw8 + gap), y + row * 34.0f * s, sw8, 29.0f * s},
                 slots[i], m_ctrlColorSlot == i, s)) {
            m_ctrlColorSlot = i;
        }
    }
    y += 74.0f * s;

    bool twoCol = (m_w > m_h);
    if (twoCol) {
        float leftW = (cw - gap) * 0.48f;
        drawColorEditor("ct_col", pad, y, leftW, activeCtrlColor(), s);

        float rx = pad + leftW + gap;
        float rw = cw - leftW - gap;
        float shapeW = (rw - gap * 2.0f) / 3.0f;
        if (chip("sh_c", {rx, y, shapeW, 30.0f * s}, "CIRCLE", m_cfg.ctrlTheme.shapeStyle == 0, s)) {
            m_cfg.ctrlTheme.shapeStyle = 0; markDirty();
        }
        if (chip("sh_r", {rx + shapeW + gap, y, shapeW, 30.0f * s}, "ROUNDED", m_cfg.ctrlTheme.shapeStyle == 1, s)) {
            m_cfg.ctrlTheme.shapeStyle = 1; markDirty();
        }
        if (chip("sh_s", {rx + (shapeW + gap) * 2.0f, y, shapeW, 30.0f * s}, "SQUARE", m_cfg.ctrlTheme.shapeStyle == 2, s)) {
            m_cfg.ctrlTheme.shapeStyle = 2; markDirty();
        }

        float prevH = std::max(100.0f * s, (contentY + contentH - 12.0f * s) - (y + 38.0f * s));
        drawControllerPreview({rx, y + 38.0f * s, rw, prevH}, false, s);
    } else {
        drawControllerPreview({pad, y, cw, 160.0f * s}, false, s);
        y += 170.0f * s;
        float shapeW = (cw - gap * 2.0f) / 3.0f;
        if (chip("sh_c", {pad, y, shapeW, 32.0f * s}, "CIRCLE", m_cfg.ctrlTheme.shapeStyle == 0, s)) {
            m_cfg.ctrlTheme.shapeStyle = 0; markDirty();
        }
        if (chip("sh_r", {pad + shapeW + gap, y, shapeW, 32.0f * s}, "ROUNDED", m_cfg.ctrlTheme.shapeStyle == 1, s)) {
            m_cfg.ctrlTheme.shapeStyle = 1; markDirty();
        }
        if (chip("sh_s", {pad + (shapeW + gap) * 2.0f, y, shapeW, 32.0f * s}, "SQUARE", m_cfg.ctrlTheme.shapeStyle == 2, s)) {
            m_cfg.ctrlTheme.shapeStyle = 2; markDirty();
        }
        drawColorEditor("ct_col", pad, y + 40.0f * s, cw, activeCtrlColor(), s);
    }
}

void LauncherUI::drawCheatsTab(float s, float contentY, float /*contentH*/) {
    const auto& th = m_cfg.uiTheme;
    float pad = 16.0f * s;
    float colGap = 14.0f * s;
    bool twoCol = (m_w > m_h);
    float colW = twoCol ? (float(m_w) - pad * 2.0f - colGap) * 0.5f : (float(m_w) - pad * 2.0f);
    float xL = pad;
    float xR = twoCol ? (pad + colW + colGap) : pad;
    float y = contentY + 14.0f * s;
    float rowH = 44.0f * s;
    float gap = 10.0f * s;

    m_gl.drawText("NATIVE CHEATS (MINISH CAP)", xL, y, 1.3f * s, th.accent);
    y += 22.0f * s;

    toggleRow("ch_hp",  xL, y, colW, rowH, "INFINITE HEALTH",   m_cfg.cheats.infHealth, s);
    y += rowH + gap;
    toggleRow("ch_rup", xL, y, colW, rowH, "MAX RUPEES (999)",  m_cfg.cheats.maxRupees, s);
    y += rowH + gap;
    toggleRow("ch_bmb", xL, y, colW, rowH, "INFINITE BOMBS",    m_cfg.cheats.infBombs, s);

    float ry = twoCol ? (contentY + 36.0f * s) : (y + rowH + gap);
    toggleRow("ch_arr", xR, ry, colW, rowH, "INFINITE ARROWS",  m_cfg.cheats.infArrows, s);
    ry += rowH + gap;
    toggleRow("ch_inv", xR, ry, colW, rowH, "INVINCIBLE",       m_cfg.cheats.invincible, s);
    ry += rowH + gap;
    toggleRow("ch_spd", xR, ry, colW, rowH, "SPEED BOOST (X2)", m_cfg.cheats.speedBoost, s);

    float btnY = std::max(y, ry) + rowH + 14.0f * s;
    if (button("ch_off", {pad, btnY, float(m_w) - pad * 2.0f, 40.0f * s}, "TURN ALL CHEATS OFF", false, s)) {
        m_cfg.cheats = CheatConfig{};
        markDirty();
        setStatusBanner("ALL CHEATS DISABLED", false);
    }
}

LauncherAction LauncherUI::render() {
    float s = uiScale();
    m_gl.beginFrame(m_w, m_h, m_cfg.uiTheme.bg);

    drawTopBar(s);
    drawTabBar(s);

    float contentY = 54.0f * s;
    float contentH = float(m_h) - contentY - 48.0f * s;

    switch (m_tab) {
        case LauncherTab::Home:       drawHomeTab(s, contentY, contentH); break;
        case LauncherTab::Settings:   drawSettingsTab(s, contentY, contentH); break;
        case LauncherTab::Controller: drawControllerTab(s, contentY, contentH); break;
        case LauncherTab::Theme:      drawThemeTab(s, contentY, contentH); break;
        case LauncherTab::CtrlTheme:  drawCtrlThemeTab(s, contentY, contentH); break;
        case LauncherTab::Cheats:     drawCheatsTab(s, contentY, contentH); break;
    }

    m_touchJustDown = false;
    m_touchJustUp = false;
    return m_pendingAction;
}
