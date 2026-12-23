#pragma once
#include <string>
#include <vector>
#include "gba_rom_info.hpp"
#include "gl_renderer.hpp"
#include "launcher_config.hpp"

enum class LauncherTab {
    Home = 0,
    Settings = 1,
    Controller = 2,
    Theme = 3,
    CtrlTheme = 4,
    Cheats = 5
};

enum class LauncherAction {
    None = 0,
    PickRom = 1,
    RunNative = 2,
    SaveConfig = 3,
    Vibrate = 4
};

class LauncherUI {
public:
    bool init(const std::string& configPath, const std::string& defaultRomPath);
    void shutdown();

    void onResize(int width, int height);
    void onTouch(int action, float x, float y); // 0=DOWN, 1=UP, 2=MOVE
    void onRomUpdated(const std::string& romPath);
    void setStatusBanner(const std::string& msg, bool isError = false);

    LauncherAction render();
    void consumeAction();

    const LauncherConfig& config() const { return m_cfg; }
    const GbaRomInfo& romInfo() const { return m_rom; }

private:
    struct Rect {
        float x, y, w, h;
        bool hit(float px, float py) const {
            return px >= x && px <= x + w && py >= y && py <= y + h;
        }
    };

    float uiScale() const;
    void drawTopBar(float s);
    void drawTabBar(float s);
    void drawHomeTab(float s, float contentY, float contentH);
    void drawSettingsTab(float s, float contentY, float contentH);
    void drawControllerTab(float s, float contentY, float contentH);
    void drawThemeTab(float s, float contentY, float contentH);
    void drawCtrlThemeTab(float s, float contentY, float contentH);
    void drawCheatsTab(float s, float contentY, float contentH);

    // Reusable UI widgets (immediate-mode, zero dynamic allocations per frame)
    bool button(const std::string& id, const Rect& r, const std::string& label,
                bool primary, float s, float radiusOverride = -1.0f);
    bool chip(const std::string& id, const Rect& r, const std::string& label,
              bool selected, float s);
    bool toggleRow(const std::string& id, float x, float y, float w, float h,
                   const std::string& label, bool& value, float s);
    bool sliderRow(const std::string& id, float x, float y, float w, float h,
                   const std::string& label, float& value, float minV, float maxV,
                   const std::string& valueText, float s);
    void drawControllerPreview(const Rect& box, bool draggable, float s);
    void drawColorEditor(const std::string& prefix, float x, float y, float w,
                         ColorRGBA& target, float s);
    ColorRGBA& activeUiColor();
    ColorRGBA& activeCtrlColor();

    void queueAction(LauncherAction act);
    void markDirty();

    GLRenderer m_gl;
    LauncherConfig m_cfg;
    GbaRomInfo m_rom;
    std::string m_configPath;
    std::string m_statusMsg;
    bool m_statusErr = false;

    LauncherTab m_tab = LauncherTab::Home;
    LauncherAction m_pendingAction = LauncherAction::None;
    bool m_configDirty = false;
    int m_uiColorSlot = 0;   // 0=BG, 1=Surface, 2=Accent, 3=Text, 4=Border
    int m_ctrlColorSlot = 0; // 0=DPad, 1=A, 2=B, 3=LR, 4=SS, 5=Pressed, 6=Border, 7=Label
    int m_draggingCtrl = -1; // -1 none, 0..6 button index
    std::string m_activeSliderId;

    int m_w = 1640;
    int m_h = 720;
    float m_scrollY = 0.0f;
    float m_touchX = 0.0f;
    float m_touchY = 0.0f;
    float m_lastTouchY = 0.0f;
    bool m_touchDown = false;
    bool m_touchJustDown = false;
    bool m_touchJustUp = false;
    bool m_layoutEditMode = false;
    Rect m_previewBox = {0, 0, 1, 1};
};
