#include "launcher_config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

static float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

uint32_t ColorRGBA::toHexRGB() const {
    uint32_t ri = static_cast<uint32_t>(std::round(clampf(r, 0.0f, 1.0f) * 255.0f));
    uint32_t gi = static_cast<uint32_t>(std::round(clampf(g, 0.0f, 1.0f) * 255.0f));
    uint32_t bi = static_cast<uint32_t>(std::round(clampf(b, 0.0f, 1.0f) * 255.0f));
    return (ri << 16) | (gi << 8) | bi;
}

ColorRGBA ColorRGBA::fromHexRGB(uint32_t hex, float alpha) {
    ColorRGBA c;
    c.r = static_cast<float>((hex >> 16) & 0xFF) / 255.0f;
    c.g = static_cast<float>((hex >> 8) & 0xFF) / 255.0f;
    c.b = static_cast<float>(hex & 0xFF) / 255.0f;
    c.a = alpha;
    return c;
}

void LauncherConfig::applyUiPreset(int idx) {
    switch (idx) {
        case 0: // Picori Dark
            uiTheme.presetName = "Picori Dark";
            uiTheme.bg       = ColorRGBA::fromHexRGB(0x0E1210);
            uiTheme.surface  = ColorRGBA::fromHexRGB(0x171D1A);
            uiTheme.surface2 = ColorRGBA::fromHexRGB(0x202924);
            uiTheme.accent   = ColorRGBA::fromHexRGB(0x3FBF7F);
            uiTheme.text     = ColorRGBA::fromHexRGB(0xECF2EE);
            uiTheme.textDim  = ColorRGBA::fromHexRGB(0x8FA197);
            uiTheme.border   = ColorRGBA::fromHexRGB(0x2B3731);
            break;
        case 1: // Obsidian
            uiTheme.presetName = "Obsidian";
            uiTheme.bg       = ColorRGBA::fromHexRGB(0x0D0F12);
            uiTheme.surface  = ColorRGBA::fromHexRGB(0x16191F);
            uiTheme.surface2 = ColorRGBA::fromHexRGB(0x20252E);
            uiTheme.accent   = ColorRGBA::fromHexRGB(0xE0A83B);
            uiTheme.text     = ColorRGBA::fromHexRGB(0xF1F3F5);
            uiTheme.textDim  = ColorRGBA::fromHexRGB(0x8D96A3);
            uiTheme.border   = ColorRGBA::fromHexRGB(0x2A313D);
            break;
        case 2: // Slate Blue
            uiTheme.presetName = "Slate Blue";
            uiTheme.bg       = ColorRGBA::fromHexRGB(0x0C131B);
            uiTheme.surface  = ColorRGBA::fromHexRGB(0x131E2A);
            uiTheme.surface2 = ColorRGBA::fromHexRGB(0x1B2B3C);
            uiTheme.accent   = ColorRGBA::fromHexRGB(0x4EA1F3);
            uiTheme.text     = ColorRGBA::fromHexRGB(0xEAF1F8);
            uiTheme.textDim  = ColorRGBA::fromHexRGB(0x8BA0B5);
            uiTheme.border   = ColorRGBA::fromHexRGB(0x26394D);
            break;
        case 3: // Crimson Night
            uiTheme.presetName = "Crimson Night";
            uiTheme.bg       = ColorRGBA::fromHexRGB(0x140E10);
            uiTheme.surface  = ColorRGBA::fromHexRGB(0x1F1619);
            uiTheme.surface2 = ColorRGBA::fromHexRGB(0x2B1F23);
            uiTheme.accent   = ColorRGBA::fromHexRGB(0xDF5B5B);
            uiTheme.text     = ColorRGBA::fromHexRGB(0xF4ECEE);
            uiTheme.textDim  = ColorRGBA::fromHexRGB(0xA68D94);
            uiTheme.border   = ColorRGBA::fromHexRGB(0x3B2A2F);
            break;
        case 4: // GB Classic
            uiTheme.presetName = "GB Classic";
            uiTheme.bg       = ColorRGBA::fromHexRGB(0x1B2418);
            uiTheme.surface  = ColorRGBA::fromHexRGB(0x253220);
            uiTheme.surface2 = ColorRGBA::fromHexRGB(0x30412A);
            uiTheme.accent   = ColorRGBA::fromHexRGB(0x9BBC0F);
            uiTheme.text     = ColorRGBA::fromHexRGB(0xE8F0C8);
            uiTheme.textDim  = ColorRGBA::fromHexRGB(0x96A86E);
            uiTheme.border   = ColorRGBA::fromHexRGB(0x435737);
            break;
        default:
            break;
    }
}

void LauncherConfig::applyControllerPreset(int idx) {
    switch (idx) {
        case 0: // Matte Dark
            ctrlTheme.presetName = "Matte Dark";
            ctrlTheme.dpad      = ColorRGBA::fromHexRGB(0x222926, 0.85f);
            ctrlTheme.btnA      = ColorRGBA::fromHexRGB(0x2F9E68, 0.90f);
            ctrlTheme.btnB      = ColorRGBA::fromHexRGB(0xB84A4A, 0.90f);
            ctrlTheme.triggerLR = ColorRGBA::fromHexRGB(0x27302C, 0.85f);
            ctrlTheme.startSel  = ColorRGBA::fromHexRGB(0x27302C, 0.85f);
            ctrlTheme.pressed   = ColorRGBA::fromHexRGB(0x4EE09A, 0.95f);
            ctrlTheme.border    = ColorRGBA::fromHexRGB(0x5B6E64, 0.80f);
            ctrlTheme.label     = ColorRGBA::fromHexRGB(0xECF2EE, 0.95f);
            break;
        case 1: // Picori Green
            ctrlTheme.presetName = "Picori Green";
            ctrlTheme.dpad      = ColorRGBA::fromHexRGB(0x193326, 0.85f);
            ctrlTheme.btnA      = ColorRGBA::fromHexRGB(0x3FBF7F, 0.92f);
            ctrlTheme.btnB      = ColorRGBA::fromHexRGB(0xD4A843, 0.92f);
            ctrlTheme.triggerLR = ColorRGBA::fromHexRGB(0x1F3E2F, 0.85f);
            ctrlTheme.startSel  = ColorRGBA::fromHexRGB(0x1F3E2F, 0.85f);
            ctrlTheme.pressed   = ColorRGBA::fromHexRGB(0x96F0BE, 0.95f);
            ctrlTheme.border    = ColorRGBA::fromHexRGB(0x63C993, 0.85f);
            ctrlTheme.label     = ColorRGBA::fromHexRGB(0x0E1210, 0.95f);
            break;
        case 2: // Glass Ghost
            ctrlTheme.presetName = "Glass Ghost";
            ctrlTheme.dpad      = ColorRGBA::fromHexRGB(0xFFFFFF, 0.14f);
            ctrlTheme.btnA      = ColorRGBA::fromHexRGB(0xFFFFFF, 0.18f);
            ctrlTheme.btnB      = ColorRGBA::fromHexRGB(0xFFFFFF, 0.18f);
            ctrlTheme.triggerLR = ColorRGBA::fromHexRGB(0xFFFFFF, 0.14f);
            ctrlTheme.startSel  = ColorRGBA::fromHexRGB(0xFFFFFF, 0.14f);
            ctrlTheme.pressed   = ColorRGBA::fromHexRGB(0x3FBF7F, 0.45f);
            ctrlTheme.border    = ColorRGBA::fromHexRGB(0xFFFFFF, 0.45f);
            ctrlTheme.label     = ColorRGBA::fromHexRGB(0xFFFFFF, 0.88f);
            break;
        case 3: // Retro DMG
            ctrlTheme.presetName = "Retro DMG";
            ctrlTheme.dpad      = ColorRGBA::fromHexRGB(0x343438, 0.92f);
            ctrlTheme.btnA      = ColorRGBA::fromHexRGB(0x8C2348, 0.92f);
            ctrlTheme.btnB      = ColorRGBA::fromHexRGB(0x8C2348, 0.92f);
            ctrlTheme.triggerLR = ColorRGBA::fromHexRGB(0x6E6F73, 0.88f);
            ctrlTheme.startSel  = ColorRGBA::fromHexRGB(0x525256, 0.90f);
            ctrlTheme.pressed   = ColorRGBA::fromHexRGB(0xB83260, 0.95f);
            ctrlTheme.border    = ColorRGBA::fromHexRGB(0xA6A7AC, 0.85f);
            ctrlTheme.label     = ColorRGBA::fromHexRGB(0xEFEFF2, 0.95f);
            break;
        case 4: // High Contrast
            ctrlTheme.presetName = "High Contrast";
            ctrlTheme.dpad      = ColorRGBA::fromHexRGB(0x101010, 0.95f);
            ctrlTheme.btnA      = ColorRGBA::fromHexRGB(0xF5F5F5, 0.95f);
            ctrlTheme.btnB      = ColorRGBA::fromHexRGB(0xF5F5F5, 0.95f);
            ctrlTheme.triggerLR = ColorRGBA::fromHexRGB(0x101010, 0.95f);
            ctrlTheme.startSel  = ColorRGBA::fromHexRGB(0x101010, 0.95f);
            ctrlTheme.pressed   = ColorRGBA::fromHexRGB(0xFFD54F, 0.98f);
            ctrlTheme.border    = ColorRGBA::fromHexRGB(0xFFFFFF, 0.95f);
            ctrlTheme.label     = ColorRGBA::fromHexRGB(0x101010, 0.95f);
            break;
        default:
            break;
    }
}

void LauncherConfig::resetControllerLayout() {
    controller.dpad      = {0.12f, 0.68f};
    controller.btnA      = {0.90f, 0.60f};
    controller.btnB      = {0.80f, 0.76f};
    controller.btnL      = {0.09f, 0.14f};
    controller.btnR      = {0.91f, 0.14f};
    controller.btnSelect = {0.42f, 0.88f};
    controller.btnStart  = {0.58f, 0.88f};
    controller.globalScale   = 1.0f;
    controller.globalOpacity = 0.82f;
}

static std::string colorToStr(const ColorRGBA& c) {
    uint32_t ai = static_cast<uint32_t>(std::round(clampf(c.a, 0.0f, 1.0f) * 255.0f));
    char buf[32];
    std::snprintf(buf, sizeof(buf), "#%02X%06X", ai, c.toHexRGB());
    return std::string(buf);
}

static ColorRGBA strToColor(const std::string& s, float fallbackAlpha = 1.0f) {
    if (s.empty()) return ColorRGBA::fromHexRGB(0x000000, fallbackAlpha);
    std::string p = (s[0] == '#') ? s.substr(1) : s;
    uint32_t hex = 0;
    std::sscanf(p.c_str(), "%x", &hex);
    if (p.size() == 8) {
        float a = static_cast<float>((hex >> 24) & 0xFF) / 255.0f;
        return ColorRGBA::fromHexRGB(hex & 0x00FFFFFFu, a);
    }
    return ColorRGBA::fromHexRGB(hex & 0x00FFFFFFu, fallbackAlpha);
}

std::string LauncherConfig::serialize() const {
    std::ostringstream os;
    os << "rom_path=" << romPath << "\n";
    os << "renderer_mode=" << settings.rendererMode << "\n";
    os << "aspect_mode=" << settings.aspectMode << "\n";
    os << "texture_filter=" << settings.textureFilter << "\n";
    os << "res_scale=" << settings.resScale << "\n";
    os << "show_fps=" << (settings.showFps ? 1 : 0) << "\n";
    os << "vsync=" << (settings.vsync ? 1 : 0) << "\n";
    os << "audio_enabled=" << (settings.audioEnabled ? 1 : 0) << "\n";
    os << "audio_volume=" << settings.audioVolume << "\n";
    os << "low_ram_mode=" << (settings.lowRamMode ? 1 : 0) << "\n";
    os << "cheat_inf_hp=" << (cheats.infHealth ? 1 : 0) << "\n";
    os << "cheat_max_rupees=" << (cheats.maxRupees ? 1 : 0) << "\n";
    os << "cheat_inf_bombs=" << (cheats.infBombs ? 1 : 0) << "\n";
    os << "cheat_inf_arrows=" << (cheats.infArrows ? 1 : 0) << "\n";
    os << "cheat_invincible=" << (cheats.invincible ? 1 : 0) << "\n";
    os << "cheat_speed=" << (cheats.speedBoost ? 1 : 0) << "\n";

    os << "ctrl_enabled=" << (controller.enabled ? 1 : 0) << "\n";
    os << "ctrl_haptics=" << (controller.haptics ? 1 : 0) << "\n";
    os << "ctrl_haptic_ms=" << controller.hapticStrength << "\n";
    os << "ctrl_dpad_mode=" << controller.dpadMode << "\n";
    os << "ctrl_scale=" << controller.globalScale << "\n";
    os << "ctrl_opacity=" << controller.globalOpacity << "\n";
    os << "ctrl_dpad_x=" << controller.dpad.x << "\n";
    os << "ctrl_dpad_y=" << controller.dpad.y << "\n";
    os << "ctrl_a_x=" << controller.btnA.x << "\n";
    os << "ctrl_a_y=" << controller.btnA.y << "\n";
    os << "ctrl_b_x=" << controller.btnB.x << "\n";
    os << "ctrl_b_y=" << controller.btnB.y << "\n";
    os << "ctrl_l_x=" << controller.btnL.x << "\n";
    os << "ctrl_l_y=" << controller.btnL.y << "\n";
    os << "ctrl_r_x=" << controller.btnR.x << "\n";
    os << "ctrl_r_y=" << controller.btnR.y << "\n";
    os << "ctrl_sel_x=" << controller.btnSelect.x << "\n";
    os << "ctrl_sel_y=" << controller.btnSelect.y << "\n";
    os << "ctrl_sta_x=" << controller.btnStart.x << "\n";
    os << "ctrl_sta_y=" << controller.btnStart.y << "\n";

    os << "ui_preset=" << uiTheme.presetName << "\n";
    os << "ui_bg=" << colorToStr(uiTheme.bg) << "\n";
    os << "ui_surface=" << colorToStr(uiTheme.surface) << "\n";
    os << "ui_surface2=" << colorToStr(uiTheme.surface2) << "\n";
    os << "ui_accent=" << colorToStr(uiTheme.accent) << "\n";
    os << "ui_text=" << colorToStr(uiTheme.text) << "\n";
    os << "ui_text_dim=" << colorToStr(uiTheme.textDim) << "\n";
    os << "ui_border=" << colorToStr(uiTheme.border) << "\n";
    os << "ui_radius=" << uiTheme.cornerRadius << "\n";
    os << "ui_border_w=" << uiTheme.borderWidth << "\n";

    os << "ct_preset=" << ctrlTheme.presetName << "\n";
    os << "ct_dpad=" << colorToStr(ctrlTheme.dpad) << "\n";
    os << "ct_a=" << colorToStr(ctrlTheme.btnA) << "\n";
    os << "ct_b=" << colorToStr(ctrlTheme.btnB) << "\n";
    os << "ct_lr=" << colorToStr(ctrlTheme.triggerLR) << "\n";
    os << "ct_ss=" << colorToStr(ctrlTheme.startSel) << "\n";
    os << "ct_pressed=" << colorToStr(ctrlTheme.pressed) << "\n";
    os << "ct_border=" << colorToStr(ctrlTheme.border) << "\n";
    os << "ct_label=" << colorToStr(ctrlTheme.label) << "\n";
    os << "ct_shape=" << ctrlTheme.shapeStyle << "\n";
    os << "ct_stroke=" << ctrlTheme.strokeWidth << "\n";
    return os.str();
}

bool LauncherConfig::deserialize(const std::string& data) {
    std::istringstream is(data);
    std::string line;
    bool parsedAny = false;
    while (std::getline(is, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        parsedAny = true;

        if (k == "rom_path") romPath = v;
        else if (k == "renderer_mode") settings.rendererMode = std::atoi(v.c_str());
        else if (k == "aspect_mode") settings.aspectMode = std::atoi(v.c_str());
        else if (k == "texture_filter") settings.textureFilter = std::atoi(v.c_str());
        else if (k == "res_scale") settings.resScale = std::max(1, std::min(3, std::atoi(v.c_str())));
        else if (k == "show_fps") settings.showFps = (std::atoi(v.c_str()) != 0);
        else if (k == "vsync") settings.vsync = (std::atoi(v.c_str()) != 0);
        else if (k == "audio_enabled") settings.audioEnabled = (std::atoi(v.c_str()) != 0);
        else if (k == "audio_volume") settings.audioVolume = clampf(std::strtof(v.c_str(), nullptr), 0.0f, 1.0f);
        else if (k == "low_ram_mode") settings.lowRamMode = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_inf_hp") cheats.infHealth = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_max_rupees") cheats.maxRupees = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_inf_bombs") cheats.infBombs = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_inf_arrows") cheats.infArrows = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_invincible") cheats.invincible = (std::atoi(v.c_str()) != 0);
        else if (k == "cheat_speed") cheats.speedBoost = (std::atoi(v.c_str()) != 0);

        else if (k == "ctrl_enabled") controller.enabled = (std::atoi(v.c_str()) != 0);
        else if (k == "ctrl_haptics") controller.haptics = (std::atoi(v.c_str()) != 0);
        else if (k == "ctrl_haptic_ms") controller.hapticStrength = std::max(0, std::min(80, std::atoi(v.c_str())));
        else if (k == "ctrl_dpad_mode") controller.dpadMode = std::atoi(v.c_str());
        else if (k == "ctrl_scale") controller.globalScale = clampf(std::strtof(v.c_str(), nullptr), 0.6f, 1.6f);
        else if (k == "ctrl_opacity") controller.globalOpacity = clampf(std::strtof(v.c_str(), nullptr), 0.2f, 1.0f);
        else if (k == "ctrl_dpad_x") controller.dpad.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_dpad_y") controller.dpad.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_a_x") controller.btnA.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_a_y") controller.btnA.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_b_x") controller.btnB.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_b_y") controller.btnB.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_l_x") controller.btnL.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_l_y") controller.btnL.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_r_x") controller.btnR.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_r_y") controller.btnR.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_sel_x") controller.btnSelect.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_sel_y") controller.btnSelect.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);
        else if (k == "ctrl_sta_x") controller.btnStart.x = clampf(std::strtof(v.c_str(), nullptr), 0.05f, 0.95f);
        else if (k == "ctrl_sta_y") controller.btnStart.y = clampf(std::strtof(v.c_str(), nullptr), 0.08f, 0.95f);

        else if (k == "ui_preset") uiTheme.presetName = v;
        else if (k == "ui_bg") uiTheme.bg = strToColor(v, 1.0f);
        else if (k == "ui_surface") uiTheme.surface = strToColor(v, 1.0f);
        else if (k == "ui_surface2") uiTheme.surface2 = strToColor(v, 1.0f);
        else if (k == "ui_accent") uiTheme.accent = strToColor(v, 1.0f);
        else if (k == "ui_text") uiTheme.text = strToColor(v, 1.0f);
        else if (k == "ui_text_dim") uiTheme.textDim = strToColor(v, 1.0f);
        else if (k == "ui_border") uiTheme.border = strToColor(v, 1.0f);
        else if (k == "ui_radius") uiTheme.cornerRadius = clampf(std::strtof(v.c_str(), nullptr), 0.0f, 22.0f);
        else if (k == "ui_border_w") uiTheme.borderWidth = clampf(std::strtof(v.c_str(), nullptr), 0.0f, 4.0f);

        else if (k == "ct_preset") ctrlTheme.presetName = v;
        else if (k == "ct_dpad") ctrlTheme.dpad = strToColor(v, 0.85f);
        else if (k == "ct_a") ctrlTheme.btnA = strToColor(v, 0.90f);
        else if (k == "ct_b") ctrlTheme.btnB = strToColor(v, 0.90f);
        else if (k == "ct_lr") ctrlTheme.triggerLR = strToColor(v, 0.85f);
        else if (k == "ct_ss") ctrlTheme.startSel = strToColor(v, 0.85f);
        else if (k == "ct_pressed") ctrlTheme.pressed = strToColor(v, 0.95f);
        else if (k == "ct_border") ctrlTheme.border = strToColor(v, 0.80f);
        else if (k == "ct_label") ctrlTheme.label = strToColor(v, 0.95f);
        else if (k == "ct_shape") ctrlTheme.shapeStyle = std::max(0, std::min(2, std::atoi(v.c_str())));
        else if (k == "ct_stroke") ctrlTheme.strokeWidth = clampf(std::strtof(v.c_str(), nullptr), 0.5f, 5.0f);
    }
    return parsedAny;
}

bool LauncherConfig::saveToFile(const std::string& path) const {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    std::string s = serialize();
    ofs.write(s.data(), static_cast<std::streamsize>(s.size()));
    return ofs.good();
}

bool LauncherConfig::loadFromFile(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return deserialize(oss.str());
}
