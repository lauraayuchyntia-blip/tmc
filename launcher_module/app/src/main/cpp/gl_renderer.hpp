#pragma once
#include <string>
#include <GLES3/gl3.h>
#include "launcher_config.hpp"

class GLRenderer {
public:
    bool init();
    void shutdown();
    void beginFrame(int width, int height, const ColorRGBA& clearColor);

    void drawRoundRect(float x, float y, float w, float h, float radius,
                       const ColorRGBA& fill,
                       float borderWidth = 0.0f,
                       const ColorRGBA& borderColor = ColorRGBA{0, 0, 0, 0});
    void drawCircle(float cx, float cy, float r,
                    const ColorRGBA& fill,
                    float borderWidth = 0.0f,
                    const ColorRGBA& borderColor = ColorRGBA{0, 0, 0, 0});
    void drawText(const std::string& text, float x, float y, float scale, const ColorRGBA& color);
    void drawTextCentered(const std::string& text, float cx, float cy, float scale, const ColorRGBA& color);
    float measureTextWidth(const std::string& text, float scale) const;

    int width() const { return m_w; }
    int height() const { return m_h; }

private:
    GLuint compileShader(GLenum type, const char* src);
    GLuint linkProgram(const char* vs, const char* fs);
    void createFontAtlas();

    int m_w = 1280;
    int m_h = 720;

    GLuint m_rectProg = 0;
    GLuint m_textProg = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_fontTex = 0;

    // Rect uniforms
    GLint u_rRes = -1;
    GLint u_rRect = -1;
    GLint u_rRadius = -1;
    GLint u_rBorderW = -1;
    GLint u_rFill = -1;
    GLint u_rBorderCol = -1;

    // Text uniforms
    GLint u_tRes = -1;
    GLint u_tColor = -1;
    GLint u_tTex = -1;
};
