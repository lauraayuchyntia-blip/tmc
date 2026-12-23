#include "gl_renderer.hpp"
#include "font_5x7.hpp"

#include <android/log.h>
#include <algorithm>
#include <vector>

#define LOG_TAG "PicoriGL"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {
const char* kRectVS = R"(#version 300 es
precision highp float;
layout(location = 0) in vec2 aPos;
uniform vec2 uRes;
uniform vec4 uRect; // x, y, w, h
out vec2 vLocalPos;
void main() {
    vec2 px = uRect.xy + aPos * uRect.zw;
    vLocalPos = aPos * uRect.zw;
    vec2 ndc = (px / uRes) * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
}
)";

const char* kRectFS = R"(#version 300 es
precision highp float;
in vec2 vLocalPos;
uniform vec4 uRect;
uniform float uRadius;
uniform float uBorderW;
uniform vec4 uFill;
uniform vec4 uBorderCol;
out vec4 fragColor;

float sdRoundBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    vec2 halfSize = uRect.zw * 0.5;
    float r = clamp(uRadius, 0.0, min(halfSize.x, halfSize.y));
    float d = sdRoundBox(vLocalPos - halfSize, halfSize, r);
    float aa = max(fwidth(d), 0.75);
    float outerAlpha = 1.0 - smoothstep(-aa, aa, d);
    if (outerAlpha <= 0.002) discard;

    vec4 col = uFill;
    if (uBorderW > 0.01) {
        float innerMask = 1.0 - smoothstep(-aa, aa, d + uBorderW);
        col = mix(uBorderCol, uFill, innerMask);
    }
    fragColor = vec4(col.rgb, col.a * outerAlpha);
}
)";

const char* kTextVS = R"(#version 300 es
precision highp float;
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;
uniform vec2 uRes;
out vec2 vUv;
void main() {
    vUv = aUv;
    vec2 ndc = (aPos / uRes) * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
}
)";

const char* kTextFS = R"(#version 300 es
precision mediump float;
in vec2 vUv;
uniform sampler2D uTex;
uniform vec4 uColor;
out vec4 fragColor;
void main() {
    float a = texture(uTex, vUv).r;
    if (a < 0.1) discard;
    fragColor = vec4(uColor.rgb, uColor.a * a);
}
)";

static constexpr int kAtlasCols = 16;
static constexpr int kAtlasRows = 6;
static constexpr int kCellW = 8;
static constexpr int kCellH = 8;
static constexpr int kAtlasW = kAtlasCols * kCellW;
static constexpr int kAtlasH = kAtlasRows * kCellH;
} // namespace

GLuint GLRenderer::compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        LOGE("Shader compile error: %s", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint GLRenderer::linkProgram(const char* vs, const char* fs) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    if (!v || !f) {
        if (v) glDeleteShader(v);
        if (f) glDeleteShader(f);
        return 0;
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(v);
    glDeleteShader(f);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        LOGE("Program link error: %s", log);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

void GLRenderer::createFontAtlas() {
    std::vector<uint8_t> pixels(kAtlasW * kAtlasH, 0);
    for (int idx = 0; idx < 95; ++idx) {
        int col = idx % kAtlasCols;
        int row = idx / kAtlasCols;
        int ox = col * kCellW;
        int oy = row * kCellH;
        for (int y = 0; y < kFontGlyphH; ++y) {
            uint8_t bits = kFont5x7[idx][y];
            for (int x = 0; x < kFontGlyphW; ++x) {
                if ((bits >> (4 - x)) & 1) {
                    pixels[(oy + y) * kAtlasW + (ox + x)] = 255;
                }
            }
        }
    }
    glGenTextures(1, &m_fontTex);
    glBindTexture(GL_TEXTURE_2D, m_fontTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlasW, kAtlasH, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

bool GLRenderer::init() {
    shutdown();
    m_rectProg = linkProgram(kRectVS, kRectFS);
    m_textProg = linkProgram(kTextVS, kTextFS);
    if (!m_rectProg || !m_textProg) return false;

    u_rRes = glGetUniformLocation(m_rectProg, "uRes");
    u_rRect = glGetUniformLocation(m_rectProg, "uRect");
    u_rRadius = glGetUniformLocation(m_rectProg, "uRadius");
    u_rBorderW = glGetUniformLocation(m_rectProg, "uBorderW");
    u_rFill = glGetUniformLocation(m_rectProg, "uFill");
    u_rBorderCol = glGetUniformLocation(m_rectProg, "uBorderCol");

    u_tRes = glGetUniformLocation(m_textProg, "uRes");
    u_tColor = glGetUniformLocation(m_textProg, "uColor");
    u_tTex = glGetUniformLocation(m_textProg, "uTex");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 4 * 6 * 256, nullptr, GL_DYNAMIC_DRAW);

    createFontAtlas();
    return true;
}

void GLRenderer::shutdown() {
    if (m_fontTex) { glDeleteTextures(1, &m_fontTex); m_fontTex = 0; }
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
    if (m_rectProg) { glDeleteProgram(m_rectProg); m_rectProg = 0; }
    if (m_textProg) { glDeleteProgram(m_textProg); m_textProg = 0; }
}

void GLRenderer::beginFrame(int width, int height, const ColorRGBA& clearColor) {
    m_w = std::max(1, width);
    m_h = std::max(1, height);
    glViewport(0, 0, m_w, m_h);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void GLRenderer::drawRoundRect(float x, float y, float w, float h, float radius,
                               const ColorRGBA& fill,
                               float borderWidth,
                               const ColorRGBA& borderColor) {
    if (w <= 0.5f || h <= 0.5f) return;
    static const float quad[12] = {
        0.f, 0.f,  1.f, 0.f,  1.f, 1.f,
        0.f, 0.f,  1.f, 1.f,  0.f, 1.f
    };
    glUseProgram(m_rectProg);
    glUniform2f(u_rRes, float(m_w), float(m_h));
    glUniform4f(u_rRect, x, y, w, h);
    glUniform1f(u_rRadius, radius);
    glUniform1f(u_rBorderW, borderWidth);
    glUniform4f(u_rFill, fill.r, fill.g, fill.b, fill.a);
    glUniform4f(u_rBorderCol, borderColor.r, borderColor.g, borderColor.b, borderColor.a);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void GLRenderer::drawCircle(float cx, float cy, float r,
                            const ColorRGBA& fill,
                            float borderWidth,
                            const ColorRGBA& borderColor) {
    drawRoundRect(cx - r, cy - r, r * 2.0f, r * 2.0f, r, fill, borderWidth, borderColor);
}

float GLRenderer::measureTextWidth(const std::string& text, float scale) const {
    if (text.empty()) return 0.0f;
    return float(text.size()) * 6.0f * scale - scale;
}

void GLRenderer::drawText(const std::string& text, float x, float y, float scale, const ColorRGBA& color) {
    if (text.empty() || !m_textProg || !m_fontTex) return;
    std::vector<float> verts;
    verts.reserve(text.size() * 24);

    float penX = x;
    float gw = float(kFontGlyphW) * scale;
    float gh = float(kFontGlyphH) * scale;
    float step = 6.0f * scale;

    for (unsigned char ch : text) {
        if (ch == '\n') {
            penX = x;
            y += 9.0f * scale;
            continue;
        }
        int idx = (ch >= kFontFirstChar && ch <= kFontLastChar) ? (ch - kFontFirstChar) : 0;
        int col = idx % kAtlasCols;
        int row = idx / kAtlasCols;
        float u0 = float(col * kCellW) / float(kAtlasW);
        float v0 = float(row * kCellH) / float(kAtlasH);
        float u1 = float(col * kCellW + kFontGlyphW) / float(kAtlasW);
        float v1 = float(row * kCellH + kFontGlyphH) / float(kAtlasH);

        float x0 = penX;
        float y0 = y;
        float x1 = x0 + gw;
        float y1 = y0 + gh;

        // 2 triangles, (x, y, u, v)
        float tri[24] = {
            x0, y0, u0, v0,   x1, y0, u1, v0,   x1, y1, u1, v1,
            x0, y0, u0, v0,   x1, y1, u1, v1,   x0, y1, u0, v1
        };
        verts.insert(verts.end(), tri, tri + 24);
        penX += step;
    }

    if (verts.empty()) return;

    glUseProgram(m_textProg);
    glUniform2f(u_tRes, float(m_w), float(m_h));
    glUniform4f(u_tColor, color.r, color.g, color.b, color.a);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fontTex);
    glUniform1i(u_tTex, 0);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    const size_t maxBytes = sizeof(float) * 24 * 256;
    const size_t drawBytes = verts.size() * sizeof(float);
    if (drawBytes > maxBytes) {
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(drawBytes), verts.data(), GL_DYNAMIC_DRAW);
    } else {
        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(drawBytes), verts.data());
    }
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size() / 4));
}

void GLRenderer::drawTextCentered(const std::string& text, float cx, float cy, float scale, const ColorRGBA& color) {
    float tw = measureTextWidth(text, scale);
    float th = float(kFontGlyphH) * scale;
    drawText(text, cx - tw * 0.5f, cy - th * 0.5f, scale, color);
}
