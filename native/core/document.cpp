// A page of the showcase, laid out as the Web React site lays out its article:
// the same blocks in the same order, with site.css's sizes, margins and colours.
#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <sstream>

namespace liquidui {

namespace {

// site.css: body 15px/1.65, code 0.87em, .code pre 13px/1.6 (its code 0.87em), .props 14px.
constexpr float bodySize = 15, bodyLine = 24.75f;
constexpr float codeScale = .87f;
constexpr float preSize = 13 * codeScale, preLine = 20.8f, prePadX = 18, prePadY = 16;
// Where a highlighted line's baseline lies in its 20.8px line box: the pre's
// own monospace strut sets it, 13px under the line's top in Chromium.
constexpr float preBaseline = 13;

Color tokenColor(Token kind, bool dark) {
    // site.css --sh-* (light, then dark).
    switch (kind) {
        case Token::Class: return dark ? rgb(0xc4b5fd) : rgb(0x7c3aed);
        case Token::Identifier: return dark ? rgb(0xe4e4e7) : rgb(0x18181b);
        case Token::Sign: return dark ? rgb(0xa1a1aa) : rgb(0x71717a);
        case Token::Property: return dark ? rgb(0x7dd3fc) : rgb(0x0369a1);
        case Token::Entity: return dark ? rgb(0x5eead4) : rgb(0x0f766e);
        case Token::JsxLiterals: return dark ? rgb(0xe4e4e7) : rgb(0x18181b);
        case Token::String: return dark ? rgb(0x86efac) : rgb(0x15803d);
        case Token::Keyword: return dark ? rgb(0xf9a8d4) : rgb(0xbe185d);
        case Token::Comment: return dark ? rgb(0x6b6b70) : rgb(0xa1a1aa);
        default: return palette(dark).foreground;
    }
}

float rounded(float value) { return std::floor(value + .5f); }

}

float Showcase::width(std::string_view value, float size, Face face, float tracking) {
    std::string key;
    key.reserve(value.size() + 16);
    key.append(reinterpret_cast<const char*>(&size), sizeof size);
    key.push_back(static_cast<char>(face));
    key.append(reinterpret_cast<const char*>(&tracking), sizeof tracking);
    key.append(value);
    if (const auto found = widths.find(key); found != widths.end()) return found->second;
    if (widths.size() > 20000) widths.clear();
    return widths[key] = paint.measure(value, size, face, tracking);
}

// Spans broken into words and the spaces between them, each as wide as it's drawn.
std::vector<Showcase::Word> Showcase::words(const Span* spans, int count, float size, Face face) {
    std::vector<Word> out;
    for (int s = 0; s < count; ++s) {
        const auto& span = spans[s];
        const bool code = span.style & InlineCode;
        const float fontSize = code ? size * codeScale : size;
        const Face fontFace = code ? Monospace : face;
        std::string_view rest = span.text;
        const auto first = out.size();
        while (!rest.empty()) {
            const bool space = rest.front() == ' ';
            size_t end = 0;
            while (end < rest.size() && (rest[end] == ' ') == space) ++end;
            if (!space) {
                // A line may break after a hyphen between letters (as --lg-glass- / dispersion), as Chromium's breaker does.
                for (size_t i = 1; i + 1 < end; ++i) {
                    const auto before = static_cast<unsigned char>(rest[i - 1]), after = static_cast<unsigned char>(rest[i + 1]);
                    if (rest[i] == '-' && std::isalnum(before) && std::isalpha(after)) {
                        end = i + 1;
                        break;
                    }
                }
            }
            const auto piece = space ? std::string_view(" ") : rest.substr(0, end);
            // Spaces fold into one, and none follows another across spans.
            if (!(space && !out.empty() && out.back().space)) {
                out.push_back({piece, s, span.style, span.link, width(piece, fontSize, fontFace), space, false, false});
            }
            rest.remove_prefix(end);
        }
        if (code && !(span.style & InlineBare) && out.size() > first) {
            // A code span's 5px padding and 1px border, at its start and its end.
            out[first].start = true;
            out[first].width += 6;
            out.back().end = true;
            out.back().width += 6;
        }
    }
    return out;
}

namespace {

// Where a run of words breaks into lines within `room`: each line as far as it goes, and then, as
// text-wrap: pretty has Chromium do (.page p), a last line of one word alone mended: the last four
// lines broken again as evenly as they go with more than that word on the last.
template <class Item>
std::vector<std::pair<size_t, size_t>> breakLines(const std::vector<Item>& list, float room, bool pretty) {
    std::vector<std::pair<size_t, size_t>> lines;
    size_t at = 0;
    while (at < list.size()) {
        while (at < list.size() && list[at].space) ++at;
        if (at >= list.size()) break;
        size_t end = at;
        float used = 0;
        while (end < list.size()) {
            const float next = used + list[end].width;
            if (!list[end].space && next > room + .01f && end > at) break;
            used = next;
            ++end;
        }
        lines.push_back({at, end});
        at = end;
    }
    const auto words = [&](size_t from, size_t to) {
        int count = 0;
        for (size_t i = from; i < to; ++i) count += !list[i].space && (i == from || list[i - 1].space);
        return count;
    };
    if (!pretty || lines.size() < 2 || words(lines.back().first, lines.back().second) != 1) return lines;
    const size_t first = lines.size() > 4 ? lines.size() - 4 : 0, base = lines[first].first, n = list.size();
    std::vector<double> best(n + 1, 1e30);
    std::vector<size_t> from(n + 1, n + 1);
    best[base] = 0;
    const auto width = [&](size_t s, size_t e) {
        float w = 0;
        size_t last = e;
        while (last > s && list[last - 1].space) --last;
        for (size_t i = s; i < last; ++i) w += list[i].width;
        return w;
    };
    for (size_t e = base + 1; e <= n; ++e) {
        if (e < n && (list[e].space || !list[e - 1].space)) continue;
        for (size_t s = e; s-- > base;) {
            if (best[s] >= 1e30 || list[s].space || (s > base && !list[s - 1].space)) continue;
            const float w = width(s, e);
            if (w > room + .01f && words(s, e) > 1) break;
            const double cost = e == n ? (words(s, e) == 1 ? 1e12 : 0) : double(room - w) * (room - w);
            if (best[s] + cost < best[e]) best[e] = best[s] + cost, from[e] = s;
        }
    }
    if (from[n] > n) return lines;
    std::vector<std::pair<size_t, size_t>> tail;
    for (size_t e = n; e > base; e = from[e]) tail.insert(tail.begin(), {from[e], e});
    lines.resize(first);
    lines.insert(lines.end(), tail.begin(), tail.end());
    return lines;
}

}

float Showcase::richText(const Span* spans, int count, Rect box, float size, float lineHeight, Color color,
                         Face face, bool draw, float* widest, bool pretty) {
    const auto p = palette(dark());
    auto list = words(spans, count, size, face);
    float y = box.y, longest = 0;
    // A line box is as deep as the line height in Chromium's layout units, 64ths of a pixel.
    const float advance = std::floor(lineHeight * 64) / 64;
    for (const auto& [at, end] : breakLines(list, box.w, pretty)) {
        size_t last = end;
        while (last > at && list[last - 1].space) --last;
        float lineWidth = 0;
        for (size_t i = at; i < last; ++i) lineWidth += list[i].width;
        longest = std::max(longest, lineWidth);
        if (draw && y + lineHeight >= paint.clipping().y && y <= paint.clipping().bottom()) {
            const float baseline = cssBaseline(y, size, lineHeight);
            const float small = size * codeScale;
            float x = box.x;
            for (size_t i = at; i < last;) {
                const auto& word = list[i];
                if (word.style & InlineCode) {
                    // One pill for the code span's words on this line.
                    size_t stop = i;
                    float fragment = 0;
                    while (stop < last && list[stop].span == word.span) fragment += list[stop++].width;
                    const float ascent = rounded(1.005f * small), descent = rounded(.295f * small);
                    const Rect pill{x, baseline - ascent - 3, fragment, ascent + descent + 6};
                    const bool bare = word.style & InlineBare;
                    if (!bare) {
                        paint.fill(pill, 5, p.code);
                        paint.outline(pill, 5, 1, p.line);
                    }
                    for (size_t k = i; k < stop; ++k) {
                        const auto& piece = list[k];
                        const float left = x + (piece.start ? 6 : 0);
                        if (!piece.space) paint.text(piece.text, left, baseline, small, bare ? p.muted : color, Monospace);
                        x += piece.width;
                    }
                    if (word.style & InlineLink) {
                        paint.fill({pill.x, baseline + rounded(size * .1f), x - pill.x, std::max(1.f, rounded(size * .05f))}, 0, color);
                    }
                    if (word.link) hit(Action::Link, -1, 0, {pill.x, y, x - pill.x, lineHeight}, word.link);
                    i = stop;
                    continue;
                }
                if (!word.space) paint.text(word.text, x, baseline, size, color, face);
                if (word.style & InlineLink) {
                    // Underlined as Geist's post table has it: 0.1em under, 0.05em thick.
                    paint.fill({x, baseline + rounded(size * .1f), word.width, std::max(1.f, rounded(size * .05f))}, 0, color);
                    if (word.link && !word.space) hit(Action::Link, -1, 0, {x, y, word.width, lineHeight}, word.link);
                }
                x += word.width;
                ++i;
            }
        }
        y += advance;
    }
    if (widest) *widest = longest;
    return y - box.y;
}

void Showcase::contentWidths(const Span* spans, int count, float size, Face face, float& least, float& most) {
    const auto list = words(spans, count, size, face);
    float line = 0;
    for (const auto& word : list) {
        if (!word.space) least = std::max(least, word.width);
        line += word.width;
    }
    most = std::max(most, line);
}

float Showcase::code(const Line* lines, int count, std::string_view source, int demo, int item, Rect box, bool framed) {
    const auto p = palette(dark());
    const float height = 2 * prePadY + count * preLine + (framed ? 2 : 0);
    const Rect area{box.x, box.y, box.w, height};
    if (area.bottom() < paint.clipping().y || area.y > paint.clipping().bottom()) return height;
    if (framed) {
        paint.fill(area, 12, p.code);
        paint.outline(area, 12, 1, p.line);
    } else {
        paint.fill(area, 0, p.code);
    }
    const float edge = framed ? 1 : 0;
    const auto held = paint.clip(area.inset(edge, edge));
    for (int l = 0; l < count; ++l) {
        const float top = area.y + edge + prePadY + l * preLine;
        if (top + preLine < paint.clipping().y || top > paint.clipping().bottom()) continue;
        float x = area.x + edge + prePadX;
        for (int s = 0; s < lines[l].count; ++s) {
            const auto& span = lines[l].spans[s];
            const auto kind = static_cast<Token>(span.style);
            if (kind != Token::Space) paint.text(span.text, x, top + preBaseline, preSize, tokenColor(kind, dark()), Monospace);
            x += width(span.text, preSize, Monospace);
        }
    }
    // Copy shows while the pointer is over the block, or while it has the keyboard's focus.
    const int copyItem = demo < 0 ? static_cast<int>(copyBlocks.size()) : item;
    if (demo < 0) copyBlocks.push_back(source);
    const bool copied = demo >= 0 ? demos[demo].copied : copiedBlock == copyItem && now < copiedUntil;
    const std::string_view label = copied ? "Copied" : "Copy";
    const Rect copy{area.right() - edge - 8 - (width(label, 12) + 20), area.y + edge + 8, width(label, 12) + 20, 27.8f};
    const bool focused = focus && focus->action == Action::Copy && focus->demo == demo && focus->item == copyItem && keyboardFocus;
    auto& shown = copyShown[(static_cast<long long>(demo) << 32) ^ static_cast<unsigned>(copyItem)];
    shown.to(area.contains(hoverX, hoverY) || focused ? 1 : 0, now, .15, ease, false);
    moving |= shown.step(now);
    if (const float alpha = float(shown.value); alpha > 0) {
        paint.fill(copy, 7, p.background.alpha(p.background.a * alpha));
        paint.outline(copy, 7, 1, p.line.alpha(p.line.a * alpha));
        paint.text(label, copy.x + 10, cssBaseline(copy.y + 4, 12, 19.8f), 12, p.muted.alpha(p.muted.a * alpha));
    }
    paint.restore(held);
    hit(Action::Copy, demo, copyItem, copy, "Copy code");
    return height;
}

float Showcase::settings(int index, float x, float y, float width) {
    // .lens-settings: a grid of three (two on a phone), 6px between rows, each its name over a slider.
    const auto p = palette(dark());
    auto& demo = demos[index];
    const bool phone = paint.bounds().w <= 760;
    const int cols = phone ? 2 : 3;
    const float gap = phone ? 20 : 28;
    const float w = (width - (cols - 1) * gap) / cols;
    const float row = 21.45f + 40;
    const auto label = [&](std::string_view name, std::string_view value, float left, float top) {
        const float baseline = cssBaseline(top, 13, 21.45f);
        paint.text(name, left, baseline, 13, p.foreground, Medium);
        paint.text(value, left + w - this->width(value, 13), baseline, 13, p.muted);
    };
    if (std::string_view(demo.spec->id) == "corners") {
        std::ostringstream amount;
        amount << std::fixed << std::setprecision(2) << 1 + demo.values[0];
        const std::string shape = demo.values[0] <= 0 ? "round" : demo.values[0] >= 1 ? "squircle" : "superellipse(" + amount.str() + ")";
        label("Squircle", shape, x, y);
        slider({x, y + 21.45f, w, 40}, index, 0, "Squircle", 0, 1, .05f);
        return row;
    }
    const std::array<std::string_view, 6> names{"Size", "Depth", "Bend", "Dispersion", "Zoom", "Frost"};
    const std::array<float, 6> min{80, .05f, -1, 0, 1, 0};
    const std::array<float, 6> max{240, 1, 3, 3, 2, 12};
    const std::array<float, 6> step{2, .01f, .05f, .05f, .01f, .5f};
    for (int i = 0; i < 6; ++i) {
        const float left = x + (i % cols) * (w + gap);
        const float top = y + static_cast<float>(i / cols) * (row + 6);
        std::ostringstream value;
        value << std::fixed << std::setprecision(i == 0 ? 0 : i == 5 ? 1 : 2) << demo.values[i];
        label(names[i], value.str(), left, top);
        slider({left, top + 21.45f, w, 40}, index, i, names[i], min[i], max[i], step[i]);
    }
    const int rows = (6 + cols - 1) / cols;
    return rows * row + (rows - 1) * 6;
}

float Showcase::table(const Section& block, float x, float y, float width) {
    const auto p = palette(dark());
    const int columns = block.columns;
    const auto cell = [&](int row, int column) -> const Cell& { return block.cells[row * columns + column]; };
    // Each cell's text is 14px (its note 13.5px, a head 13px): a column is as wide as
    // its widest cell wants, given a share of what's left in proportion to how far each could still grow.
    std::vector<float> least(columns, 0), most(columns, 0);
    for (int c = 0; c < columns; ++c) {
        float headLeast = 0, headMost = 0;
        contentWidths(cell(0, c).spans, cell(0, c).count, 13, Medium, headLeast, headMost);
        least[c] = headLeast;
        most[c] = headMost;
        for (int r = 1; r <= block.count; ++r) {
            const auto& item = cell(r, c);
            contentWidths(item.spans, item.count, 14, Regular, least[c], most[c]);
            contentWidths(item.note, item.noteCount, 13.5f, Regular, least[c], most[c]);
        }
        least[c] += 28;
        most[c] += 28;
    }
    const float inner = width - 2;
    float sumLeast = 0, sumMost = 0;
    for (int c = 0; c < columns; ++c) { sumLeast += least[c]; sumMost += most[c]; }
    std::vector<float> widths(columns);
    for (int c = 0; c < columns; ++c) {
        if (sumMost <= inner) widths[c] = most[c] + (inner - sumMost) * (sumMost > 0 ? most[c] / sumMost : 0);
        else if (sumLeast >= inner) widths[c] = least[c];
        else widths[c] = least[c] + (most[c] - least[c]) * (inner - sumLeast) / std::max(1.f, sumMost - sumLeast);
    }
    const float tableWidth = std::accumulate(widths.begin(), widths.end(), 0.f);
    const bool props = columns == 3;

    // Measure the rows, then draw them.
    // Borders collapse: the head is its 9px above and below its 13px line (21.45, in 64ths), and
    // each row's line over it is the row's own.
    const float headHeight = 9 + std::floor(21.45f * 64) / 64 + 9;
    std::vector<float> heights(block.count);
    for (int r = 0; r < block.count; ++r) {
        float tallest = 0;
        for (int c = 0; c < columns; ++c) {
            const auto& item = cell(r + 1, c);
            float h = item.count ? richText(item.spans, item.count, {0, 0, widths[c] - 28, 0}, 14, 23.1f, p.foreground, Regular, false, nullptr, false) : 0;
            if (item.noteCount) h += 3 + richText(item.note, item.noteCount, {0, 0, widths[c] - 28, 0}, 13.5f, 22.275f, p.muted, Regular, false);
            tallest = std::max(tallest, h);
        }
        heights[r] = 1 + 11 + tallest + 11;
    }
    const float height = 2 + headHeight + std::accumulate(heights.begin(), heights.end(), 0.f);
    const Rect frame{x, y, width, height};
    if (frame.bottom() < paint.clipping().y || frame.y > paint.clipping().bottom()) return height;

    const auto held = paint.clip(frame.inset(1, 1));
    paint.fill({x + 1, y + 1, std::max(inner, tableWidth), headHeight}, 0, p.subtle);
    float left = x + 1;
    for (int c = 0; c < columns; ++c) {
        paint.text(cell(0, c).spans[0].text, left + 14, cssBaseline(y + 1 + 9, 13, 21.45f), 13, p.muted, Medium);
        left += widths[c];
    }
    float top = y + 1 + headHeight;
    for (int r = 0; r < block.count; ++r) {
        paint.fill({x + 1, top, std::max(inner, tableWidth), 1}, 0, p.line);
        left = x + 1;
        for (int c = 0; c < columns; ++c) {
            const auto& item = cell(r + 1, c);
            const Rect content{left + 14, top + 12, widths[c] - 28, 0};
            float h = 0;
            if (item.count) {
                // The type column's code is muted, without a pill.
                std::vector<Span> styled(item.spans, item.spans + item.count);
                if (props && c == 1) for (auto& span : styled) if (span.style & InlineCode) span.style |= InlineBare;
                h = richText(styled.data(), item.count, content, 14, 23.1f, p.foreground, Regular, true, nullptr, false);
            }
            if (item.noteCount) {
                richText(item.note, item.noteCount, {content.x, content.y + h + 3, content.w, 0}, 13.5f, 22.275f, p.muted, Regular, true);
            }
            left += widths[c];
        }
        top += heights[r];
    }
    paint.restore(held);
    paint.outside(frame, 12, p.background);
    paint.outline(frame, 12, 1, p.line);
    return height;
}

float Showcase::pageContent(float x, float y, float width) {
    const auto p = palette(dark());
    const auto& active = pages[page];
    const bool phone = paint.bounds().w <= 760;

    // .page h1 and .lead.
    paint.text(active.title, x, cssBaseline(y, 32, 36.8f), 32, p.foreground, Semibold, -.035f * 32);
    y += 36.8f + 10;
    const Span lead{active.lead, 0, nullptr};
    y += richText(&lead, 1, {x, y, width, 0}, 17, 26.35f, p.muted, Regular, true);
    float margin = 28;

    // Each block's own margins, which collapse into the larger of two that meet.
    const auto place = [&](float top, float bottom) {
        y += std::max(margin, top);
        margin = bottom;
    };
    Block before = Block::Heading;
    for (int b = 0; b < active.blockCount; ++b) {
        const auto& block = active.blocks[b];
        switch (block.kind) {
            case Block::Heading:
            case Block::Subheading: {
                const bool second = block.kind == Block::Heading;
                const float size = second ? 20 : 16, line = size * 1.65f;
                place(second ? 44 : 28, second ? 12 : 8);
                paint.text(block.text, x, cssBaseline(y, size, line), size, p.foreground, Bold, (second ? -.02f : -.01f) * size);
                y += line;
                if (second) {
                    paint.fill({x, y + 8, width, 1}, 0, p.line);
                    y += 9;
                }
                break;
            }
            case Block::Paragraph:
                place(15, 15);
                y += richText(block.lines[0].spans, block.lines[0].count, {x, y, width, 0}, bodySize, bodyLine, p.foreground, Regular, true);
                break;
            case Block::List:
                place(15, 15);
                for (int i = 0; i < block.count; ++i) {
                    if (i) y += 8;
                    const float baseline = cssBaseline(y, bodySize, bodyLine);
                    paint.fill({x + 20 - 14.6f - 2.5f, baseline - 5.7f - 2.5f, 5, 5}, 2.5f, p.foreground);
                    y += richText(block.lines[i].spans, block.lines[i].count, {x + 20, y, width - 20, 0}, bodySize, bodyLine, p.foreground, Regular, true);
                }
                break;
            case Block::Code:
            case Block::Plain:
                place(16, 16);
                y += code(block.lines, block.count, block.text, -1, 0, {x, y, width, 0}, true);
                break;
            case Block::Settings: {
                int next = b + 1;
                while (next < active.blockCount && active.blocks[next].kind != Block::Preview) ++next;
                place(before == Block::Paragraph ? 16 : 28, 16);
                if (next < active.blockCount) y += settings(active.blocks[next].example, x, y, width);
                break;
            }
            case Block::Preview:
                place(16, 24);
                y = preview(block.example, x, y, width);
                break;
            case Block::Table:
                place(16, 16);
                y += table(block, x, y, width);
                break;
        }
        before = block.kind;
    }

    // .pager: 64px under the article, a line and then its two links.
    y += std::max(margin, 64.f);
    paint.fill({x, y, width, 1}, 0, p.line);
    const float line = y + 21;
    const float baseline = cssBaseline(line, 14, 23.1f);
    if (active.previous >= 0) {
        const float w = this->width(active.previousLabel, 14, Medium);
        paint.text(active.previousLabel, x, baseline, 14, p.foreground, Medium);
        if (hoverX >= x && hoverX < x + w && hoverY >= line && hoverY < line + 23.1f) {
            paint.fill({x, baseline + 1, w, 1}, 0, p.foreground);
        }
        hit(Action::Page, -1, active.previous, {x, line, w, 23.1f}, active.previousLabel);
    }
    if (active.next >= 0) {
        const float w = this->width(active.nextLabel, 14, Medium);
        paint.text(active.nextLabel, x + width - w, baseline, 14, p.foreground, Medium);
        if (hoverX >= x + width - w && hoverX < x + width && hoverY >= line && hoverY < line + 23.1f) {
            paint.fill({x + width - w, baseline + 1, w, 1}, 0, p.foreground);
        }
        hit(Action::Page, -1, active.next, {x + width - w, line, w, 23.1f}, active.nextLabel);
    }
    return line + 23.1f + (phone ? 64 : 80);
}

}
