#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace liquidui {

namespace {

constexpr std::string_view labels[]{"Ventura", "Sonoma", "iPadOS 26", "Sky", "Plain"};
constexpr float sidebarWidth = 248;
constexpr float headerHeight = 60;
constexpr double longPress = .48;

float sliderFraction(Rect box, float x) {
    return (x - box.x - sliderThumbWidth / 2) / std::max(1.f, box.w - sliderThumbWidth);
}

std::string lowercase(std::string_view value) {
    std::string result(value);
    for (char& letter : result) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    return result;
}

bool hasLens(const Demo& demo) {
    const std::string_view id = demo.spec->id;
    return id == "lens" || id == "glass-lens";
}

}

void Showcase::init() {
    if (initialized) return;
    initialized = true;
    navigate(0, false);
}

bool Showcase::go(std::string_view path, bool remember) {
    init();
    if (path == "/docs/backdrops") path = "/docs/components/glass";
    for (int i = 0; i < pageCount; ++i) {
        if (path != pages[i].path) continue;
        navigate(i, remember);
        return true;
    }
    return false;
}

void Showcase::navigate(int destination, bool remember) {
    if (destination < 0 || destination >= pageCount) return;
    if (remember && destination != page) history.push_back(page);
    page = destination;
    scroll = 0;
    previewScroll = 0;
    focus.reset();
    editor.reset();
    pressed.reset();
    mobileOpen = false;
    overlay = Popup::None;
    overlayDemo = -1;
    opening.to(0, true);
    demos.clear();
    for (int i = 0; i < pages[page].exampleCount; ++i) demos.emplace_back(pages[page].examples + i);
    copyBlocks.clear();
    moving = true;
}

void Showcase::setSystemTheme(bool isDark) {
    systemDark = isDark;
    moving = true;
}

void Showcase::setReducedMotion(bool reduce) {
    reduced = reduce;
    if (reduced) {
        for (auto& demo : demos) {
            demo.position.to(demo.position.target, true);
            demo.lift.to(demo.lift.target, true);
            demo.pick.to(demo.pick.target, true);
        }
        opening.to(opening.target, true);
        sidebarAmount.to(sidebarAmount.target, true);
    }
    moving = true;
}

void Showcase::show(Popup kind, int demo, Rect anchor) {
    overlay = kind;
    overlayDemo = demo;
    trigger = anchor;
    previewScroll = 0;
    opening.to(1, reduced);
    moving = true;
}

void Showcase::dismiss() {
    opening.to(0, reduced);
    editor.reset();
    focus.reset();
    moving = true;
}

void Showcase::adjust(const Hit& hit, float fraction) {
    auto& state = demos[hit.demo];
    const float raw = std::lerp(hit.lower, hit.upper, std::clamp(fraction, 0.f, 1.f));
    state.values[hit.item] = std::clamp(hit.lower + std::round((raw - hit.lower) / hit.step) * hit.step, hit.lower, hit.upper);
    moving = true;
}

const Hit* Showcase::segmentItem(const Hit& segment, int item) const {
    const float center = segment.box.cx() + (item - segment.item) * segment.box.w;
    const auto next = std::find_if(hits.rbegin(), hits.rend(), [&](const Hit& candidate) {
        return candidate.demo == segment.demo && candidate.action == segment.action &&
               candidate.segmentCount == segment.segmentCount && candidate.item == item &&
               candidate.box.contains(center, segment.box.cy());
    });
    return next == hits.rend() ? nullptr : &*next;
}

void Showcase::activate(const Hit& hit, float x, float y) {
    auto* state = hit.demo < 0 ? nullptr : &demos[hit.demo];
    const std::string_view id = state ? state->spec->id : "";
    if (hit.action != Action::Edit && hit.action != Action::Search && hit.action != Action::Clear) editor.reset();
    moving = true;
    switch (hit.action) {
        case Action::Page: navigate(hit.item); break;
        case Action::Tryouts: navigate(pageCount - 1); break;
        case Action::Back:
            if (!history.empty()) {
                const int back = history.back();
                history.pop_back();
                navigate(back, false);
            } else if (page != 0) navigate(0, false);
            break;
        case Action::Theme: chosenTheme = !dark(); break;
        case Action::Package: navigate(1); break;
        case Action::Project: url = "https://github.com/0kzh/glisse"; break;
        case Action::Credit: url = "https://kelvinzhang.com"; break;
        case Action::Sidebar: if (wide) sidebarOpen = !sidebarOpen; else mobileOpen = !mobileOpen; break;
        case Action::Tab:
            state->code = hit.item != 0;
            state->previewPick.to(hit.item, reduced);
            state->copied = false;
            break;
        case Action::Scene: state->scene = hit.item; break;
        case Action::Copy:
            if (state) {
                copy = state->spec->code;
                state->copied = true;
                state->loadingUntil = now + 1.2;
            } else if (hit.item >= 0 && hit.item < static_cast<int>(copyBlocks.size())) {
                copy = copyBlocks[hit.item];
            }
            break;
        case Action::Search: editor = hit; break;
        case Action::Edit:
            editor = hit;
            if (id == "combobox") show(Popup::Combo, hit.demo, hit.box);
            break;
        case Action::Clear:
            if (state) state->fields[hit.item].clear();
            else search.clear();
            break;
        case Action::Press: if (id == "spinner-button") state->loadingUntil = now + 1.4; break;
        case Action::Toggle:
            state->check[hit.item] = !state->check[hit.item];
            if (hit.item == 0) state->position.to(state->check[0] ? 1 : 0, reduced);
            if (hit.item == 2 && id == "checkbox") state->panel = 1;
            break;
        case Action::Slider:
            adjust(hit, sliderFraction(hit.box, x));
            break;
        case Action::Segment:
            state->selection = hit.item;
            state->pick.to(hit.item, reduced);
            if (id == "window" && hit.item == 1) show(Popup::Sheet, hit.demo, hit.box);
            if (id == "window" && hit.item == 2) show(Popup::Dialog, hit.demo, hit.box);
            break;
        case Action::Step:
            state->count = std::clamp(state->count + hit.item, 1, id == "modal-print" ? 99 : 10);
            break;
        case Action::Open:
            if (id.starts_with("sheet") || (id == "window" && hit.item == 1)) show(Popup::Sheet, hit.demo, hit.box);
            else if (id == "dialog" || id == "window") show(Popup::Dialog, hit.demo, hit.box);
            else if (id.starts_with("menu")) show(Popup::Menu, hit.demo, hit.box);
            else show(Popup::Modal, hit.demo, hit.box);
            break;
        case Action::Context: show(Popup::Menu, hit.demo, {x, y, 0, 0}); break;
        case Action::Choose:
            if (!hit.item) show(Popup::Select, hit.demo, hit.box);
            else {
                if (overlay == Popup::Select) state->selection = hit.item - 1;
                if (overlay == Popup::Combo) {
                    state->fields[0] = hit.label;
                    state->panel = 0;
                }
                dismiss();
            }
            break;
        case Action::Close:
            if (hit.label == "Copy link") copy = "https://deepshawn.github.io/LiquidUI/";
            dismiss();
            break;
        case Action::Option:
            if (hit.item == 10) state->panel ^= 1;
            else if (hit.item == 11) state->panel = std::min(state->panel + 1, 3);
            else if (hit.item == 12 && id == "sheet-snap") state->panel = (state->panel + 1) % 3;
            break;
        case Action::Lens:
        case Action::Scroll:
            break;
    }
}

void Showcase::pointer(LiquidUIPointer event, float x, float y, bool touch) {
    init();
    moving = true;
    const auto hovered = std::find_if(hits.rbegin(), hits.rend(), [&](const Hit& hit) { return hit.box.contains(x, y); });
    if (event == LUI_CONTEXT) {
        if (hovered != hits.rend() && hovered->action == Action::Context) activate(*hovered, x, y);
        return;
    }
    if (event == LUI_DOWN) {
        pressed = hovered == hits.rend() ? std::optional<Hit>{} : *hovered;
        touching = touch;
        scrollGesture = false;
        segmentDrag = false;
        touchX = x; touchY = y; previousY = y;
        downAt = now;
        repeatedAt = now + .43;
        keyboardFocus = false;
        if (!pressed) editor.reset();
        if (pressed && pressed->demo >= 0) {
            auto& demo = demos[pressed->demo];
            demo.pressedAction = pressed->action;
            demo.pressedItem = pressed->item;
            demo.pressedByTouch = touch;
            demo.lift.to(1, reduced);
            if (pressed->segmentCount > 0) {
                auto& spring = pressed->action == Action::Tab ? demo.previewPick : demo.pick;
                spring.to(pressed->item, reduced);
            }
        }
        return;
    }

    const auto segmentAt = [&] {
        const auto& item = *pressed;
        const float delta = (x - touchX) / std::max(1.f, item.box.w);
        return std::clamp(item.item + delta, 0.f, float(item.segmentCount - 1));
    };
    if (event == LUI_MOVE) {
        if (!pressed && !touching) return;
        const float dy = y - previousY, dx = x - touchX;
        const bool horizontal = std::abs(dx) > 6 && std::abs(dx) > std::abs(y - touchY);
        const bool onSegment = pressed && pressed->segmentCount > 0;
        if (onSegment && (horizontal || (!touch && std::abs(dx) > 6))) segmentDrag = true;
        const bool gesture = pressed && (pressed->action == Action::Lens || pressed->action == Action::Slider ||
            segmentDrag || (pressed->action == Action::Toggle && horizontal));
        if (gesture && !scrollGesture) {
            auto& state = demos[pressed->demo];
            if (pressed->action == Action::Slider) adjust(*pressed, sliderFraction(pressed->box, x));
            if (pressed->action == Action::Lens) {
                state.lensX += dx;
                state.lensY += dy;
                touchX = x;
            }
            if (pressed->action == Action::Toggle && pressed->item == 0) {
                state.position.to(std::clamp((x - pressed->box.x - 16) / (pressed->box.w - 32), 0.f, 1.f), true);
            }
            if (segmentDrag) {
                auto& spring = pressed->action == Action::Tab ? state.previewPick : state.pick;
                spring.to(segmentAt(), reduced);
            }
        } else if (touching && (scrollGesture || (std::abs(y - touchY) > 6 && std::abs(y - touchY) >= std::abs(dx)))) {
            scrollGesture = true;
            if (pressed && pressed->demo >= 0 && pressed->action == Action::Option && pressed->item == 12) {
                if (std::abs(y - touchY) > 42) {
                    auto& state = demos[pressed->demo];
                    if (y > touchY && state.panel == 0) dismiss();
                    else state.panel = std::clamp(state.panel + (y < touchY ? 1 : -1), 0, 2);
                    touchY = y;
                }
            } else scrollAt(x, touchY, -dy);
        }
        previousY = y;
        return;
    }

    if (pressed) {
        const auto held = *pressed;
        if (held.demo >= 0) demos[held.demo].lift.to(0, reduced);
        if (held.segmentCount > 0) {
            auto& state = demos[held.demo];
            auto& spring = held.action == Action::Tab ? state.previewPick : state.pick;
            spring.to(held.action == Action::Tab ? int(state.code) : state.selection, reduced);
        }
        if (!scrollGesture && event == LUI_UP) {
            const bool draggedSwitch = held.action == Action::Toggle && held.item == 0 &&
                                       std::abs(x - touchX) > 6 && std::abs(x - touchX) > std::abs(y - touchY);
            if (draggedSwitch) {
                auto& state = demos[held.demo];
                state.check[0] = state.position.value >= .5;
                state.position.to(state.check[0], reduced);
            } else if (held.segmentCount > 0 && (segmentDrag ||
                       (y >= held.box.y - 24 && y <= held.box.bottom() + 24))) {
                const int item = static_cast<int>(std::round(segmentAt()));
                if (const auto* next = segmentItem(held, item)) {
                    focus = *next;
                    activate(*next, x, y);
                }
            } else if ((held.action == Action::Slider || (held.action != Action::Context && held.box.contains(x, y))) &&
                       (held.action != Action::Step || repeatedAt <= downAt + .43)) {
                focus = held;
                activate(held, x, y);
            } else if (touch && held.action == Action::Context && now - downAt >= longPress) {
                activate(held, x, y);
            }
        }
    }
    pressed.reset();
    touching = false;
    scrollGesture = false;
    segmentDrag = false;
}

void Showcase::scrollAt(float x, float y, float delta) {
    if (overlay != Popup::None) {
        previewScroll = std::clamp(previewScroll + delta, 0.f, 600.f);
    } else if (navPanel.contains(x, y)) {
        navScroll = std::clamp(navScroll + delta, 0.f, navLimit);
    } else {
        const auto inside = std::find_if(hits.rbegin(), hits.rend(), [&](const Hit& hit) {
            return hit.action == Action::Scroll && hit.box.contains(x, y);
        });
        if (inside != hits.rend()) previewScroll = std::clamp(previewScroll + delta, 0.f, 760.f);
        else scroll = std::clamp(scroll + delta, 0.f, scrollLimit);
    }
    moving = true;
}

bool Showcase::field(LiquidUIField& result) const {
    if (!editor) return false;
    const auto& hit = *editor;
    const auto& value = hit.demo < 0 ? search : demos[hit.demo].fields[hit.item];
    result = {hit.box.x, hit.box.y, hit.box.w, hit.box.h, value.c_str(), hit.label.c_str(),
              hit.action == Action::Search || hit.label == "Search" || hit.label == "Choose a city"};
    return true;
}

void Showcase::text(std::string_view value) {
    if (!editor) return;
    const auto& hit = *editor;
    // Native text editors report the complete value, including IME commits.
    (hit.demo < 0 ? search : demos[hit.demo].fields[hit.item]).assign(value);
    if (hit.demo >= 0 && std::string_view(demos[hit.demo].spec->id) == "combobox") {
        demos[hit.demo].panel = 1;
        previewScroll = 0;
    }
    navScroll = 0;
    moving = true;
}

bool Showcase::key(LiquidUIKey pressedKey, unsigned modifiers) {
    if (pressedKey == LUI_ESCAPE) {
        if (overlay != Popup::None) dismiss();
        else if (editor) editor.reset();
        else if (!wide && mobileOpen) mobileOpen = false;
        else return false;
        moving = true;
        return true;
    }
    if (pressedKey == LUI_BACK) {
        if (overlay != Popup::None || editor || mobileOpen) return key(LUI_ESCAPE, 0);
        if (history.empty() && page == 0) return false;
        activate({{}, Action::Back, -1, 0, ""}, 0, 0);
        return true;
    }
    if (pressedKey == LUI_SLASH && !editor) {
        if (modifiers & LUI_COMMAND) {
            activate({{}, Action::Sidebar, -1, 0, ""}, 0, 0);
        } else {
            if (wide) sidebarOpen = true;
            else mobileOpen = true;
            editor = Hit{{12, 58, 220, 34}, Action::Search, -1, 0, "Find a page"};
            focus = editor;
            moving = true;
        }
        return true;
    }
    if (pressedKey == LUI_TAB && !hits.empty()) {
        editor.reset();
        const auto current = focus ? std::find_if(hits.begin(), hits.end(), [&](const Hit& hit) { return hit.same(*focus); }) : hits.end();
        const auto count = static_cast<int>(hits.size());
        const int index = current == hits.end() ? (modifiers & LUI_SHIFT ? count - 1 : 0) :
                          (static_cast<int>(current - hits.begin()) + (modifiers & LUI_SHIFT ? count - 1 : 1)) % count;
        focus = hits[index];
        keyboardFocus = true;
        moving = true;
        return true;
    }
    if (editor) {
        if (pressedKey == LUI_ENTER) {
            editor.reset();
            moving = true;
            return true;
        }
        return false;
    }
    if (focus && (pressedKey == LUI_ENTER || pressedKey == LUI_SPACE)) {
        const auto current = *focus;
        activate(current, current.box.cx(), current.box.cy());
        return true;
    }
    if (focus && focus->segmentCount > 0) {
        const int count = focus->segmentCount;
        int item = focus->item;
        switch (pressedKey) {
            case LUI_LEFT: item = (item + count - 1) % count; break;
            case LUI_RIGHT: item = (item + 1) % count; break;
            case LUI_HOME: item = 0; break;
            case LUI_END: item = count - 1; break;
            default: break;
        }
        if (item != focus->item) {
            if (const auto* next = segmentItem(*focus, item)) {
                focus = *next;
                keyboardFocus = true;
                activate(*focus, focus->box.cx(), focus->box.cy());
            }
            return true;
        }
        if (pressedKey == LUI_HOME || pressedKey == LUI_END) return true;
    }
    if (focus && focus->demo >= 0 && (pressedKey == LUI_LEFT || pressedKey == LUI_RIGHT ||
                                    pressedKey == LUI_UP_ARROW || pressedKey == LUI_DOWN_ARROW)) {
        auto& state = demos[focus->demo];
        const float delta = pressedKey == LUI_LEFT || pressedKey == LUI_DOWN_ARROW ? -1.f : 1.f;
        switch (focus->action) {
            case Action::Lens:
                if (pressedKey == LUI_LEFT || pressedKey == LUI_RIGHT) state.lensX += delta * (modifiers & LUI_SHIFT ? 40 : 10);
                else state.lensY -= delta * (modifiers & LUI_SHIFT ? 40 : 10);
                moving = true;
                return true;
            case Action::Slider:
                adjust(*focus, (state.values[focus->item] + delta * focus->step - focus->lower) / (focus->upper - focus->lower));
                return true;
            case Action::Segment: {
                const int next = state.selection + static_cast<int>(delta);
                auto neighbor = std::find_if(hits.begin(), hits.end(), [&](const Hit& hit) {
                    return hit.action == Action::Segment && hit.demo == focus->demo && hit.item == next;
                });
                if (neighbor != hits.end()) {
                    focus = *neighbor;
                    activate(*focus, focus->box.cx(), focus->box.cy());
                }
                return true;
            }
            default: break;
        }
    }
    if (pressedKey == LUI_HOME || pressedKey == LUI_END || pressedKey == LUI_UP_ARROW || pressedKey == LUI_DOWN_ARROW) {
        const float distance = pressedKey == LUI_HOME ? -scrollLimit : pressedKey == LUI_END ? scrollLimit : pressedKey == LUI_UP_ARROW ? -48 : 48;
        scrollAt(paint.bounds().cx(), paint.bounds().cy(), distance);
        return true;
    }
    return false;
}

void Showcase::navigation(float amount, bool mobile) {
    navPanel = {};
    navLimit = 0;
    if (amount < .001f) return;
    const auto p = palette(dark());
    const auto view = paint.bounds();
    const float panelWidth = mobile ? std::min(280.f, view.w - 24) : sidebarWidth - 8;
    const float x = 8 - (panelWidth + 8) * (1 - amount);
    const Rect panel{x, 8, panelWidth, view.h - 16};
    navPanel = panel;
    if (mobile) {
        paint.fill(view, 0, rgb(0, .22f * amount));
        hits.clear();
        hit(Action::Sidebar, -1, 0, view, "Hide navigation");
    }
    paint.glass(panel, 24, (dark() ? rgb(0x2f2e2d, .62f) : rgb(0xecebea, .60f)), 10, 12, 1, .5f, 1, .42f);
    paint.wordmark(dark(), {panel.x + 18, 23, 66, 22});
    paint.text("1.0.2", panel.x + 92, 36, 11, p.muted);
    button({panel.right() - 46, 15, 33, 34}, "☰", Action::Sidebar, -1);
    input({panel.x + 10, 59, panel.w - 20, 41}, "Search", search, -1, 0, true);
    const auto rows = Rect{panel.x + 9, 106, panel.w - 18, std::max(0.f, panel.h - 126)};
    const auto held = paint.clip(rows);
    float y = rows.y - navScroll;
    const auto first = search.find_first_not_of(" \t\r\n");
    const auto endOfQuery = search.find_last_not_of(" \t\r\n");
    const auto term = first == std::string::npos ? std::string{} : lowercase(std::string_view(search).substr(first, endOfQuery - first + 1));
    bool found = false;
    for (const auto& range : {std::pair{0, 4}, std::pair{4, pageCount - 1}}) {
        const auto [start, end] = range;
        bool section = false;
        for (int i = start; i < end; ++i) {
            if (lowercase(pages[i].title).find(term) == std::string::npos) continue;
            if (!section) {
                paint.text(start == 0 ? "Getting started" : "Components", rows.x + 8, y + 17, 11, p.muted, Medium);
                y += 27;
                section = true;
            }
            const Rect row{rows.x, y, rows.w, 30};
            if (i == page) paint.fill(row, 8, p.selected);
            const Rect glyph{row.x + 8, row.cy() - 8, 16, 16};
            icon(pageGlyphs[i], glyph, p.fill);
            paint.text(pages[i].title, row.x + 33, row.cy() + 4.4f, 13, p.foreground, i == page ? Medium : Regular);
            hit(Action::Page, -1, i, row, pages[i].title);
            y += 32;
            found = true;
        }
        if (section) y += 14;
    }
    if (!found) paint.text("No page by that name.", rows.x + 8, rows.y + 21, 13, p.muted);
    navLimit = std::max(0.f, y + navScroll - rows.bottom());
    navScroll = std::min(navScroll, navLimit);
    paint.restore(held);
    paint.text("By Kelvin Zhang", panel.x + 15, panel.bottom() - 11, 11, p.muted);
    hit(Action::Credit, -1, 0, {panel.x + 10, panel.bottom() - 28, 112, 24}, "By Kelvin Zhang");
}

void Showcase::toolbar(float column, float width, float top) {
    const auto p = palette(dark());
    const bool hasSide = wide && sidebarAmount.value >= .99;
    for (int i = 0; i < 24; ++i) {
        const float opacity = .87f * (1 - i / 24.f);
        paint.fill({column, float(i * 3), width, 3}, 0, p.background.alpha(opacity));
    }
    if (!hasSide) button({24, 16, 36, 36}, "☰", Action::Sidebar, -1);
    if (top > 64) paint.text(pages[page].title, std::max(73.f, column + 28), 37, 17, p.foreground, Semibold);
    const Rect group{paint.bounds().w - 180, 16, 156, 36};
    paint.glass(group, 17, p.glass, 3.0f, 6, .9f, .55f, 1, .35f);
    paint.outline(group, 17, .7f, p.edge);
    icon("package", {group.x + 10, group.cy() - 8, 16, 16}, p.foreground);
    paint.text("1.0.2", group.x + 31, group.cy() + 4, 12, p.foreground, Medium);
    hit(Action::Package, -1, 0, {group.x, group.y, 71, group.h}, "Glisse package");
    icon("github", {group.x + 78, group.cy() - 8, 16, 16}, p.foreground);
    hit(Action::Project, -1, 0, {group.x + 71, group.y, 36, group.h}, "GitHub");
    icon("◐", {group.right() - 29, group.cy() - 9, 18, 18}, p.foreground);
    hit(Action::Theme, -1, 0, {group.right() - 45, group.y, 45, group.h}, dark() ? "Use the light theme" : "Use the dark theme");
}

float Showcase::introControls(int index, float x, float y, float width) {
    const auto p = palette(dark());
    const std::array<std::string_view, 6> names{"Size", "Depth", "Bend", "Dispersion", "Zoom", "Frost"};
    const std::array<float, 6> min{80, .05f, -1, 0, 1, 0};
    const std::array<float, 6> max{240, 1, 3, 3, 2, 12};
    const std::array<float, 6> step{2, .01f, .05f, .05f, .01f, .5f};
    const int cols = paint.bounds().w > 760 ? 3 : 2;
    const float gap = cols == 3 ? 28 : 20;
    const float w = (width - (cols - 1) * gap) / cols;
    for (int i = 0; i < 6; ++i) {
        const float left = x + (i % cols) * (w + gap);
        const float top = y + static_cast<float>(i / cols) * 67.45f;
        std::ostringstream value;
        value << std::fixed << std::setprecision(i == 0 ? 0 : i == 5 ? 1 : 2) << demos[index].values[i];
        paint.text(names[i], left, top + 13, 13, p.foreground, Medium);
        paint.text(value.str(), left + w - paint.measure(value.str(), 13), top + 13, 13, p.muted);
        slider({left, top + 21.45f, w, 40}, index, i, names[i], min[i], max[i], step[i]);
    }
    return y + static_cast<float>(6 / cols) * 67.45f + 10;
}

float Showcase::codeBlock(std::string_view code, int index, float x, float y, float width) {
    const auto p = palette(dark());
    const auto lines = std::count(code.begin(), code.end(), '\n') + 1;
    const float h = 30 + 20 * static_cast<float>(lines);
    const Rect box{x, y, width, h};
    paint.fill(box, 11, p.subtle);
    paint.outline(box, 11, 1, p.line);
    const auto previous = paint.clip(box.inset(14, 9));
    paint.paragraph(code, {x + 16, y + 12, width * 15, h}, 12, 20, p.foreground, Monospace);
    paint.restore(previous);
    const int item = index < 0 ? static_cast<int>(copyBlocks.size()) : 0;
    if (index < 0) copyBlocks.push_back(code);
    button({box.right() - 70, y + 6, 63, 29}, index >= 0 && demos[index].copied ? "Copied" : "Copy",
           Action::Copy, index, item);
    return y + h;
}

float Showcase::preview(int index, float x, float y, float width) {
    auto& demo = demos[index];
    const auto& spec = *demo.spec;
    const auto p = palette(dark());
    if (spec.title[0]) {
        paint.text(spec.title, x, y + 22, 20, p.foreground, Semibold);
        y += 34;
        paint.fill({x, y, width, 1}, 0, p.line);
        y += 12;
    }
    if (spec.lead[0]) y = paint.paragraph(spec.lead, {x, y, width, 0}, 15, 24.75f, p.foreground) + 16;
    if (hasLens(demo)) y = introControls(index, x, y, width);
    if (std::string_view(spec.id) == "corners") {
        const float sliderWidth = (width - 28) / (paint.bounds().w <= 760 ? 2 : 3);
        std::ostringstream amount;
        amount << std::fixed << std::setprecision(2) << 1 + demo.values[0];
        const std::string label = demo.values[0] <= 0 ? "round" : demo.values[0] >= 1 ? "squircle" : "superellipse(" + amount.str() + ")";
        paint.text("Squircle", x, y + 13, 13, p.foreground, Medium);
        paint.text(label, x + sliderWidth - paint.measure(label, 13), y + 13, 13, p.muted);
        slider({x, y + 21.45f, sliderWidth, 40}, index, 0, "Squircle", 0, 1, .05f);
        y += 77.45f;
    }
    const Rect bar{x + 1, y + 1, width - 2, 44};
    paint.fill(bar, 0, p.background);
    segments({bar.x + 8, bar.y + 5.5f, 168, 32}, index, Action::Tab, demo.code ? 1 : 0, {"Preview", "Code"});
    paint.fill({bar.x, bar.bottom() - 1, bar.w, 1}, 0, p.line);
    if (demo.code) return codeBlock(spec.code, index, x, bar.bottom(), width) + 28;
    if (!spec.window && (spec.excludedScenes & 15u) != 15) {
        float left = bar.right() - 15;
        for (int scene = 4; scene >= 0; --scene) {
            if (spec.excludedScenes & (1u << scene)) continue;
            const Rect swatch{left - 16, bar.cy() - 8, 16, 16};
            if (scene < 4) paint.wallpaper(scene, swatch, 8);
            else paint.fill(swatch, 8, p.subtle);
            paint.outline(swatch, 8, 1, p.line);
            if (scene == demo.scene) paint.outline(swatch.inset(-4, -4), 12, 2, p.foreground);
            hit(Action::Scene, index, scene, swatch.inset(-2, -6), labels[scene]);
            left -= 22;
        }
    }

    const Rect stage{x + 1, bar.bottom(), width - 2, float(spec.height)};
    const auto previous = paint.clip(stage);
    if (demo.scene < 4 && !spec.window) {
        paint.wallpaper(demo.scene, stage);
    } else {
        paint.fill(stage, 0, p.subtle);
        if (!spec.window) {
            const float top = stage.y + 8 + 16 * std::max(0.f, std::floor((paint.clipping().y - stage.y - 8) / 16));
            for (float py = top; py < std::min(stage.bottom(), paint.clipping().bottom()); py += 16) {
                for (float px = stage.x + 8; px < stage.right(); px += 16) {
                    paint.fill({px - 1, py - 1, 2, 2}, 1, p.foreground.alpha(.12f));
                }
            }
        }
    }
    inStage = dark() || (demo.scene < 4 && !spec.window);
    if (paint.clipping().w > 0 && paint.clipping().h > 0) drawDemo(index, stage);
    inStage = dark();
    paint.restore(previous);
    const Rect figure{x, y, width, 46 + stage.h};
    paint.outside(figure, 14, p.background);
    paint.outline(figure, 14, 1, p.line);
    return stage.bottom() + 29;
}

float Showcase::pageContent(float x, float y, float width) {
    const auto p = palette(dark());
    const auto& active = pages[page];
    paint.text(active.title, x, y + 29, 32, p.foreground, Semibold);
    y = paint.paragraph(active.lead, {x, y + 46.8f, width, 0}, 17, 26.35f, p.muted) + 28;
    for (int i = 0; i < static_cast<int>(demos.size()); ++i) y = preview(i, x, y, width);

    if (page == 1) {
        paint.text("React", x, y + 20, 20, p.foreground, Semibold);
        y = codeBlock("npm install glisse", -1, x, y + 36, width) + 26;
        paint.text("Vue 3", x, y + 20, 20, p.foreground, Semibold);
        y = paint.paragraph("Use the Vue release tarball in your Vue app. The native builds use the same showcase with platform-native windows.",
                            {x, y + 38, width, 0}, 15, 24.75f, p.foreground) + 16;
        y = codeBlock("npm install https://github.com/DeepShawn/LiquidUI/releases/download/vue-v1.0.3/liquidui-vue-1.0.3.tgz",
                      -1, x, y, width) + 26;
    } else if (page == 3) {
        y = codeBlock("npx skills add 0kzh/glisse", -1, x, y, width) + 26;
        y = paint.paragraph("Convert an existing app with the LiquidUI skill. Keep labels, keyboard navigation and component state.",
                            {x, y, width, 0}, 15, 24.75f, p.foreground) + 20;
    }

    if (active.propertyCount > 0) {
        paint.text("Props", x, y + 25, 20, p.foreground, Semibold);
        y += 39;
        paint.text("Prop", x + 12, y + 15, 13, p.muted, Medium);
        paint.text("Type", x + width * .61f, y + 15, 13, p.muted, Medium);
        y += 26;
        for (int i = 0; i < active.propertyCount; ++i) {
            const auto& prop = active.properties[i];
            paint.fill({x, y, width, 1}, 0, p.line);
            paint.text(prop.name, x + 11, y + 22, 12, p.foreground, Monospace);
            paint.text(prop.type, x + width * .61f, y + 22, 11, p.muted, Monospace);
            y = paint.paragraph(prop.description, {x + 11, y + 31, width * .56f, 0}, 13, 21, p.muted) + 14;
        }
    }

    y += 34;
    paint.fill({x, y, width, 1}, 0, p.line);
    const bool listed = page + 1 < pageCount;
    if (listed && page > 0) {
        const auto previous = "← " + std::string(pages[page - 1].title);
        paint.text(previous, x, y + 34, 14, p.foreground, Medium);
        hit(Action::Page, -1, page - 1, {x, y + 17, paint.measure(previous, 14, Medium) + 5, 26}, previous);
    }
    const int next = listed ? page + 1 : 0;
    const auto after = std::string(pages[next].title) + " →";
    const float size = paint.measure(after, 14, Medium);
    paint.text(after, x + width - size, y + 34, 14, p.foreground, Medium);
    hit(next == pageCount - 1 ? Action::Tryouts : Action::Page, -1, next, {x + width - size - 5, y + 17, size + 5, 26}, after);
    return y + 112;
}

void Showcase::draw(int pixelWidth, int pixelHeight, float scale, double time) {
    init();
    moving = false;
    const double elapsed = lastTime < 0 ? 0 : time - lastTime;
    now = lastTime = time;
    paint.begin(pixelWidth, pixelHeight, scale, palette(dark()).background);
    const auto screen = paint.bounds();
    const bool prior = wide;
    wide = screen.w >= 860;
    sidebarAmount.to((wide ? sidebarOpen : mobileOpen) ? 1 : 0, prior != wide || reduced);
    moving |= sidebarAmount.step(elapsed, sidebarAmount.target ? 330 : 420, sidebarAmount.target ? 38 : 43);

    if (pressed && !scrollGesture) {
        const auto held = *pressed;
        if (held.action == Action::Context && touching) {
            if (now - downAt >= longPress) {
                activate(held, touchX, touchY);
                pressed.reset();
            } else moving = true;
        } else if (held.action == Action::Step) {
            if (now >= repeatedAt) {
                activate(held, touchX, touchY);
                repeatedAt = now + .08;
            }
            moving = true;
        }
    }
    for (auto& demo : demos) {
        const bool pressingGlass = demo.pressedAction == Action::Press || demo.pressedAction == Action::Open;
        const bool pressingSegment = demo.pressedAction == Action::Segment || demo.pressedAction == Action::Tab;
        const double stiffness = pressingGlass ?
            (demo.pressedByTouch ? (demo.lift.target ? 515 : 250) : (demo.lift.target ? 417.6 : 230)) :
            pressingSegment ? (demo.lift.target ? 576 : 676) : 2000;
        const double damping = pressingGlass ?
            (demo.pressedByTouch ? (demo.lift.target ? 27.3 : 11.8) : (demo.lift.target ? 29.2 : 23.7)) :
            pressingSegment ? (demo.lift.target ? 44.2 : 47.8) : 80;
        moving |= demo.lift.step(elapsed, stiffness, damping);
        moving |= demo.position.step(elapsed, 1000, 80);
        const bool holdingSegment = pressingSegment && demo.lift.target > 0;
        const bool inPreviewTabs = demo.pressedAction == Action::Tab;
        moving |= demo.pick.step(elapsed, holdingSegment && !inPreviewTabs ? 2500 : 1024, holdingSegment && !inPreviewTabs ? 94 : 58.9);
        moving |= demo.previewPick.step(elapsed, holdingSegment && inPreviewTabs ? 2500 : 1024, holdingSegment && inPreviewTabs ? 94 : 58.9);
        if (demo.copied && now >= demo.loadingUntil) demo.copied = false;
        moving |= demo.copied;
    }
    const bool leaving = opening.target == 0;
    const double opacityStiffness = overlay == Popup::Menu ? 600 : overlay == Popup::Sheet ? 380 :
        overlay == Popup::Combo ? 1296 : leaving ? 900 : 520;
    const double opacityDamping = overlay == Popup::Menu ? 46 : overlay == Popup::Sheet ? 39 :
        overlay == Popup::Combo ? 72 : leaving ? 60 : 42;
    moving |= opening.step(elapsed, opacityStiffness, opacityDamping);
    if (opening.value == 0 && opening.target == 0) {
        overlay = Popup::None;
        overlayDemo = -1;
    }

    hits.clear();
    copyBlocks.clear();
    inStage = dark();
    const float middle = std::max(0.f, (screen.w - 824) / 2);
    const float near = std::max(middle, wide ? sidebarWidth * float(sidebarAmount.value) : 0.f);
    const float far = std::max(0.f, std::min(middle, screen.w - near - 824));
    const float margin = screen.w <= 760 ? 20 : 32;
    const auto column = Rect{near, 0, screen.w - near - far, screen.h};
    const float contentWidth = std::max(40.f, column.w - 2 * margin);
    const float start = headerHeight + (screen.w <= 760 ? 16 : 24);
    const auto before = paint.clip(column);
    const auto end = pageContent(near + margin, start - scroll, contentWidth);
    paint.restore(before);
    scrollLimit = std::max(0.f, end + scroll - screen.h);
    scroll = std::min(scroll, scrollLimit);
    toolbar(near, column.w, scroll);
    navigation(float(sidebarAmount.value), !wide);
    popup();
    moving |= editor.has_value() && !reduced;
}

}

struct LiquidUI {
    liquidui::Showcase app;
    std::string result;
};

extern "C" {

LiquidUI* liquidui_create() { return new LiquidUI; }
void liquidui_destroy(LiquidUI* ui) { delete ui; }
void liquidui_theme(LiquidUI* ui, int dark) { ui->app.setSystemTheme(dark != 0); }
void liquidui_reduce_motion(LiquidUI* ui, int reduced) { ui->app.setReducedMotion(reduced != 0); }
int liquidui_route(LiquidUI* ui, const char* path) { return path && ui->app.go(path); }
const char* liquidui_current_route(const LiquidUI* ui) { return ui->app.currentRoute(); }
void liquidui_pointer(LiquidUI* ui, LiquidUIPointer event, float x, float y, int touch) { ui->app.pointer(event, x, y, touch != 0); }
void liquidui_scroll(LiquidUI* ui, float x, float y, float delta) { ui->app.scrollAt(x, y, delta); }
int liquidui_key(LiquidUI* ui, LiquidUIKey key, unsigned modifiers) { return ui->app.key(key, modifiers); }
int liquidui_field(const LiquidUI* ui, LiquidUIField* field) { return field && ui->app.field(*field); }
void liquidui_text(LiquidUI* ui, const char* text) { if (text) ui->app.text(text); }
const char* liquidui_take_copy(LiquidUI* ui) {
    ui->result.swap(ui->app.copy);
    ui->app.copy.clear();
    return ui->result.empty() ? nullptr : ui->result.c_str();
}
const char* liquidui_take_url(LiquidUI* ui) {
    ui->result.swap(ui->app.url);
    ui->app.url.clear();
    return ui->result.empty() ? nullptr : ui->result.c_str();
}
const uint32_t* liquidui_draw(LiquidUI* ui, int width, int height, float scale, double seconds) {
    ui->app.draw(std::max(1, width), std::max(1, height), std::max(.25f, scale), seconds);
    return ui->app.paint.pixels();
}
int liquidui_needs_frame(const LiquidUI* ui) { return ui->app.moving; }

}
