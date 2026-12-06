#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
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
    copyShown.clear();
    buttonFills.clear();
    transitions.clear();
    copiedBlock = -1;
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
        sidebarAmount.to(sidebarAmount.target, now, 0, ease, true);
    }
    moving = true;
}

void Showcase::show(Popup kind, int demo, Rect anchor) {
    overlay = kind;
    overlayDemo = demo;
    trigger = anchor;
    previewScroll = 0;
    if (kind == Popup::Sheet) {
        // It comes up from where it's gone, measured as it's first drawn.
        sheetAt = 0;
        sheetMeasured = sheetLeaving = sheetThrown = false;
        sheetDrag.reset();
        opening.to(1, true);
    } else opening.to(1, reduced || kind == Popup::Select);
    moving = true;
}

// Settled of its own accord it doesn't overshoot; let go of, it has the drag's
// speed to spend (px/s) and springs a little past.
void Showcase::sheetRest(std::optional<double> velocity) {
    sheetThrown = velocity.has_value();
    sheetY.to(sheetLeaving ? sheetClosed : sheetRests[sheetAt]);
    if (velocity) sheetY.velocity = *velocity;
    moving = true;
}

// Where a held glass button is pulled, as press.ts has it: grown until its longer
// side is 6 (mouse) or 15 (touch) pixels bigger, stretched along a drag,
// squashed across it and pulled after the pointer, rubber-banded.
void Showcase::track(Demo& demo, float x, float y) {
    const auto box = demo.pressBox;
    const float grow = demo.pressedByTouch ? 15 : 6;
    const float base = 1 + grow / std::max({box.w, box.h, 1.f});
    const float aspect = box.w / std::max(box.h, 1.f);
    const float dx = (x - demo.pressX) / aspect, dy = y - demo.pressY;
    const float length = std::hypot(dx, dy);
    const bool stretches = !(std::string_view(demo.spec->id) == "press" && demo.pressedItem == 1);
    float next[4] = {base, base, 0, 0};
    if (length > 0 && stretches) {
        const float nx = dx / length, ny = dy / length;
        const float rubber = 1 - 1 / (1 + length / box.h / (5 * aspect));
        const float stretch = 1 + (6 / box.h) * rubber * std::abs(std::abs(nx) - std::abs(ny));
        const bool horizontal = std::abs(nx) > std::abs(ny);
        next[0] = base * (horizontal ? stretch : 1 / stretch);
        next[1] = base * (horizontal ? 1 / stretch : stretch);
        next[2] = nx * 8 * rubber;
        next[3] = ny * 8 * rubber;
    }
    for (int i = 0; i < 4; ++i) demo.press[i].to(next[i]);
    moving = true;
}

void Showcase::sidebarTo(Demo& demo, bool open) {
    // It comes in over 450 ms and goes over 330, on the library's own curves; a scrim fades in and
    // out behind it over 300 (ease) while it's over the content.
    static constexpr double opens[] = {0, .066, .203, .356, .497, .617, .714, .789, .847, .89, .922, .945, .962, .974, .982, .988, .992, .995, .998, .999, 1};
    static constexpr double closes[] = {0, .148, .267, .385, .481, .578, .652, .726, .778, .83, .867, .896, .919, .941, .956, .967, .978, .985, .993, 1};
    (demo.over ? demo.openOver : demo.open).to(open ? 1 : 0, now, open ? .45 : .33, open ? Easing::linear(opens) : Easing::linear(closes), reduced);
    if (demo.over) demo.scrim.to(open ? 1 : 0, now, .3, ease, reduced);
    moving = true;
}

void Showcase::dismiss() {
    if (overlay == Popup::Sheet) {
        sheetLeaving = true;
        if (!sheetDrag || !sheetDrag->held) sheetRest();
    } else opening.to(0, reduced || overlay == Popup::Select);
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
        case Action::Link:
            if (hit.label.starts_with("/")) go(hit.label);
            else url = hit.label;
            break;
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
                copy = state->spec->source;
                state->copied = true;
                state->loadingUntil = now + 1.2;
            } else if (hit.item >= 0 && hit.item < static_cast<int>(copyBlocks.size())) {
                copy = copyBlocks[hit.item];
                copiedBlock = hit.item;
                copiedUntil = now + 1.2;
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
        case Action::Press:
            if (id == "spinner-button") state->loadingUntil = now + 2;
            if (id == "toolbar" && (hit.item == 22 || hit.item == 23)) state->selection = hit.item - 22;
            if (id == "window" && (hit.item == 22 || hit.item == 23)) state->values[5] = float(hit.item - 22);
            if (id == "window" && hit.item == 24) show(Popup::Sheet, hit.demo, hit.box);
            break;
        case Action::Toggle:
            state->check[hit.item] = !state->check[hit.item];
            if (hit.item == 0) state->position.to(state->check[0] ? 1 : 0, reduced);
            if (hit.item == 2 && id == "checkbox") state->panel = 1;
            break;
        case Action::Slider:
            adjust(hit, sliderFraction(hit.box, x));
            break;
        case Action::Segment:
            // The window example's radios and sidebar rows are its own; its segmented control is the demo's.
            if (id == "window" && hit.item >= 40) state->page = hit.item - 40;
            else if (id == "window" && hit.item >= 30) state->radio = hit.item - 30;
            else {
                state->selection = hit.item;
                state->pick.to(hit.item, reduced);
                // Over the content, it's in the way of what was just opened.
                if (id.starts_with("sidebar") && state->over) sidebarTo(*state, false);
            }
            break;
        case Action::Step:
            state->count = std::clamp(state->count + hit.item, id == "window" ? 0 : 1,
                                      id == "modal-print" ? 99 : id == "window" ? 9 : 10);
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
                if (overlay == Popup::Select) state->choice = hit.item - 1;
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
            if (hit.item == 10 && id.starts_with("sidebar")) {
                sidebarTo(*state, (state->over ? state->openOver : state->open).target < .5);
            } else if (hit.item == 14 && id.starts_with("sidebar")) {
                // The scrim: out of the way of what's under it.
                sidebarTo(*state, false);
            } else if (hit.item == 10) state->panel ^= 1;
            else if (hit.item == 11) state->panel = std::min(state->panel + 1, 3);
            else if (hit.item == 12 && !sheetLeaving && sheetRestCount > 1) {
                // The grabber, pressed, takes it to its next height up, and from the tallest back to the lowest.
                sheetAt = (sheetAt + 1) % sheetRestCount;
                sheetRest();
            }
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
        sheetDrag.reset();
        if (pressed && overlay == Popup::Sheet && pressed->action == Action::Option &&
            (pressed->item == 12 || pressed->item == 13)) {
            // A finger on what scrolls drags the sheet only drawn down from the top of it.
            const bool scrolls = touch && sheetBody.w > 0 && sheetBody.contains(x, y);
            sheetDrag = SheetDrag{float(sheetY.value), y, false, scrolls, {}};
        }
        if (pressed && pressed->demo >= 0) {
            auto& demo = demos[pressed->demo];
            demo.pressedAction = pressed->action;
            demo.pressedItem = pressed->item;
            demo.pressedByTouch = touch;
            demo.lift.to(1, reduced);
            if (pressed->action == Action::Press || pressed->action == Action::Open || pressed->action == Action::Step ||
                (pressed->action == Action::Option && pressed->item == 10)) {
                demo.pressX = x;
                demo.pressY = y;
                demo.pressBox = pressed->pressArea.w > 0 ? pressed->pressArea : pressed->box;
                track(demo, x, y);
            }
            // A stepper steps as it's pressed, and held, again after 450 ms and then ten times a second.
            if (pressed->action == Action::Step) {
                activate(*pressed, x, y);
                repeatedAt = now + .45;
            }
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
        if (!touch) {
            hoverX = x;
            hoverY = y;
        }
        if (!pressed && !touching) return;
        if (sheetDrag && !sheetDrag->held && sheetDrag->scrolls && std::abs(y - sheetDrag->start) >= 4 &&
            !(y > sheetDrag->start && previewScroll <= 0)) sheetDrag.reset();
        if (sheetDrag) {
            // A press becomes a drag of the sheet once it has moved 4px, from the edge of that slop.
            auto& drag = *sheetDrag;
            const float by = y - drag.start;
            if (!drag.held && std::abs(by) >= 4) {
                drag.held = true;
                drag.start += by > 0 ? 4 : -4;
                drag.from = float(sheetY.value);
                sheetY.velocity = 0;
                sheetLeaving = false;
            }
            if (drag.held) {
                // Past where it can go it follows at a falling share of the drag.
                const float top = sheetRests[sheetRestCount - 1];
                float next = drag.from + y - drag.start;
                if (next < top) {
                    const float past = top - next;
                    next = top - (1 - 1 / (past * .55f / sheetRoom + 1)) * sheetRoom;
                }
                sheetY.to(next, true);
                const double at = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
                drag.trail.emplace_back(at, y);
                if (drag.trail.size() > 6) drag.trail.erase(drag.trail.begin());
                moving = true;
            }
            previousY = y;
            return;
        }
        if (pressed && pressed->demo >= 0 && !scrollGesture && (pressed->action == Action::Press ||
            pressed->action == Action::Open || pressed->action == Action::Step ||
            (pressed->action == Action::Option && pressed->item == 10))) track(demos[pressed->demo], x, y);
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
            scrollAt(x, touchY, -dy);
        }
        previousY = y;
        return;
    }

    if (sheetDrag && sheetDrag->held) {
        // Let go of: a flick (over .4 px/ms in its last tenth of a second) goes to the
        // next stop the way it was thrown; else to the nearest, or away once a quarter
        // of the way from its lowest to gone.
        const auto drag = *sheetDrag;
        sheetDrag.reset();
        if (pressed && pressed->demo >= 0) demos[pressed->demo].lift.to(0, reduced);
        pressed.reset();
        const double at = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        const std::pair<double, float>* first = nullptr;
        for (const auto& point : drag.trail) if (at - point.first <= .1) { first = &point; break; }
        const auto& last = drag.trail.back();
        const double speed = first && last.first > first->first ? (last.second - first->second) / ((last.first - first->first) * 1000) : 0;
        const float y = float(sheetY.value);
        const float low = sheetRests[0];
        int to = 0;
        bool away = false;
        if (std::abs(speed) > .4) {
            int next = -1;
            if (speed > 0) { for (int i = 0; i < sheetRestCount; ++i) if (sheetRests[i] > y + 1) next = i; }
            else { for (int i = 0; i < sheetRestCount; ++i) if (sheetRests[i] < y - 1) { next = i; break; } }
            if (next >= 0) to = next;
            else if (speed < 0) to = sheetRestCount - 1;
            else away = true;
        } else {
            for (int i = 0; i < sheetRestCount; ++i)
                if (std::abs(sheetRests[i] - y) < std::abs(sheetRests[to] - y)) to = i;
            away = y - low > .25f * (sheetClosed - low);
        }
        if (away) {
            sheetLeaving = true;
            editor.reset();
            focus.reset();
        } else sheetAt = to;
        sheetRest(speed * 1000);
        return;
    }
    sheetDrag.reset();
    if (pressed) {
        const auto held = *pressed;
        if (held.demo >= 0) {
            demos[held.demo].lift.to(0, reduced);
            for (int i = 0; i < 4; ++i) demos[held.demo].press[i].to(i < 2);
        }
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
                       held.action != Action::Step) {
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
        // A scroll area of a demo's own keeps its own place, as far as it can go.
        if (inside != hits.rend() && inside->demo >= 0 && inside->upper > 1) {
            auto& at = demos[inside->demo].scrolls[std::clamp(inside->item, 0, 1)];
            at = std::clamp(at + delta, 0.f, std::max(0.f, inside->upper - 2));
        } else if (inside != hits.rend()) previewScroll = std::clamp(previewScroll + delta, 0.f, 760.f);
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
        else if (auto over = std::find_if(demos.begin(), demos.end(), [](const Demo& demo) { return demo.over && demo.openOver.target > .5; });
                 over != demos.end()) sidebarTo(*over, false);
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
        // Enter and Space press a button as a pointer does, and the press shows
        // for at least 120 ms: grown from its middle, then let go.
        if (current.demo >= 0 && (current.action == Action::Press || current.action == Action::Open || current.action == Action::Step)) {
            auto& demo = demos[current.demo];
            demo.pressedAction = current.action;
            demo.pressedItem = current.item;
            demo.pressedByTouch = false;
            demo.lift.to(1, reduced);
            const auto area = current.pressArea.w > 0 ? current.pressArea : current.box;
            const float grown = 1 + 6 / std::max({area.w, area.h, 1.f});
            for (int i = 0; i < 4; ++i) demo.press[i].to(i < 2 ? grown : 0);
            demo.keyHeldUntil = now + .12;
            moving = true;
        }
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
    // The site's Sidebar: a 240px panel of glass 8px in (280px at most on a phone),
    // its header and footer over a list that scrolls and softens under them.
    navPanel = {};
    navLimit = 0;
    if (amount < .001f) return;
    const auto p = palette(dark());
    const auto view = paint.bounds();
    const float panelWidth = mobile ? std::min(280.f, view.w - 16) : 240;
    const float x = 8 - (panelWidth + 8) * (1 - amount);
    const Rect panel{x, 8, panelWidth, view.h - 16};
    navPanel = panel;
    if (mobile) {
        paint.fill(view, 0, rgb(0, .22f * amount));
        hits.clear();
        hit(Action::Sidebar, -1, 0, view, "Hide navigation");
    }
    paint.glass(panel, 16, p.sidebar, 16, 12, 1, .5f, 1, .42f);
    const auto held = paint.clip(panel);
    constexpr float bar = 102, foot = 64;
    const Rect head{panel.x, panel.y, panel.w, bar}, under{panel.x, panel.bottom() - foot, panel.w, foot};
    const auto headBehind = paint.grab(head), footBehind = paint.grab(under);

    // .lg-sidebar-content: 10px in; groups 14px apart, each a 24px label over rows 30px high, 2px apart.
    float y = panel.y + bar - navScroll;
    const auto first = search.find_first_not_of(" \t\r\n");
    const auto endOfQuery = search.find_last_not_of(" \t\r\n");
    const auto term = first == std::string::npos ? std::string{} : lowercase(std::string_view(search).substr(first, endOfQuery - first + 1));
    bool found = false, any = false;
    const float rowX = panel.x + 10, rowW = panel.w - 20;
    for (int group = 0; group < sectionCount; ++group) {
        bool section = false;
        for (int i = 0; i < pageCount; ++i) {
            if (pages[i].section != group || lowercase(pages[i].title).find(term) == std::string::npos) continue;
            if (!section) {
                if (any) y += 14;
                paint.text(sections[group], rowX + 8, cssBaseline(y + (24 - 13.75f) / 2, 11, 13.75f), 11, p.quiet, Bold);
                y += 24;
                section = true;
                any = true;
            } else {
                y += 2;
            }
            const Rect row{rowX, y, rowW, 30};
            const bool hovered = row.contains(hoverX, hoverY) && panel.contains(hoverX, hoverY) &&
                                 hoverY >= panel.y + bar && hoverY < panel.bottom() - foot;
            if (i == page) paint.fill(row, 8, p.selection);
            else if (hovered) paint.fill(row, 8, p.highlight);
            icon(pageGlyphs[i], {row.x + 8, row.y + 6, 18, 18}, p.fill);
            paint.text(pages[i].title, row.x + 34, cssBaseline(row.y + (30 - 16.25f) / 2, 13, 16.25f), 13, p.text, Medium);
            if (row.y < panel.bottom() - foot && row.bottom() > panel.y + bar) hit(Action::Page, -1, i, row, pages[i].title);
            y += 30;
            found = true;
        }
    }
    if (!found) paint.text("No page by that name.", rowX + 8, cssBaseline(panel.y + bar + 4, 13, 16.25f), 13, p.muted);
    navLimit = std::max(0.f, y + 10 + navScroll - (panel.bottom() - foot));
    navScroll = std::min(navScroll, navLimit);
    paint.soften(head, false, headBehind);
    paint.soften(under, true, footBehind);

    // .lg-sidebar-header: the name and the version beside it, the trigger, the search field.
    paint.wordmark(dark(), {panel.x + 18, panel.y + 16, 66.27f, 22});
    paint.text(version, panel.x + 91.27f, panel.y + 31.25f, 10.5f, p.muted, Medium);
    button({panel.right() - 44, panel.y + 8, 36, 36}, "☰", Action::Sidebar, -1);
    input({panel.x + 10, panel.y + 52, panel.w - 20, 40}, "Search", search, -1, 0, true, p.sidebarField);
    // .lg-sidebar-footer: the credit, 13px, 10px in and padded 2px 8px.
    const float creditWidth = width("By Kelvin Zhang", 13);
    const Rect credit{panel.x + 10, panel.bottom() - 30.25f, creditWidth + 16, 20.25f};
    paint.text("By Kelvin Zhang", credit.x + 8, cssBaseline(credit.y + 2, 13, 16.25f), 13,
               credit.contains(hoverX, hoverY) ? p.foreground : p.muted);
    hit(Action::Credit, -1, 0, credit, "By Kelvin Zhang");
    paint.restore(held);
}

void Showcase::toolbar(float column, float width, float top) {
    // .site-bar: a fade of the page under it, the trigger while the sidebar is away,
    // the page's name once its heading has gone up under it, and a group of glass at its end.
    const auto p = palette(dark());
    const bool hasSide = wide && sidebarAmount.value >= .99;
    // ::before blurs 10px, opaque at the top and gone 70% down its 72px; ::after
    // lays the page's colour over it, 78% at the top and none at its foot.
    const Rect under{column, 0, width, 72};
    paint.frost(under, 10, .7f);
    for (int i = 0; i < 72; ++i) {
        paint.fill({column, float(i), width, 1}, 0, p.background.alpha(.78f * (1 - (i + .5f) / 72)));
    }
    if (!hasSide) button({24, 16, 36, 36}, "☰", Action::Sidebar, -1);
    const float named = float(titleShown.value);
    if (named > .001f) {
        const float left = std::max(24.f + (hasSide ? 0 : 44), column + 32) + 4;
        const auto previous = paint.clip({left, 0, paint.bounds().w - 200 - left, 60});
        paint.text(pages[page].title, left, 39 + 4 * (1 - named) * !reduced, 15, p.foreground.alpha(named), Bold);
        paint.restore(previous);
    }
    (void)top;
    // .lg-toolbar-group: 36px high, 4px padding and gaps: the package with its version, GitHub, the theme.
    const float label = this->width(version, 12);
    const float package = 8 + 18 + 5 + label + 2 + 8;
    const float groupWidth = 4 + package + 4 + 36 + 4 + 36 + 4;
    const Rect group{paint.bounds().w - 24 - groupWidth, 16, groupWidth, 36};
    paint.glass(group, 18, p.field, 3, 6, 1, .5f, 1, dark() ? .27f : .5f, 1.95f, 1, 0, 2, 1, RimLight::Along);
    paint.outline(group.inset(-.5f, -.5f), 18.5f, .5f, p.fieldEdge);
    const Rect packageItem{group.x + 4, group.y + 4, package, 28};
    icon("package", {packageItem.x + 8, group.y + 9, 18, 18}, p.foreground);
    paint.text(version, packageItem.x + 31, 37.09f, 12, p.foreground);
    hit(Action::Package, -1, 0, packageItem, "Glisse package");
    const Rect github{packageItem.right() + 4, group.y + 4, 36, 28};
    icon("github", {github.x + 9, group.y + 9, 18, 18}, p.foreground);
    hit(Action::Project, -1, 0, github, "GitHub");
    const Rect theme{github.right() + 4, group.y + 4, 36, 28};
    icon("◐", {theme.x + 9, group.y + 9, 18, 18}, p.foreground);
    hit(Action::Theme, -1, 0, theme, dark() ? "Use the light theme" : "Use the dark theme");
}

float Showcase::preview(int index, float x, float y, float width) {
    // .preview: a bar with Preview and Code and the backdrops, over the stage or the source.
    auto& demo = demos[index];
    const auto& spec = *demo.spec;
    const auto p = palette(dark());
    const Rect bar{x + 1, y + 1, width - 2, 44};
    segments({bar.x + 8, bar.y + 5.5f, 168, 32}, index, Action::Tab, demo.code ? 1 : 0, {"Preview", "Code"});
    paint.fill({bar.x, bar.bottom() - 1, bar.w, 1}, 0, p.line);
    float bottom;
    if (demo.code) {
        bottom = bar.bottom() + code(spec.code, spec.lineCount, spec.source, index, 0, {bar.x, bar.bottom(), bar.w, 0}, false);
    } else {
        if (!spec.window && (spec.excludedScenes & 15u) != 15) {
            float left = bar.right() - 14;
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
        if (paint.clipping().w > 0 && paint.clipping().h > 0) {
            if (demo.scene < 4 && !spec.window) {
                // An <img> is drawn on whole device pixels: its box snapped, as Chromium snaps one.
                const float k = paint.pixelScale();
                const float left = std::round(stage.x * k) / k, top = std::round(stage.y * k) / k;
                paint.wallpaper(demo.scene, {left, top, std::round(stage.right() * k) / k - left, std::round(stage.bottom() * k) / k - top});
            } else {
                paint.fill(stage, 0, spec.window ? p.background : p.subtle);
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
            drawDemo(index, stage);
            inStage = dark();
        }
        paint.restore(previous);
        bottom = stage.bottom();
    }
    const Rect figure{x, y, width, bottom + 1 - y};
    paint.outside(figure, 14, p.background);
    paint.outline(figure, 14, 1, p.line);
    return figure.bottom();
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
    // Glisse's sidebar: open over 450 ms, closed over 330 ms, on the curves traced from macOS's Weather.
    static constexpr double opens[]{0, .066, .203, .356, .497, .617, .714, .789, .847, .89, .922, .945, .962, .974, .982, .988, .992, .995, .998, .999, 1};
    static constexpr double closes[]{0, .148, .267, .385, .481, .578, .652, .726, .778, .83, .867, .896, .919, .941, .956, .967, .978, .985, .993, 1};
    const bool open = wide ? sidebarOpen : mobileOpen;
    sidebarAmount.to(open ? 1 : 0, now, open ? .45 : .33, open ? Easing::linear(opens) : Easing::linear(closes), prior != wide || reduced);
    moving |= sidebarAmount.step(now);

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
                repeatedAt = now + .1;
            }
            moving = true;
        }
    }
    for (auto& demo : demos) {
        const bool pressingGlass = demo.pressedAction == Action::Press || demo.pressedAction == Action::Open ||
                                  (demo.pressedAction == Action::Option && demo.pressedItem == 10);
        const bool pressingSegment = demo.pressedAction == Action::Segment || demo.pressedAction == Action::Tab;
        const double stiffness = pressingGlass ?
            (demo.pressedByTouch ? (demo.lift.target ? 515 : 250) : (demo.lift.target ? 417.6 : 230)) :
            pressingSegment ? (demo.lift.target ? 576 : 676) : 2000;
        const double damping = pressingGlass ?
            (demo.pressedByTouch ? (demo.lift.target ? 27.3 : 11.8) : (demo.lift.target ? 29.2 : 23.7)) :
            pressingSegment ? (demo.lift.target ? 44.2 : 47.8) : 80;
        moving |= demo.lift.step(elapsed, stiffness, damping);
        moving |= demo.position.step(elapsed, 1000, 80);
        moving |= demo.spin.step(elapsed, 600, 46);
        moving |= demo.open.step(now);
        moving |= demo.openOver.step(now);
        moving |= demo.scrim.step(now);
        moving |= demo.morphWidth.step(elapsed, 600, 46);
        if (demo.keyHeldUntil > 0) {
            if (now >= demo.keyHeldUntil) {
                demo.keyHeldUntil = 0;
                demo.lift.to(0, reduced);
                for (int i = 0; i < 4; ++i) demo.press[i].to(i < 2);
            }
            moving = true;
        }
        // press.ts: the feel's press spring while held, its release spring after.
        const bool held = demo.lift.target > 0;
        const double pressStiffness = demo.pressedByTouch ? (held ? 515 : 250) : (held ? 417.6 : 230);
        const double pressDamping = demo.pressedByTouch ? (held ? 27.3 : 11.8) : (held ? 29.2 : 23.7);
        for (auto& spring : demo.press) moving |= spring.step(elapsed, pressStiffness, pressDamping);
        const bool holdingSegment = pressingSegment && demo.lift.target > 0;
        const bool inPreviewTabs = demo.pressedAction == Action::Tab;
        moving |= demo.pick.step(elapsed, holdingSegment && !inPreviewTabs ? 2500 : 1024, holdingSegment && !inPreviewTabs ? 94 : 58.9);
        moving |= demo.previewPick.step(elapsed, holdingSegment && inPreviewTabs ? 2500 : 1024, holdingSegment && inPreviewTabs ? 94 : 58.9);
        if (demo.copied && now >= demo.loadingUntil) demo.copied = false;
        moving |= demo.copied;
    }
    if (copiedBlock >= 0) {
        if (now >= copiedUntil) copiedBlock = -1;
        else moving = true;
    }
    const bool leaving = opening.target == 0;
    // menu.tsx backs a morphing menu up more slowly than it came down and through its
    // start (121/15.4), so it's gone at once; context-menu.tsx and dialog.tsx leave at 900/60.
    const bool morphing = overlay == Popup::Menu && trigger.w > 0;
    const double opacityStiffness = morphing ? (leaving ? 121 : 600) : overlay == Popup::Menu ? (leaving ? 900 : 600) :
        overlay == Popup::Combo ? 1296 : leaving ? 900 : 520;
    const double opacityDamping = morphing ? (leaving ? 15.4 : 46) : overlay == Popup::Menu ? (leaving ? 60 : 46) :
        overlay == Popup::Combo ? 72 : leaving ? 60 : 42;
    if (overlay == Popup::Sheet) {
        moving |= sheetY.step(elapsed, 380, sheetThrown ? 31 : 39);
        // Gone once it's out of sight, not when the spring creeps its last fraction of a pixel.
        if (sheetLeaving && sheetMeasured && sheetY.value >= sheetClosed - 8) opening.to(0, true);
    } else moving |= opening.step(elapsed, opacityStiffness, opacityDamping);
    if (opening.value <= 0 && opening.target == 0) {
        opening.to(0, true);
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
    // The bar names the page once its heading has gone up under the bar's 60px (180 ms, ease).
    // Reduced motion keeps the fade and drops the 4px rise.
    titleShown.to(start + 36.8f - scroll < headerHeight ? 1 : 0, now, .18, ease);
    moving |= titleShown.step(now);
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
