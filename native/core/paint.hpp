#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace liquidui {

struct Rect {
    float x, y, w, h;
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    float cx() const { return x + w / 2; }
    float cy() const { return y + h / 2; }
    bool contains(float atX, float atY) const { return atX >= x && atX < right() && atY >= y && atY < bottom(); }
    Rect inset(float horizontal, float vertical) const { return {x + horizontal, y + vertical, w - 2 * horizontal, h - 2 * vertical}; }
    Rect scaled(float scaleX, float scaleY) const {
        return {cx() - w * scaleX / 2, cy() - h * scaleY / 2, w * scaleX, h * scaleY};
    }
};

Rect intersection(Rect a, Rect b);

struct Color {
    float r, g, b, a;
    Color alpha(float opacity) const { return {r, g, b, opacity}; }
};
constexpr Color rgb(unsigned value, float a = 1) {
    return {float((value >> 16) & 255), float((value >> 8) & 255), float(value & 255), a};
}
Color mix(Color from, Color to, float amount);

// Where a browser puts the baseline of Geist text in a line box: its ascent and
// descent are rounded to whole pixels and the half-leading above them floored.
inline float cssBaseline(float top, float size, float lineHeight, float ascent = 1.005f, float descent = .295f) {
    const float above = static_cast<float>(static_cast<int>(ascent * size + .5f));
    const float below = static_cast<float>(static_cast<int>(descent * size + .5f));
    const float leading = (lineHeight - above - below) / 2;
    return top + (leading < 0 ? static_cast<float>(static_cast<int>(leading - .999f)) : static_cast<float>(static_cast<int>(leading))) + above;
}

enum Face { Regular, Medium, Semibold, Monospace, Bold };
enum class RimLight { Directional, Along };

// A native raster surface. Coordinates stay in CSS pixels / dp / points.
class Paint {
public:
    void begin(int pixelWidth, int pixelHeight, float displayScale, Color color);
    Rect clip(Rect rect);
    Rect bounds() const { return {0, 0, static_cast<float>(width) / scale, static_cast<float>(height) / scale}; }
    // The corners' shape, as CSS's corner-shape: superellipse(k) is 2^k here, 2 being round. What's
    // filled, outlined, shadowed or made of glass from here on takes it.
    float corners = 2;
    // Device pixels to a CSS pixel.
    float pixelScale() const { return scale; }
    Rect clipping() const { return limit; }
    void restore(Rect rect) { limit = rect; }
    const std::uint32_t* pixels() const { return buffer.data(); }
    int pixelWidth() const { return width; }
    int pixelHeight() const { return height; }
    float measure(std::string_view value, float size, Face face = Regular, float tracking = 0) const;
    float paragraph(std::string_view value, Rect rect, float size, float lineHeight, Color color, Face face = Regular);
    void text(std::string_view value, float x, float baseline, float size, Color color, Face face = Regular, float tracking = 0);
    void center(std::string_view value, Rect rect, float size, Color color, Face face = Regular);
    void fill(Rect rect, float radius, Color color);
    // CSS linear-gradient(angle, stops): degrees clockwise from "to top", stops at their places 0..1.
    void gradient(Rect rect, float radius, float degrees, const std::vector<std::pair<Color, float>>& stops);
    void outline(Rect rect, float radius, float thickness, Color color);
    void outside(Rect rect, float radius, Color background);
    void shadow(Rect rect, float radius, float blur, Color color);
    void line(float x1, float y1, float x2, float y2, float thickness, Color color);
    // An SVG path's `d`, in a square viewBox of `units` drawn over `box`: stroked `width` units
    // wide with round caps and joins, or filled (nonzero). Each pixel is covered once.
    void path(std::string_view d, Rect box, float units, float width, Color color, bool fill = false);
    void wallpaper(int scene, Rect area, float radius = 0);
    bool symbol(std::string_view name, Rect rect, Color color);
    void wordmark(bool dark, Rect rect);
    // The pixels of rect as they are now, to stand behind what's drawn over them.
    std::vector<std::uint32_t> grab(Rect rect) const;
    // A scroll view's band under what lies over its top (or, with foot, its bottom):
    // what's drawn there blurred more the nearer its outer edge, and faded into `behind`.
    void soften(Rect band, bool foot, const std::vector<std::uint32_t>& behind);
    // backdrop-filter: blur(sigma) under a mask from opaque at the top to clear at `clear` of its height.
    void frost(Rect rect, float sigma, float clear);
    void glass(Rect rect, float radius, Color tint, float blur = 3, float depth = 9,
               float bend = 1.05f, float split = 0.6f, float zoom = 1,
               float shine = 0.36f, float saturation = 1.35f, float backdropScale = 1,
               float angle = 0, float exponent = 2, float gain = 1,
               RimLight rim = RimLight::Directional);

private:
    struct WallpaperFrame {
        int scene = -1;
        int width = 0, height = 0;
        float offsetX = 0, offsetY = 0, fit = 0, scale = 0;
        std::vector<std::uint32_t> pixels;
    };
    struct GlassFrame {
        std::array<float, 30> parameters{};
        std::vector<std::uint32_t> backdrop, pixels;
    };

    void sprite(const unsigned char* source, int stride, Rect crop, Rect rect, Color color, bool tint);
    void blend(int x, int y, Color color, float coverage = 1);
    int width = 0;
    int height = 0;
    float scale = 1;
    Rect limit{};
    std::vector<std::uint32_t> buffer;
    std::array<WallpaperFrame, 4> wallpaperFrames;
    std::array<GlassFrame, 8> glassFrames;
    std::size_t nextWallpaper = 0, nextGlass = 0;
};

}
