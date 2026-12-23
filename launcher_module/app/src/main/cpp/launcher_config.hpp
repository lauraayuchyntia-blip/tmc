#pragma once
#include <cstdint>
#include <string>

struct ColorRGBA {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;

    uint32_t toHexRGB() const;
    static ColorRGBA fromHexRGB(uint32_t hex, float alpha = 1.0f);
};

struct UiTheme {
    std::string presetName = "Picori Dark";
    ColorRGBA bg       = ColorRGBA::fromHexRGB(0x0E1210);
    ColorRGBA surface  = ColorRGBA::fromHexRGB(0x171D1A);
    ColorRGBA surface2 = ColorRGBA::fromHexRGB(0x202924);
    ColorRGBA accent   = ColorRGBA::fromHexRGB(0x3FBF7F);
    ColorRGBA text     = ColorRGBA::fromHexRGB(0xECF2EE);
    ColorRGBA textDim  = ColorRGBA::fromHexRGB(0x8FA197);
    ColorRGBA border   = ColorRGBA::fromHexRGB(0x2B3731);
    float cornerRadius = 10.0f;
    float borderWidth  = 1.5f;
};

struct ControllerTheme {
    std::string presetName = "Matte Dark";
    ColorRGBA dpad       = ColorRGBA::fromHexRGB(0x222926, 0.85f);
    ColorRGBA btnA       = ColorRGBA::fromHexRGB(0x2F9E68, 0.90f);
    ColorRGBA btnB       = ColorRGBA::fromHexRGB(0xB84A4A, 0.90f);
    ColorRGBA triggerLR  = ColorRGBA::fromHexRGB(0x27302C, 0.85f);
    ColorRGBA startSel   = ColorRGBA::fromHexRGB(0x27302C, 0.85f);
    ColorRGBA pressed    = ColorRGBA::fromHexRGB(0x4EE09A, 0.95f);
    ColorRGBA border     = ColorRGBA::fromHexRGB(0x5B6E64, 0.80f);
    ColorRGBA label      = ColorRGBA::fromHexRGB(0xECF2EE, 0.95f);
    int shapeStyle       = 0; // 0 = Circle, 1 = Rounded, 2 = Square
    float strokeWidth    = 2.0f;
};

struct ButtonPos {
    float x = 0.5f; // normalized [0..1]
    float y = 0.5f;
};

struct ControllerConfig {
    bool enabled         = true;
    bool haptics         = true;
    int hapticStrength   = 25; // ms
    int dpadMode         = 0;  // 0 = Cross D-Pad, 1 = Floating Stick
    float globalScale    = 1.0f;
    float globalOpacity  = 0.82f;
    ButtonPos dpad       = {0.13f, 0.72f};
    ButtonPos btnA       = {0.88f, 0.66f};
    ButtonPos btnB       = {0.79f, 0.78f};
    ButtonPos btnL       = {0.10f, 0.16f};
    ButtonPos btnR       = {0.90f, 0.16f};
    ButtonPos btnSelect  = {0.43f, 0.88f};
    ButtonPos btnStart   = {0.57f, 0.88f};
};

struct GameSettings {
    int rendererMode     = 0; // 0 = GPU OpenGL ES 3.0, 1 = Software PPU
    int aspectMode       = 1; // 0 = 3:2 Original (240x160), 1 = Widescreen (384x160), 2 = Fill
    int textureFilter    = 0; // 0 = Nearest, 1 = Bilinear
    int resScale         = 2; // 1..3
    bool showFps         = true;
    bool vsync           = true;
    bool audioEnabled    = true;
    float audioVolume    = 0.85f;
    bool lowRamMode      = true; // Infinix Hot 9 Play 4GB friendly default
};

struct LauncherConfig {
    std::string romPath;
    GameSettings settings;
    ControllerConfig controller;
    UiTheme uiTheme;
    ControllerTheme ctrlTheme;

    void applyUiPreset(int idx);
    void applyControllerPreset(int idx);
    void resetControllerLayout();
    std::string serialize() const;
    bool deserialize(const std::string& data);
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);
};
