#include "paint.hpp"
#include "assets.hpp"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>

namespace liquidui {

namespace {

float unit(float value) { return std::clamp(value, 0.f, 1.f); }

unsigned byte(float value) { return static_cast<unsigned>(std::clamp(value + 0.5f, 0.f, 255.f)); }

std::uint32_t packed(Color color) {
    return 0xff000000 | (byte(color.r) << 16) | (byte(color.g) << 8) | byte(color.b);
}

float edge(Rect rect, float radius, float x, float y, float exponent = 2) {
    const float dx = std::abs(x - rect.cx()) - rect.w / 2 + radius;
    const float dy = std::abs(y - rect.cy()) - rect.h / 2 + radius;
    if (dx <= 0 || dy <= 0) return std::max(dx, dy) - radius;
    if (exponent != 2 && radius > 0) {
        const float most = std::max(dx, dy);
        const float ux = dx / most, uy = dy / most;
        const float level = most * std::pow(std::pow(ux, exponent) + std::pow(uy, exponent), 1 / exponent);
        const float slope = std::hypot(std::pow(ux, exponent - 1), std::pow(uy, exponent - 1)) /
                            std::pow(level / most, exponent - 1);
        const float depth = radius - level;
        const float eased = depth > 0 ? std::lerp(slope, 1.f, depth / radius) : slope;
        return -std::min(radius, depth / eased);
    }
    return std::sqrt(dx * dx + dy * dy) - radius;
}

struct Pixels { int left, top, right, bottom; };

Pixels pixelRect(Rect rect, Rect limit, float scale, int width, int height) {
    const Rect area = intersection(rect, limit);
    if (area.w <= 0 || area.h <= 0) return {0, 0, 0, 0};
    return {
        std::clamp(static_cast<int>(std::floor(area.x * scale)), 0, width),
        std::clamp(static_cast<int>(std::floor(area.y * scale)), 0, height),
        std::clamp(static_cast<int>(std::ceil(area.right() * scale)), 0, width),
        std::clamp(static_cast<int>(std::ceil(area.bottom() * scale)), 0, height),
    };
}

struct Typeface {
    stbtt_fontinfo font{};
    explicit Typeface(Blob bytes) {
        if (!stbtt_InitFont(&font, bytes.data, 0)) throw std::runtime_error("Could not load bundled Geist font");
    }
};

const stbtt_fontinfo& font(Face face) {
    static const Typeface faces[] = {Typeface(fonts[0]), Typeface(fonts[1]), Typeface(fonts[2]), Typeface(fonts[3])};
    return faces[face].font;
}

// Decode UTF-8 so the same glyphs are rendered on each target.
int codepoint(std::string_view& text) {
    const auto first = static_cast<unsigned char>(text.front());
    text.remove_prefix(1);
    if (first < 0x80) return first;
    int remaining;
    int value;
    if ((first & 0xe0) == 0xc0) { value = first & 0x1f; remaining = 1; }
    else if ((first & 0xf0) == 0xe0) { value = first & 0x0f; remaining = 2; }
    else if ((first & 0xf8) == 0xf0) { value = first & 7; remaining = 3; }
    else return 0xfffd;
    while (remaining-- > 0) {
        if (text.empty() || (static_cast<unsigned char>(text.front()) & 0xc0) != 0x80) return 0xfffd;
        value = (value << 6) | (static_cast<unsigned char>(text.front()) & 0x3f);
        text.remove_prefix(1);
    }
    return value;
}

int em(const stbtt_fontinfo& face) {
    const auto* table = face.data + face.head + 18;
    return (table[0] << 8) | table[1];
}

struct Glyph {
    int x = 0, y = 0, w = 0, h = 0;
    std::vector<unsigned char> alpha;
};

const Glyph& glyph(Face face, int index, float size) {
    // Each view renders on its own UI thread.
    static thread_local std::map<std::tuple<Face, int, int>, Glyph> cache;
    if (cache.size() > 16384) cache.clear();
    const int rounded = static_cast<int>(std::round(size * 64));
    const auto key = std::make_tuple(face, index, rounded);
    auto [at, inserted] = cache.try_emplace(key);
    if (inserted) {
        auto& result = at->second;
        auto& type = font(face);
        const float scale = (rounded / 64.f) / em(type);
        auto* data = stbtt_GetGlyphBitmap(&type, scale, scale, index,
                                          &result.w, &result.h, &result.x, &result.y);
        if (data) {
            result.alpha.assign(data, data + result.w * result.h);
            stbtt_FreeBitmap(data, nullptr);
        }
    }
    return at->second;
}

struct Picture {
    int width = 0, height = 0;
    unsigned char* pixels = nullptr;
    explicit Picture(Blob source, int output = 3) {
        int channels;
        pixels = stbi_load_from_memory(source.data, static_cast<int>(source.size), &width, &height, &channels, output);
        if (!pixels) throw std::runtime_error("Could not decode a bundled wallpaper");
    }
    ~Picture() { stbi_image_free(pixels); }
};

const Picture& picture(int scene) {
    static const Picture pictures[] = {Picture(wallpapers[0]), Picture(wallpapers[1]), Picture(wallpapers[2]), Picture(wallpapers[3])};
    return pictures[scene];
}

float bezel(float fraction) {
    // Squircle-profile bezel with Glisse's index of refraction.
    static const auto samples = [] {
        std::array<float, 256> table{};
        float peak = 0;
        for (size_t n = 0; n < table.size(); ++n) {
            const float t = 1 - std::max(0.004f, float(n) / 255);
            const float square = t * t;
            const float surface = std::sqrt(std::sqrt(1 - square * square));
            const float incident = std::atan((square * t) / (surface * surface * surface));
            const float refracted = std::asin(std::sin(incident) / 1.5f);
            table[n] = std::tan(incident - refracted) * (0.6f + surface);
            peak = std::max(peak, table[n]);
        }
        for (float& entry : table) entry /= peak;
        return table;
    }();
    const float position = unit(fraction) * 255;
    const int first = static_cast<int>(position);
    return std::lerp(samples[first], samples[std::min(first + 1, 255)], position - first);
}

}

Rect intersection(Rect a, Rect b) {
    const float left = std::max(a.x, b.x);
    const float top = std::max(a.y, b.y);
    return {left, top, std::max(0.f, std::min(a.right(), b.right()) - left),
            std::max(0.f, std::min(a.bottom(), b.bottom()) - top)};
}

Color mix(Color a, Color b, float t) {
    return {std::lerp(a.r, b.r, t), std::lerp(a.g, b.g, t), std::lerp(a.b, b.b, t), std::lerp(a.a, b.a, t)};
}

void Paint::begin(int pixelWidth, int pixelHeight, float displayScale, Color color) {
    width = pixelWidth;
    height = pixelHeight;
    scale = displayScale;
    limit = bounds();
    buffer.resize(static_cast<size_t>(width) * height);
    std::fill(buffer.begin(), buffer.end(), packed(color));
}

Rect Paint::clip(Rect rect) {
    auto previous = limit;
    limit = intersection(limit, rect);
    return previous;
}

void Paint::blend(int x, int y, Color color, float coverage) {
    auto& destination = buffer[static_cast<size_t>(y) * width + x];
    const float a = unit(coverage * color.a);
    destination = packed(mix(rgb(destination), color, a));
}

float Paint::measure(std::string_view value, float size, Face face) const {
    auto& type = font(face);
    float total = 0;
    int prev = -1;
    while (!value.empty()) {
        const int index = stbtt_FindGlyphIndex(&type, codepoint(value));
        if (prev >= 0) total += stbtt_GetGlyphKernAdvance(&type, prev, index);
        int advance;
        stbtt_GetGlyphHMetrics(&type, index, &advance, nullptr);
        total += advance;
        prev = index;
    }
    return (total * size) / em(type);
}

void Paint::text(std::string_view value, float x, float baseline, float size, Color color, Face face) {
    if (value.empty() || baseline < limit.y || baseline - size > limit.bottom()) return;
    const auto area = pixelRect(limit, limit, scale, width, height);
    auto& type = font(face);
    const float unitSize = size * scale / em(type);
    float position = x * scale;
    int prev = -1;
    const int line = static_cast<int>(std::lround(baseline * scale));
    while (!value.empty()) {
        const int index = stbtt_FindGlyphIndex(&type, codepoint(value));
        if (prev >= 0) position += unitSize * stbtt_GetGlyphKernAdvance(&type, prev, index);
        const auto& drawn = glyph(face, index, size * scale);
        const int left = static_cast<int>(std::lround(position)) + drawn.x;
        const int top = line + drawn.y;
        for (int py = std::max(top, area.top); py < std::min(top + drawn.h, area.bottom); ++py) {
            for (int px = std::max(left, area.left); px < std::min(left + drawn.w, area.right); ++px) {
                const auto alpha = drawn.alpha[(py - top) * drawn.w + px - left];
                if (alpha) blend(px, py, color, alpha / 255.f);
            }
        }
        int advance;
        stbtt_GetGlyphHMetrics(&type, index, &advance, nullptr);
        position += advance * unitSize;
        prev = index;
    }
}

void Paint::center(std::string_view value, Rect rect, float size, Color color, Face face) {
    text(value, rect.cx() - measure(value, size, face) / 2, rect.cy() + size * 0.34f, size, color, face);
}

float Paint::paragraph(std::string_view value, Rect rect, float size, float lineHeight, Color color, Face face) {
    float y = rect.y;
    while (!value.empty()) {
        const size_t end = value.find('\n');
        auto paragraph = value.substr(0, end);
        do {
            size_t stop = paragraph.size();
            while (stop > 0 && measure(paragraph.substr(0, stop), size, face) > rect.w) {
                const auto split = paragraph.substr(0, stop).find_last_of(' ');
                if (split == std::string_view::npos) break;
                stop = split;
            }
            text(paragraph.substr(0, stop), rect.x, y + (lineHeight + size * 0.68f) / 2, size, color, face);
            paragraph.remove_prefix(stop);
            if (!paragraph.empty()) paragraph.remove_prefix(1);
            y += lineHeight;
        } while (!paragraph.empty());
        if (end == std::string_view::npos) break;
        value.remove_prefix(end + 1);
    }
    return y;
}

void Paint::fill(Rect rect, float radius, Color color) {
    if (rect.w <= 0 || rect.h <= 0 || color.a <= 0) return;
    radius = std::clamp(radius, 0.f, std::min(rect.w, rect.h) / 2);
    const auto area = pixelRect(rect, limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale;
            if (radius == 0 && color.a >= 1) buffer[static_cast<size_t>(py) * width + px] = packed(color);
            else blend(px, py, color, unit(0.5f - edge(rect, radius, x, y) * scale));
        }
    }
}

void Paint::outline(Rect rect, float radius, float thickness, Color color) {
    if (rect.w <= 0 || rect.h <= 0) return;
    radius = std::clamp(radius, 0.f, std::min(rect.w, rect.h) / 2);
    const auto area = pixelRect(rect, limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        for (int px = area.left; px < area.right; ++px) {
            const float d = -edge(rect, radius, (px + 0.5f) / scale, y);
            blend(px, py, color, std::min(unit(d * scale + 0.5f), unit((thickness - d) * scale + 0.5f)));
        }
    }
}

void Paint::outside(Rect rect, float radius, Color background) {
    const auto area = pixelRect(rect, limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        if (y > rect.y + radius && y < rect.bottom() - radius) continue;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale;
            if (x > rect.x + radius && x < rect.right() - radius) continue;
            const float alpha = unit(0.5f + edge(rect, radius, x, y) * scale);
            if (alpha > 0) blend(px, py, background, alpha);
        }
    }
}

void Paint::shadow(Rect rect, float radius, float blur, Color color) {
    const auto area = pixelRect(rect.inset(-blur * 2, -blur * 2), limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + .5f) / scale;
        for (int px = area.left; px < area.right; ++px) {
            const float distance = std::max(0.f, edge(rect, radius, (px + .5f) / scale, y)) / blur;
            blend(px, py, color, std::exp(-distance * distance * 1.4f));
        }
    }
}

void Paint::sprite(const unsigned char* source, int stride, Rect crop, Rect rect, Color color, bool tint) {
    if (rect.w <= 0 || rect.h <= 0) return;
    const auto area = pixelRect(rect, limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = unit(((py + .5f) / scale - rect.y) / rect.h);
        const int iy = int(crop.y + std::clamp(y * crop.h, 0.f, crop.h - 1));
        for (int px = area.left; px < area.right; ++px) {
            const float x = unit(((px + .5f) / scale - rect.x) / rect.w);
            const int ix = int(crop.x + std::clamp(x * crop.w, 0.f, crop.w - 1));
            const auto* pixel = source + 4 * (iy * stride + ix);
            if (pixel[3] != 0) {
                const Color ink = tint ? color : Color{float(pixel[0]), float(pixel[1]), float(pixel[2]), 1};
                blend(px, py, ink, float(pixel[3]) / 255);
            }
        }
    }
}

bool Paint::symbol(std::string_view name, Rect rect, Color color) {
    for (int index = 0; index < glyphCount; ++index) {
        if (name != glyphNames[index]) continue;
        static const Picture atlas(glyphAtlas, 4);
        sprite(atlas.pixels, atlas.width, {64.f * (index % 8), 64.f * (index / 8), 64, 64}, rect, color, true);
        return true;
    }
    return false;
}

void Paint::wordmark(bool dark, Rect rect) {
    static const Picture art[]{Picture(wordmarks[0], 4), Picture(wordmarks[1], 4)};
    const auto& picture = art[dark ? 1 : 0];
    sprite(picture.pixels, picture.width, {0, 0, float(picture.width), float(picture.height)}, rect, {}, false);
}

void Paint::line(float x1, float y1, float x2, float y2, float thickness, Color color) {
    const float radius = thickness / 2;
    const auto area = pixelRect({std::min(x1, x2) - radius, std::min(y1, y2) - radius,
                                 std::abs(x2 - x1) + thickness, std::abs(y2 - y1) + thickness}, limit, scale, width, height);
    const float dx = x2 - x1, dy = y2 - y1;
    const float length = dx * dx + dy * dy;
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale - y1;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale - x1;
            const float t = length == 0 ? 0 : unit((x * dx + y * dy) / length);
            const float distance = std::hypot(x - t * dx, y - t * dy);
            blend(px, py, color, unit(0.5f + (radius - distance) * scale));
        }
    }
}

void Paint::wallpaper(int scene, Rect rect, float radius) {
    const auto area = pixelRect(rect, limit, scale, width, height);
    if (area.right <= area.left || area.bottom <= area.top) return;
    const auto& image = picture(scene);
    const float fit = std::max(rect.w / image.width, rect.h / image.height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        const float iy = std::clamp((y - rect.cy()) / fit + image.height / 2.f - 0.5f, 0.f, float(image.height - 1));
        const int top = int(iy), bottom = std::min(top + 1, image.height - 1);
        const float fy = iy - top;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale;
            const float coverage = radius <= 0 ? 1 : unit(0.5f - edge(rect, radius, x, y) * scale);
            if (coverage == 0) continue;
            const float ix = std::clamp((x - rect.cx()) / fit + image.width / 2.f - 0.5f, 0.f, float(image.width - 1));
            const int left = int(ix), right = std::min(left + 1, image.width - 1);
            const float fx = ix - left;
            const auto sample = [&](int channel) {
                const auto* a = image.pixels + 3 * top * image.width;
                const auto* b = image.pixels + 3 * bottom * image.width;
                return std::lerp(std::lerp(float(a[left * 3 + channel]), float(a[right * 3 + channel]), fx),
                                 std::lerp(float(b[left * 3 + channel]), float(b[right * 3 + channel]), fx), fy);
            };
            blend(px, py, {sample(0), sample(1), sample(2), 1}, coverage);
        }
    }
}

void Paint::glass(Rect rect, float radius, Color tint, float blur, float depth,
                  float bend, float split, float zoom, float shine, float saturation, float backdropScale,
                  float angle, float exponent) {
    if (rect.w <= 0 || rect.h <= 0) return;
    radius = std::clamp(radius, 0.f, std::min(rect.w, rect.h) / 2);
    const float cosine = std::cos(angle), sine = std::sin(angle);
    const float spreadX = rect.w * std::abs(cosine) + rect.h * std::abs(sine);
    const float spreadY = rect.h * std::abs(cosine) + rect.w * std::abs(sine);
    const Rect envelope{rect.cx() - spreadX / 2, rect.cy() - spreadY / 2, spreadX, spreadY};
    const auto region = pixelRect(envelope, limit, scale, width, height);
    if (region.right <= region.left || region.bottom <= region.top) return;

    int margin = static_cast<int>(std::ceil((std::abs(depth * bend) * 1.5f + blur * 3.f + 2.f) * scale));
    if (zoom < 1) margin += static_cast<int>(std::ceil(std::max(rect.w, rect.h) * (1 / zoom - 1) * scale));
    const int left = std::max(0, region.left - margin), top = std::max(0, region.top - margin);
    const int cols = std::min(width, region.right + margin) - left;
    const int rows = std::min(height, region.bottom + margin) - top;
    std::vector<std::uint32_t> source(static_cast<size_t>(cols) * rows);
    for (int row = 0; row < rows; ++row) {
        const auto begin = buffer.begin() + static_cast<size_t>(top + row) * width + left;
        std::copy_n(begin, cols, source.begin() + static_cast<size_t>(row) * cols);
    }

    const auto at = [&](float x, float y) {
        x = std::clamp(x * scale - left - .5f, 0.f, float(cols - 1));
        y = std::clamp(y * scale - top - .5f, 0.f, float(rows - 1));
        const int ix = int(x), iy = int(y);
        const int nextX = std::min(ix + 1, cols - 1), nextY = std::min(iy + 1, rows - 1);
        const auto a = mix(rgb(source[iy * cols + ix]), rgb(source[iy * cols + nextX]), x - ix);
        const auto b = mix(rgb(source[nextY * cols + ix]), rgb(source[nextY * cols + nextX]), x - ix);
        return mix(a, b, y - iy);
    };

    for (int py = region.top; py < region.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        for (int px = region.left; px < region.right; ++px) {
            const float x = (px + 0.5f) / scale;
            const float localX = cosine * (x - rect.cx()) + sine * (y - rect.cy());
            const float localY = cosine * (y - rect.cy()) - sine * (x - rect.cx());
            const float distance = edge(rect, radius, rect.cx() + localX, rect.cy() + localY, exponent);
            const float coverage = unit(.5f - distance * scale);
            if (coverage == 0) continue;

            const float round = std::clamp(std::max(radius, depth), 0.f, std::min(rect.w, rect.h) / 2);
            const float qx = std::abs(localX) - rect.w / 2 + round;
            const float qy = std::abs(localY) - rect.h / 2 + round;
            const float nx = qx > 0 && qy > 0 ? qx / std::hypot(qx, qy) : float(qx > qy);
            const float ny = qx > 0 && qy > 0 ? qy / std::hypot(qx, qy) : float(qx <= qy);
            const float pull = depth > 0 ? bezel(-distance / depth) * depth * bend : 0;
            const float localDx = std::copysign(nx, localX) * pull;
            const float localDy = std::copysign(ny, localY) * pull;
            const float dx = cosine * localDx - sine * localDy;
            const float dy = sine * localDx + cosine * localDy;
            const float ox = rect.cx() + (x - rect.cx()) / zoom;
            const float oy = rect.cy() + (y - rect.cy()) / zoom;
            const auto base = at(ox - dx, oy - dy);
            auto color = base;
            if (split != 0 && pull != 0) {
                color.r = at(ox - dx * (1 + .2f * split), oy - dy * (1 + .2f * split)).r;
                color.g = at(ox - dx * (1 + .1f * split), oy - dy * (1 + .1f * split)).g;
            }
            if (blur > 0) {
                const auto side = mix(at(ox - dx - blur, oy - dy), at(ox - dx + blur, oy - dy), .5f);
                const auto topBottom = mix(at(ox - dx, oy - dy - blur), at(ox - dx, oy - dy + blur), .5f);
                color = mix(color, mix(side, topBottom, .5f), .55f);
            }
            const float gray = .213f * color.r + .715f * color.g + .072f * color.b;
            color = mix({gray, gray, gray, 1}, color, saturation);
            color = mix(color, tint, tint.a).alpha(1);
            const float light = unit(1 + distance / 2.2f) * shine * (.24f + .76f * ny);
            const Color highlight = y < rect.cy() ? rgb(0xffffff) : rgb(0xe4e2df);
            color = mix(color, highlight, light);
            blend(px, py, color, coverage * backdropScale);
        }
    }
}

}
