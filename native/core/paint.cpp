#include "paint.hpp"

#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>
#include "assets.hpp"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <algorithm>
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
    static const Typeface faces[] = {Typeface(fonts[0]), Typeface(fonts[1]), Typeface(fonts[2]), Typeface(fonts[3]), Typeface(fonts[4])};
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

constexpr float arrowAdvance = .954f;
bool arrow(int point) { return point == 0x2190 || point == 0x2192; }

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

// A wallpaper at half its size `level` times over, each pixel the mean of four of the one above,
// for drawing it smaller than it is as Chromium does, from the mipmap nearest above that size.
struct Level {
    int width = 0, height = 0;
    const unsigned char* pixels = nullptr;
};

Level level(int scene, int depth) {
    const auto& full = picture(scene);
    if (depth <= 0) return {full.width, full.height, full.pixels};
    static std::array<std::vector<std::vector<unsigned char>>, 4> made;
    static std::array<std::vector<std::pair<int, int>>, 4> sizes;
    auto& levels = made[scene];
    auto& measures = sizes[scene];
    while (static_cast<int>(levels.size()) < depth) {
        const Level above = levels.empty() ? Level{full.width, full.height, full.pixels}
                                           : Level{measures.back().first, measures.back().second, levels.back().data()};
        const int w = std::max(1, above.width / 2), h = std::max(1, above.height / 2);
        std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 3);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                for (int c = 0; c < 3; ++c) {
                    const auto at = [&](int dx, int dy) {
                        const int sx = std::min(2 * x + dx, above.width - 1), sy = std::min(2 * y + dy, above.height - 1);
                        return int(above.pixels[(static_cast<size_t>(sy) * above.width + sx) * 3 + c]);
                    };
                    pixels[(static_cast<size_t>(y) * w + x) * 3 + c] = static_cast<unsigned char>((at(0, 0) + at(1, 0) + at(0, 1) + at(1, 1) + 2) / 4);
                }
            }
        }
        levels.push_back(std::move(pixels));
        measures.push_back({w, h});
    }
    return {measures[depth - 1].first, measures[depth - 1].second, levels[depth - 1].data()};
}

float rimLight(RimLight rim, float outside, float nx, float ny, float height, float shine) {
    if (shine <= 0) return 0;
    if (rim == RimLight::Along) {
        const float depth = std::max(0.f, -outside);
        if (depth >= 7) return 0;
        const float line = 1 - std::pow(std::min(1.f, depth / 1.22f), 1.5f);
        const float glow = .31f * std::exp(-depth / 2.1f) * (1 - depth / 7);
        const float facing = std::abs(ny);
        return shine * facing * facing * facing * std::max(line, glow);
    }
    const float line = unit(1 + outside / 1.5f);
    const float glow = unit(1 + outside / std::max(1.5f, .07f * height));
    const float diagonal = (nx + ny) * .7071f;
    const float facing = std::max(unit(-diagonal), .6f * unit(diagonal));
    return shine * (.3f + .7f * facing) * std::max(line * line, .45f * glow * glow);
}

// The nine weighted frost samples are separable. Blur the captured backdrop
// once so each lens reading only has to interpolate the finished pixels.
std::vector<std::uint32_t> frostBackdrop(const std::vector<std::uint32_t>& source, int width, int height, float step) {
    const int span = static_cast<int>(step);
    const unsigned farWeight = static_cast<unsigned>(std::lround(64 * (step - span)));
    const unsigned nearWeight = 64 - farWeight;
    const auto average = [&](std::uint32_t center, std::uint32_t left, std::uint32_t right,
                             std::uint32_t farLeft, std::uint32_t farRight) {
        // Red and blue can share one accumulator because each sum fits in 16 bits.
        constexpr unsigned redBlue = 0x00ff00ff;
        constexpr unsigned green = 0x0000ff00;
        const auto weighted = [&](unsigned mask, unsigned round) {
            const unsigned sum = ((center & mask) * 128) +
                                 ((left & mask) + (right & mask)) * nearWeight +
                                 ((farLeft & mask) + (farRight & mask)) * farWeight + round;
            return (sum >> 8) & mask;
        };
        return 0xff000000 | weighted(redBlue, 0x00800080) | weighted(green, 0x00008000);
    };
    std::vector<std::uint32_t> horizontal(source.size()), result(source.size());
    for (int y = 0; y < height; ++y) {
        const auto offset = static_cast<size_t>(y) * width;
        const auto* row = source.data() + offset;
        for (int x = 0; x < width; ++x) {
            horizontal[offset + x] = average(row[x],
                row[std::max(0, x - span)], row[std::min(width - 1, x + span)],
                row[std::max(0, x - span - 1)], row[std::min(width - 1, x + span + 1)]);
        }
    }
    for (int y = 0; y < height; ++y) {
        const auto offset = static_cast<size_t>(y) * width;
        const auto row = [&](int index) {
            return horizontal.data() + static_cast<size_t>(std::clamp(index, 0, height - 1)) * width;
        };
        const auto* upper = row(y - span);
        const auto* lower = row(y + span);
        const auto* farUpper = row(y - span - 1);
        const auto* farLower = row(y + span + 1);
        for (int x = 0; x < width; ++x) {
            result[offset + x] = average(horizontal[offset + x], upper[x], lower[x], farUpper[x], farLower[x]);
        }
    }
    return result;
}

}

Rect intersection(Rect a, Rect b) {
    const float left = std::max(a.x, b.x);
    const float top = std::max(a.y, b.y);
    return {left, top, std::max(0.f, std::min(a.right(), b.right()) - left),
            std::max(0.f, std::min(a.bottom(), b.bottom()) - top)};
}

Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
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
    if (a >= 1) destination = packed(color);
    else if (a > 0) destination = packed(mix(rgb(destination), color, a));
}

float Paint::measure(std::string_view value, float size, Face face, float tracking) const {
    auto& type = font(face);
    float total = 0, spacing = 0;
    int prev = -1;
    while (!value.empty()) {
        const int point = codepoint(value);
        if (arrow(point)) {
            // Geist has no arrows; the browser takes them from the system's sans-serif.
            total += arrowAdvance * em(type);
            spacing += tracking;
            prev = -1;
            continue;
        }
        const int index = stbtt_FindGlyphIndex(&type, point);
        if (prev >= 0) total += stbtt_GetGlyphKernAdvance(&type, prev, index);
        int advance;
        stbtt_GetGlyphHMetrics(&type, index, &advance, nullptr);
        total += advance;
        spacing += tracking;
        prev = index;
    }
    return (total * size) / em(type) + spacing;
}

void Paint::text(std::string_view value, float x, float baseline, float size, Color color, Face face, float tracking) {
    if (value.empty() || baseline < limit.y || baseline - size > limit.bottom()) return;
    const auto area = pixelRect(limit, limit, scale, width, height);
    auto& type = font(face);
    const float unitSize = size * scale / em(type);
    float position = x * scale;
    int prev = -1;
    const int line = static_cast<int>(std::lround(baseline * scale));
    while (!value.empty()) {
        const int point = codepoint(value);
        if (arrow(point)) {
            // Drawn as the fallback font draws it: a shaft and two arms, 0.954em across.
            const float left = position / scale, y = baseline - .32f * size, thick = .085f * size;
            const float tip = point == 0x2190 ? left + .107f * size : left + .83f * size;
            const float tail = point == 0x2190 ? left + .83f * size : left + .107f * size;
            const float back = point == 0x2190 ? tip + .32f * size : tip - .32f * size;
            this->line(tip, y, tail, y, thick, color);
            this->line(tip, y, back, y - .32f * size, thick, color);
            this->line(tip, y, back, y + .32f * size, thick, color);
            position += arrowAdvance * size * scale + tracking * scale;
            prev = -1;
            continue;
        }
        const int index = stbtt_FindGlyphIndex(&type, point);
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
        position += advance * unitSize + tracking * scale;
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
            else blend(px, py, color, unit(0.5f - edge(rect, radius, x, y, corners) * scale));
        }
    }
}

void Paint::gradient(Rect rect, float radius, float degrees, const std::vector<std::pair<Color, float>>& stops) {
    if (rect.w <= 0 || rect.h <= 0 || stops.empty()) return;
    radius = std::clamp(radius, 0.f, std::min(rect.w, rect.h) / 2);
    const float angle = degrees * 3.14159265f / 180;
    const float dx = std::sin(angle), dy = -std::cos(angle);
    const float length = std::abs(rect.w * dx) + std::abs(rect.h * dy);
    const auto area = pixelRect(rect, limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale;
            const float t = ((x - rect.cx()) * dx + (y - rect.cy()) * dy) / length + .5f;
            Color color = stops.front().first;
            if (t >= stops.back().second) color = stops.back().first;
            else for (size_t i = 1; i < stops.size(); ++i) {
                if (t <= stops[i].second) {
                    const float span = stops[i].second - stops[i - 1].second;
                    color = mix(stops[i - 1].first, stops[i].first, span <= 0 ? 1 : unit((t - stops[i - 1].second) / span));
                    break;
                }
            }
            blend(px, py, color, unit(0.5f - edge(rect, radius, x, y, corners) * scale));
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
            const float d = -edge(rect, radius, (px + 0.5f) / scale, y, corners);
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
            const float alpha = unit(0.5f + edge(rect, radius, x, y, corners) * scale);
            if (alpha > 0) blend(px, py, background, alpha);
        }
    }
}

void Paint::shadow(Rect rect, float radius, float blur, Color color) {
    const auto area = pixelRect(rect.inset(-blur * 2, -blur * 2), limit, scale, width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + .5f) / scale;
        for (int px = area.left; px < area.right; ++px) {
            const float distance = std::max(0.f, edge(rect, radius, (px + .5f) / scale, y, corners)) / blur;
            blend(px, py, color, std::exp(-distance * distance * 1.4f));
        }
    }
}

void Paint::sprite(const unsigned char* source, int stride, Rect crop, Rect rect, Color color, bool tint) {
    if (rect.w <= 0 || rect.h <= 0) return;
    const auto area = pixelRect(rect, limit, scale, width, height);
    const float stepX = crop.w / (rect.w * scale);
    const float stepY = crop.h / (rect.h * scale);
    for (int py = area.top; py < area.bottom; ++py) {
        const float top = std::max(crop.y, crop.y + (py - rect.y * scale) * stepY);
        const float bottom = std::min(crop.bottom(), crop.y + (py + 1 - rect.y * scale) * stepY);
        for (int px = area.left; px < area.right; ++px) {
            const float left = std::max(crop.x, crop.x + (px - rect.x * scale) * stepX);
            const float right = std::min(crop.right(), crop.x + (px + 1 - rect.x * scale) * stepX);
            float alpha = 0, red = 0, green = 0, blue = 0;
            for (int row = int(top); row < bottom; ++row) {
                const float coverageY = std::min(bottom, float(row + 1)) - std::max(top, float(row));
                for (int column = int(left); column < right; ++column) {
                    const float coverageX = std::min(right, float(column + 1)) - std::max(left, float(column));
                    const auto* pixel = source + 4 * (row * stride + column);
                    const float opacity = pixel[3] * coverageX * coverageY;
                    alpha += opacity;
                    if (!tint) {
                        red += pixel[0] * opacity;
                        green += pixel[1] * opacity;
                        blue += pixel[2] * opacity;
                    }
                }
            }
            if (alpha > 0) {
                const auto ink = tint ? color : Color{red / alpha, green / alpha, blue / alpha, 1};
                blend(px, py, ink, alpha / (255 * stepX * stepY));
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

namespace {

using Polyline = std::vector<std::pair<float, float>>;

// The path flattened into polylines, in its own units.
std::vector<Polyline> flatten(std::string_view d) {
    std::vector<Polyline> lines;
    size_t at = 0;
    char command = 0;
    float x = 0, y = 0, startX = 0, startY = 0, controlX = 0, controlY = 0;
    const auto skip = [&] { while (at < d.size() && (d[at] == ' ' || d[at] == ',' || d[at] == '\n' || d[at] == '\t')) ++at; };
    const auto number = [&]() -> float {
        skip();
        size_t end = at;
        if (end < d.size() && (d[end] == '-' || d[end] == '+')) ++end;
        bool dot = false, exponent = false;
        while (end < d.size()) {
            const char c = d[end];
            if (c >= '0' && c <= '9') ++end;
            else if (c == '.' && !dot && !exponent) { dot = true; ++end; }
            else if ((c == 'e' || c == 'E') && !exponent) { exponent = true; ++end; if (end < d.size() && (d[end] == '-' || d[end] == '+')) ++end; }
            else break;
        }
        const float value = std::strtof(std::string(d.substr(at, end - at)).c_str(), nullptr);
        at = end;
        return value;
    };
    const auto flag = [&]() -> bool { skip(); return d[at++] == '1'; };
    const auto to = [&](float nx, float ny) {
        if (lines.empty()) lines.push_back({{x, y}});
        lines.back().emplace_back(nx, ny);
        x = nx; y = ny;
    };
    const auto cubic = [&](float x1, float y1, float x2, float y2, float x3, float y3) {
        const float x0 = x, y0 = y;
        for (int i = 1; i <= 16; ++i) {
            const float t = i / 16.f, u = 1 - t;
            to(u * u * u * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x3,
               u * u * u * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y3);
        }
        controlX = x2; controlY = y2;
    };
    while (true) {
        skip();
        if (at >= d.size()) break;
        const char c = d[at];
        if (std::isalpha(static_cast<unsigned char>(c)) && c != 'e' && c != 'E') { command = c; ++at; }
        else if (!command) break;
        const bool relative = std::islower(static_cast<unsigned char>(command));
        const float bx = relative ? x : 0, by = relative ? y : 0;
        switch (std::tolower(static_cast<unsigned char>(command))) {
            case 'm': {
                const float nx = bx + number(), ny = by + number();
                lines.push_back({{nx, ny}});
                x = startX = nx; y = startY = ny;
                command = relative ? 'l' : 'L';
                break;
            }
            case 'l': { const float nx = bx + number(); const float ny = by + number(); to(nx, ny); break; }
            case 'h': to(bx + number(), y); break;
            case 'v': to(x, by + number()); break;
            case 'z':
                to(startX, startY);
                lines.push_back({{startX, startY}});
                command = 0;
                break;
            case 'c': {
                const float x1 = bx + number(), y1 = by + number(), x2 = bx + number(), y2 = by + number();
                const float x3 = bx + number(), y3 = by + number();
                cubic(x1, y1, x2, y2, x3, y3);
                break;
            }
            case 's': {
                const float x1 = 2 * x - controlX, y1 = 2 * y - controlY;
                const float x2 = bx + number(), y2 = by + number(), x3 = bx + number(), y3 = by + number();
                cubic(x1, y1, x2, y2, x3, y3);
                break;
            }
            case 'q': {
                const float qx = bx + number(), qy = by + number(), x3 = bx + number(), y3 = by + number();
                cubic(x + 2.f / 3 * (qx - x), y + 2.f / 3 * (qy - y), x3 + 2.f / 3 * (qx - x3), y3 + 2.f / 3 * (qy - y3), x3, y3);
                break;
            }
            case 'a': {
                float rx = std::abs(number()), ry = std::abs(number());
                const float rotation = number() * 3.14159265f / 180;
                const bool large = flag(), sweep = flag();
                const float x2 = bx + number(), y2 = by + number();
                if (rx == 0 || ry == 0) { to(x2, y2); break; }
                // Endpoint to centre, as SVG's implementation notes have it.
                const float cosine = std::cos(rotation), sine = std::sin(rotation);
                const float dx = (x - x2) / 2, dy = (y - y2) / 2;
                const float px = cosine * dx + sine * dy, py = -sine * dx + cosine * dy;
                const float lambda = px * px / (rx * rx) + py * py / (ry * ry);
                if (lambda > 1) { rx *= std::sqrt(lambda); ry *= std::sqrt(lambda); }
                const float numerator = rx * rx * ry * ry - rx * rx * py * py - ry * ry * px * px;
                const float denominator = rx * rx * py * py + ry * ry * px * px;
                float factor = std::sqrt(std::max(0.f, numerator / denominator));
                if (large == sweep) factor = -factor;
                const float cx1 = factor * rx * py / ry, cy1 = -factor * ry * px / rx;
                const float cx = cosine * cx1 - sine * cy1 + (x + x2) / 2, cy = sine * cx1 + cosine * cy1 + (y + y2) / 2;
                const auto angle = [](float ux, float uy, float vx, float vy) {
                    return std::atan2(ux * vy - uy * vx, ux * vx + uy * vy);
                };
                const float start = angle(1, 0, (px - cx1) / rx, (py - cy1) / ry);
                float delta = angle((px - cx1) / rx, (py - cy1) / ry, (-px - cx1) / rx, (-py - cy1) / ry);
                if (!sweep && delta > 0) delta -= 2 * 3.14159265f;
                if (sweep && delta < 0) delta += 2 * 3.14159265f;
                const int steps = std::max(4, static_cast<int>(std::abs(delta) / .12f));
                for (int i = 1; i <= steps; ++i) {
                    const float t = start + delta * i / steps;
                    const float ex = rx * std::cos(t), ey = ry * std::sin(t);
                    to(i == steps ? x2 : cx + cosine * ex - sine * ey, i == steps ? y2 : cy + sine * ex + cosine * ey);
                }
                break;
            }
            default: return lines;
        }
        if (std::tolower(static_cast<unsigned char>(command)) != 'c' && std::tolower(static_cast<unsigned char>(command)) != 's') {
            controlX = x; controlY = y;
        }
    }
    return lines;
}

}

void Paint::path(std::string_view d, Rect box, float units, float width, Color color, bool fill) {
    const float k = box.w / units;
    auto lines = flatten(d);
    for (auto& line : lines) for (auto& [px, py] : line) { px = box.x + px * k; py = box.y + py * k; }
    const float radius = width * k / 2;
    const auto area = pixelRect(box.inset(-radius - 1, -radius - 1), limit, scale, this->width, height);
    for (int py = area.top; py < area.bottom; ++py) {
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + .5f) / scale, y = (py + .5f) / scale;
            float coverage = 0;
            if (fill) {
                // Nonzero winding, 4x4 samples a pixel.
                int inside = 0;
                for (int sy = 0; sy < 4; ++sy) for (int sx = 0; sx < 4; ++sx) {
                    const float qx = (px + (sx + .5f) / 4) / scale, qy = (py + (sy + .5f) / 4) / scale;
                    int winding = 0;
                    for (const auto& line : lines) {
                        for (size_t i = 0; i + 1 <= line.size(); ++i) {
                            const auto& a = line[i];
                            const auto& b = line[(i + 1) % line.size()];
                            if ((a.second <= qy) != (b.second <= qy)) {
                                const float cross = a.first + (qy - a.second) / (b.second - a.second) * (b.first - a.first);
                                if (cross > qx) winding += b.second > a.second ? 1 : -1;
                            }
                        }
                    }
                    inside += winding != 0;
                }
                coverage = inside / 16.f;
            } else {
                float nearest = 1e9f;
                for (const auto& line : lines) {
                    if (line.size() == 1) nearest = std::min(nearest, std::hypot(x - line[0].first, y - line[0].second));
                    for (size_t i = 0; i + 1 < line.size(); ++i) {
                        const float ax = line[i].first, ay = line[i].second;
                        const float dx = line[i + 1].first - ax, dy = line[i + 1].second - ay;
                        const float length = dx * dx + dy * dy;
                        const float t = length == 0 ? 0 : unit(((x - ax) * dx + (y - ay) * dy) / length);
                        nearest = std::min(nearest, std::hypot(x - ax - t * dx, y - ay - t * dy));
                    }
                }
                coverage = unit(.5f + (radius - nearest) * scale);
            }
            if (coverage > 0) blend(px, py, color, coverage);
        }
    }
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
    const auto& full = picture(scene);
    const float whole = std::max(rect.w / full.width, rect.h / full.height);
    const int depth = std::clamp(static_cast<int>(std::floor(std::log2(1 / (whole * scale)))), 0, 6);
    const Level image = level(scene, depth);
    const float fit = whole * full.width / image.width;
    const int columns = area.right - area.left, rows = area.bottom - area.top;
    WallpaperFrame* frame = nullptr;
    if (radius <= 0) {
        const float offsetX = (area.left + .5f) / scale - rect.cx();
        const float offsetY = (area.top + .5f) / scale - rect.cy();
        for (const auto& saved : wallpaperFrames) {
            if (saved.scene != scene || saved.width != columns || saved.height != rows ||
                saved.offsetX != offsetX || saved.offsetY != offsetY || saved.fit != fit || saved.scale != scale) continue;
            for (int row = 0; row < rows; ++row) {
                const auto source = saved.pixels.data() + static_cast<size_t>(row) * columns;
                const auto destination = buffer.data() + static_cast<size_t>(area.top + row) * width + area.left;
                std::copy_n(source, columns, destination);
            }
            return;
        }
        frame = &wallpaperFrames[nextWallpaper++ % wallpaperFrames.size()];
        frame->scene = scene;
        frame->width = columns;
        frame->height = rows;
        frame->offsetX = offsetX;
        frame->offsetY = offsetY;
        frame->fit = fit;
        frame->scale = scale;
        frame->pixels.resize(static_cast<size_t>(columns) * rows);
    }
    for (int py = area.top; py < area.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        const float iy = std::clamp((y - rect.cy()) / fit + image.height / 2.f - 0.5f, 0.f, float(image.height - 1));
        const int top = int(iy), bottom = std::min(top + 1, image.height - 1);
        const float fy = iy - top;
        for (int px = area.left; px < area.right; ++px) {
            const float x = (px + 0.5f) / scale;
            const float coverage = radius <= 0 ? 1 : unit(0.5f - edge(rect, radius, x, y, corners) * scale);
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
            const Color color{sample(0), sample(1), sample(2), 1};
            if (frame) {
                const auto pixel = packed(color);
                buffer[static_cast<size_t>(py) * width + px] = pixel;
                frame->pixels[static_cast<size_t>(py - area.top) * columns + px - area.left] = pixel;
            } else {
                blend(px, py, color, coverage);
            }
        }
    }
}

void Paint::glass(Rect rect, float radius, Color tint, float blur, float depth,
                  float bend, float split, float zoom, float shine, float saturation, float backdropScale,
                  float angle, float exponent, float gain, RimLight rim) {
    if (exponent == 2) exponent = corners;
    if (rect.w <= 0 || rect.h <= 0) return;
    if (angle == 0 && exponent == 2 && backdropScale == 1 && tint.a == 1 &&
        (shine == 0 || (tint.r == 255 && tint.g == 255 && tint.b == 255))) {
        fill(rect, radius, tint);
        return;
    }
    radius = std::clamp(radius, 0.f, std::min(rect.w, rect.h) / 2);
    const float cosine = std::cos(angle), sine = std::sin(angle);
    const float spreadX = rect.w * std::abs(cosine) + rect.h * std::abs(sine);
    const float spreadY = rect.h * std::abs(cosine) + rect.w * std::abs(sine);
    const Rect envelope{rect.cx() - spreadX / 2, rect.cy() - spreadY / 2, spreadX, spreadY};
    const auto region = pixelRect(envelope, limit, scale, width, height);
    if (region.right <= region.left || region.bottom <= region.top) return;

    const float dispersion = .2f * split;
    int margin = static_cast<int>(std::ceil((std::abs(depth * bend) * (1 + std::abs(dispersion)) + blur * 3.f + 2.f) * scale));
    if (zoom < 1) margin += static_cast<int>(std::ceil(std::max(rect.w, rect.h) * (1 / zoom - 1) * scale));
    // What's behind it is only what's within the clip, as a backdrop filter reads only what's drawn
    // in its backdrop root: blurred and bent past that edge, it takes the edge's own pixels again.
    const auto within = pixelRect(limit, limit, scale, width, height);
    const int left = std::max(within.left, region.left - margin), top = std::max(within.top, region.top - margin);
    const int cols = std::min(within.right, region.right + margin) - left;
    const int rows = std::min(within.bottom, region.bottom + margin) - top;
    const int outWidth = region.right - region.left, outHeight = region.bottom - region.top;
    const auto parameters = std::array{rect.x, rect.y, rect.w, rect.h, radius, tint.r, tint.g, tint.b, tint.a,
        blur, depth, bend, split, zoom, shine, saturation, backdropScale, angle, exponent, gain, scale,
        static_cast<float>(rim), float(region.left), float(region.top), float(outWidth), float(outHeight),
        float(left), float(top), float(cols), float(rows)};
    GlassFrame* frame = nullptr;
    if (static_cast<size_t>(outWidth) * outHeight >= 4096) {
        for (auto& saved : glassFrames) {
            if (saved.backdrop.empty() || saved.parameters != parameters) continue;
            frame = &saved;
            bool sameBackdrop = true;
            for (int row = 0; row < rows && sameBackdrop; ++row) {
                const auto current = buffer.data() + static_cast<size_t>(top + row) * width + left;
                const auto previous = saved.backdrop.data() + static_cast<size_t>(row) * cols;
                sameBackdrop = std::equal(current, current + cols, previous);
            }
            if (!sameBackdrop) break;
            for (int row = 0; row < outHeight; ++row) {
                const auto source = saved.pixels.data() + static_cast<size_t>(row) * outWidth;
                const auto destination = buffer.data() + static_cast<size_t>(region.top + row) * width + region.left;
                std::copy_n(source, outWidth, destination);
            }
            return;
        }
        if (!frame) frame = &glassFrames[nextGlass++ % glassFrames.size()];
    }
    std::vector<std::uint32_t> source(static_cast<size_t>(cols) * rows);
    for (int row = 0; row < rows; ++row) {
        const auto begin = buffer.begin() + static_cast<size_t>(top + row) * width + left;
        std::copy_n(begin, cols, source.begin() + static_cast<size_t>(row) * cols);
    }

    const auto at = [&](const std::vector<std::uint32_t>& image, float x, float y) {
        x = std::clamp(x * scale - left - .5f, 0.f, float(cols - 1));
        y = std::clamp(y * scale - top - .5f, 0.f, float(rows - 1));
        const int ix = int(x), iy = int(y);
        const int nextX = std::min(ix + 1, cols - 1), nextY = std::min(iy + 1, rows - 1);
        const auto a = mix(rgb(image[iy * cols + ix]), rgb(image[iy * cols + nextX]), x - ix);
        const auto b = mix(rgb(image[nextY * cols + ix]), rgb(image[nextY * cols + nextX]), x - ix);
        return mix(a, b, y - iy);
    };

    const float round = std::clamp(std::max(radius, depth), 0.f, std::min(rect.w, rect.h) / 2);
    const float maximumFrost = std::abs(depth * bend * dispersion) / 7.5f;
    const auto frosted = blur * scale > .5f ? frostBackdrop(source, cols, rows, blur * scale * 1.25f) :
        std::vector<std::uint32_t>{};
    const auto spectralFrost = maximumFrost > std::max(blur, .5f / scale) ?
        frostBackdrop(source, cols, rows, maximumFrost * scale * 1.25f) : std::vector<std::uint32_t>{};
    const auto& backdrop = frosted.empty() ? source : frosted;

    for (int py = region.top; py < region.bottom; ++py) {
        const float y = (py + 0.5f) / scale;
        for (int px = region.left; px < region.right; ++px) {
            const float x = (px + 0.5f) / scale;
            const float localX = cosine * (x - rect.cx()) + sine * (y - rect.cy());
            const float localY = cosine * (y - rect.cy()) - sine * (x - rect.cx());
            const float distance = edge(rect, radius, rect.cx() + localX, rect.cy() + localY, exponent);
            const float coverage = unit(.5f - distance * scale);
            if (coverage == 0) continue;

            const float qx = std::abs(localX) - rect.w / 2 + round;
            const float qy = std::abs(localY) - rect.h / 2 + round;
            float localNx = float(qx > qy);
            float localNy = float(qx <= qy);
            if (qx > 0 && qy > 0) {
                const float most = std::max(qx, qy);
                const float facingX = exponent == 2 ? qx : std::pow(qx / most, exponent - 1);
                const float facingY = exponent == 2 ? qy : std::pow(qy / most, exponent - 1);
                const float length = std::hypot(facingX, facingY);
                localNx = facingX / length;
                localNy = facingY / length;
            }

            localNx = std::copysign(localNx, localX);
            localNy = std::copysign(localNy, localY);
            const float nx = cosine * localNx - sine * localNy;
            const float ny = sine * localNx + cosine * localNy;
            const float fraction = unit(-distance / std::max(depth, .001f));
            const float pull = depth * bend * (1 - std::sqrt((2 - fraction) * fraction));
            const float ox = rect.cx() + (x - rect.cx()) / zoom - nx * pull;
            const float oy = rect.cy() + (y - rect.cy()) / zoom - ny * pull;
            const float spread = pull * dispersion;
            Color color = tint.alpha(1);
            if (tint.a < 1) {
                // Match the Web optics shader's wavelength weights and color finish.
                if (std::abs(spread * scale) < .2f) color = at(backdrop, ox, oy);
                else {
                    const float frost = spectralFrost.empty() ? 0 : unit((std::abs(spread) / 7.5f - blur) /
                                                                            (maximumFrost - blur));
                    const auto read = [&](float offset) {
                        const float sx = ox + nx * spread * offset, sy = oy + ny * spread * offset;
                        const auto sampled = at(backdrop, sx, sy);
                        return frost > 0 ? mix(sampled, at(spectralFrost, sx, sy), frost) : sampled;
                    };
                    const auto a = read(1), b = read(.6667f), c = read(.3333f), d = read(0);
                    const auto e = read(-.3333f), f = read(-.6667f), g = read(-1);
                    color = {(a.r + b.r * .6667f + c.r * .3333f) * .5f,
                             (b.g * .3333f + c.g * .6667f + d.g + e.g * .6667f + f.g * .3333f) / 3,
                             (e.b * .3333f + f.b * .6667f + g.b) * .5f, 1};
                }
                color.r = std::min(255.f, color.r * gain);
                color.g = std::min(255.f, color.g * gain);
                color.b = std::min(255.f, color.b * gain);
                const float gray = .2126f * color.r + .7152f * color.g + .0722f * color.b;
                color = mix({gray, gray, gray, 1}, color, saturation);
                color = mix({std::clamp(color.r, 0.f, 255.f), std::clamp(color.g, 0.f, 255.f),
                             std::clamp(color.b, 0.f, 255.f), 1}, tint, tint.a);
            }
            const float light = rimLight(rim, distance, nx, ny, std::min(rect.w, rect.h), shine);
            blend(px, py, mix(color, rgb(0xffffff), light).alpha(1), coverage * backdropScale);
        }
    }
    if (frame) {
        frame->parameters = parameters;
        frame->backdrop = std::move(source);
        frame->pixels.resize(static_cast<size_t>(outWidth) * outHeight);
        for (int row = 0; row < outHeight; ++row) {
            const auto current = buffer.data() + static_cast<size_t>(region.top + row) * width + region.left;
            std::copy_n(current, outWidth, frame->pixels.data() + static_cast<size_t>(row) * outWidth);
        }
    }
}


std::vector<std::uint32_t> Paint::grab(Rect rect) const {
    const auto area = pixelRect(rect, bounds(), scale, width, height);
    std::vector<std::uint32_t> out;
    out.reserve(static_cast<size_t>(std::max(0, area.right - area.left)) * std::max(0, area.bottom - area.top));
    for (int y = area.top; y < area.bottom; ++y) {
        out.insert(out.end(), buffer.begin() + static_cast<size_t>(y) * width + area.left,
                   buffer.begin() + static_cast<size_t>(y) * width + area.right);
    }
    return out;
}

namespace {

// A Gaussian blur of a premultiplied-free RGB image, as three box blurs.
void blurred(std::vector<float>& image, int w, int h, float sigma) {
    if (sigma < .3f) return;
    const int boxes = 3;
    const float ideal = std::sqrt(12 * sigma * sigma / boxes + 1);
    int lower = static_cast<int>(std::floor(ideal));
    if (lower % 2 == 0) --lower;
    const int upper = lower + 2;
    const int lowerCount = static_cast<int>(std::round((12 * sigma * sigma - boxes * lower * lower - 4 * boxes * lower - 3 * boxes) / (-4 * lower - 4)));
    std::vector<float> line;
    for (int pass = 0; pass < boxes; ++pass) {
        const int radius = ((pass < lowerCount ? lower : upper) - 1) / 2;
        for (int axis = 0; axis < 2; ++axis) {
            const int length = axis ? h : w, lines = axis ? w : h;
            line.resize(static_cast<size_t>(length) * 3);
            for (int l = 0; l < lines; ++l) {
                const auto at = [&](int i) -> float* {
                    i = std::clamp(i, 0, length - 1);
                    return &image[(axis ? static_cast<size_t>(i) * w + l : static_cast<size_t>(l) * w + i) * 3];
                };
                float sum[3] = {0, 0, 0};
                for (int i = -radius - 1; i < radius; ++i) for (int c = 0; c < 3; ++c) sum[c] += at(i)[c];
                for (int i = 0; i < length; ++i) {
                    for (int c = 0; c < 3; ++c) {
                        sum[c] += at(i + radius)[c] - at(i - radius - 1)[c];
                        line[static_cast<size_t>(i) * 3 + c] = sum[c] / (2 * radius + 1);
                    }
                }
                for (int i = 0; i < length; ++i) for (int c = 0; c < 3; ++c) at(i)[c] = line[static_cast<size_t>(i) * 3 + c];
            }
        }
    }
}

}

void Paint::soften(Rect band, bool foot, const std::vector<std::uint32_t>& behind) {
    const auto area = pixelRect(band, bounds(), scale, width, height);
    const int w = area.right - area.left, h = area.bottom - area.top;
    if (w <= 0 || h <= 0 || behind.size() != static_cast<size_t>(w) * h) return;
    // Glisse's ScrollEdges: blurs of 0.15, 0.34, 0.6 and all of a quarter of the
    // band's depth (12px at most), each over less of it, then faded from 0.4 at its edge.
    constexpr std::array<std::array<float, 2>, 4> stages{{{.15f, 1}, {.34f, .8f}, {.6f, .6f}, {1, .4f}}};
    const float most = std::min(12.f, band.h * .25f) * scale;
    const int reach = static_cast<int>(std::ceil(most * 3));
    // What's blurred reaches past the band, into what the view holds beyond it.
    const int top = foot ? std::max(0, area.top - reach) : area.top;
    const int bottom = foot ? area.bottom : std::min(height, area.bottom + reach);
    const int rows = bottom - top;
    std::vector<float> source(static_cast<size_t>(w) * rows * 3);
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto pixel = buffer[static_cast<size_t>(top + y) * width + area.left + x];
            float* to = &source[(static_cast<size_t>(y) * w + x) * 3];
            to[0] = float((pixel >> 16) & 255); to[1] = float((pixel >> 8) & 255); to[2] = float(pixel & 255);
        }
    }
    std::vector<float> result(source), layer;
    const auto depth = [&](int y) {
        const float from = foot ? float(area.bottom - (top + y) - .5f) : float(top + y - area.top + .5f);
        return std::clamp(from / std::max(1.f, float(h)), 0.f, 1.f);
    };
    for (const auto& [share, end] : stages) {
        layer = source;
        blurred(layer, w, rows, most * share);
        for (int y = 0; y < rows; ++y) {
            const float t = depth(y);
            const float ramp = t <= end - .4f ? 1 : t >= end ? 0 : (end - t) / .4f;
            if (ramp <= 0) continue;
            for (size_t i = static_cast<size_t>(y) * w * 3; i < static_cast<size_t>(y + 1) * w * 3; ++i) {
                result[i] += (layer[i] - result[i]) * ramp;
            }
        }
    }
    for (int y = area.top; y < area.bottom; ++y) {
        const float t = depth(y - top);
        const float mask = t < .6f ? .4f + t / .6f * .1f : t < .85f ? .5f + (t - .6f) / .25f * .3f : .8f + (t - .85f) / .15f * .2f;
        for (int x = 0; x < w; ++x) {
            const auto under = behind[static_cast<size_t>(y - area.top) * w + x];
            const float* over = &result[(static_cast<size_t>(y - top) * w + x) * 3];
            const auto channel = [&](int shift, float value) {
                const float base = float((under >> shift) & 255);
                return static_cast<std::uint32_t>(std::clamp(base + (value - base) * mask, 0.f, 255.f) + .5f) << shift;
            };
            buffer[static_cast<size_t>(y) * width + area.left + x] =
                0xff000000u | channel(16, over[0]) | channel(8, over[1]) | channel(0, over[2]);
        }
    }
}


void Paint::frost(Rect rect, float sigma, float clear) {
    const auto area = pixelRect(rect, limit, scale, width, height);
    const int w = area.right - area.left, h = area.bottom - area.top;
    if (w <= 0 || h <= 0) return;
    // What's under the bottom of the band is read too, so the blur doesn't brighten its foot.
    const int reach = static_cast<int>(std::ceil(sigma * scale * 3));
    const int rows = std::min(height, area.bottom + reach) - area.top;
    std::vector<float> image(static_cast<size_t>(w) * rows * 3);
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto pixel = buffer[static_cast<size_t>(area.top + y) * width + area.left + x];
            float* to = &image[(static_cast<size_t>(y) * w + x) * 3];
            to[0] = float((pixel >> 16) & 255); to[1] = float((pixel >> 8) & 255); to[2] = float(pixel & 255);
        }
    }
    blurred(image, w, rows, sigma * scale);
    for (int y = 0; y < h; ++y) {
        const float t = (y + .5f) / (rect.h * scale);
        const float mask = std::clamp(1 - t / clear, 0.f, 1.f);
        if (mask <= 0) continue;
        for (int x = 0; x < w; ++x) {
            auto& pixel = buffer[static_cast<size_t>(area.top + y) * width + area.left + x];
            const float* over = &image[(static_cast<size_t>(y) * w + x) * 3];
            const auto channel = [&](int shift, float value) {
                const float base = float((pixel >> shift) & 255);
                return static_cast<std::uint32_t>(std::clamp(base + (value - base) * mask, 0.f, 255.f) + .5f) << shift;
            };
            pixel = 0xff000000u | channel(16, over[0]) | channel(8, over[1]) | channel(0, over[2]);
        }
    }
}

}
