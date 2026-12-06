#include "display/text.hpp"
#include <windows.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstring>

TextRenderer::~TextRenderer() {
    clear();
}

TextRenderer::Texture TextRenderer::makeText(const std::wstring &str, int size) {
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font =
        CreateFontW(-size, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    auto oldFont = SelectObject(dc, font);
    SIZE sz{};
    GetTextExtentPoint32W(dc, str.c_str(), int(str.size()), &sz);
    int w = std::max(1L, sz.cx) + 4, h = size * 2;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *pixels = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
    auto oldBmp = SelectObject(dc, bmp);
    std::memset(pixels, 0, size_t(w) * h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutW(dc, 0, 0, str.c_str(), int(str.size()));
    GdiFlush();
    auto *bytes = static_cast<unsigned char *>(pixels);
    for (int i = 0; i < w * h; i++) {
        bytes[i * 4 + 3] = bytes[i * 4];
        bytes[i * 4] = bytes[i * 4 + 1] = bytes[i * 4 + 2] = 255;
    }
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    SelectObject(dc, oldBmp);
    SelectObject(dc, oldFont);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteDC(dc);
    return {id, w, h};
}
void TextRenderer::clear() {
    for (auto &t : texts)
        glDeleteTextures(1, &t.second.id);
    texts.clear();
}
void TextRenderer::draw(float x, float y, const std::wstring &str, int size, Color c) {
    auto key = std::make_pair(str, size);
    auto it = texts.find(key);
    if (it == texts.end()) {
        if (texts.size() > 220)
            clear();
        it = texts.emplace(key, makeText(str, size)).first;
    }
    auto t = it->second;
    renderer.rect(x, y, float(t.w), float(t.h), c, 1, t.id);
}
