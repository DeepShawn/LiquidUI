#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>

namespace liquidui {

namespace {

const std::vector<std::string_view> ranges{"Day", "Week", "Month"};
const std::vector<std::string_view> cities{"Amsterdam", "Berlin", "Copenhagen", "Dublin", "Helsinki", "Lisbon",
    "London", "Madrid", "Oslo", "Paris", "Prague", "Rome", "Stockholm", "Vienna", "Zurich"};
const std::vector<std::string_view> appearances{"Automatic", "Light", "Dark"};
const std::vector<std::string_view> folders{"Recently Added", "Artists", "Albums", "Songs", "Playlists", "Favourites", "Recents", "Trash"};

std::vector<std::string_view> options(const Demo& state, Popup kind) {
    const std::string_view name = state.spec->id;
    if (kind == Popup::Select) return appearances;
    if (kind == Popup::Combo) return cities;
    if (name == "context-menu") return {"Open", "Get Info", "Rename", "", "Duplicate", "Share…", "", "Move to Trash"};
    if (name == "menu-icons") return {"Rename", "Duplicate", "Share…", "Select All", "", "Delete"};
    return {"Rename", "Duplicate", "", "Delete"};
}

float interpolate(const std::array<float, 21>& curve, float t) {
    const float position = t * 20;
    const int first = static_cast<int>(position);
    return std::lerp(curve[first], curve[std::min(first + 1, 20)], position - first);
}

// The reference menu folds inward, falls from its trigger and grows into its card.
Rect menuShape(Rect anchor, Rect target, bool up, float t, float& radius, float& angle) {
    constexpr std::array<float, 21> fall{0, .02f, .07f, .13f, .21f, .30f, .38f, .47f, .56f, .65f, .73f, .82f,
                                         .89f, .95f, .99f, 1, .98f, .92f, .78f, .50f, 0};
    constexpr std::array<float, 21> inset{0, .07f, .24f, .46f, .69f, .88f, 1, .98f, .89f, .80f, .72f, .64f,
                                          .57f, .52f, .42f, .31f, .21f, .10f, 0, 0, 0};
    constexpr std::array<float, 21> tilt{0, .4f, .8f, 4.5f, 9.5f, 11.1f, 10.1f, 8.4f, 6.8f, 4.9f, 2.9f, 1.9f,
                                         1.1f, .2f, 0, 0, 0, 0, 0, 0, 0};
    const auto clamp = [](float value) { return std::clamp(value, 0.f, 1.f); };
    const float dip = t < .4f ? std::pow(std::sin(3.14159265f * t / .4f), 2.f) : 0;
    const float grown = std::pow(clamp((t - .27f) / .73f), 1.45f);
    const float width = anchor.w * (1 - .32f * dip) + (target.w - anchor.w) * grown;
    const float drop = std::min(1.85f * anchor.h, .3f * std::max(0.f, target.h - anchor.h)) * interpolate(fall, t);
    const float tall = std::min(width * (1 + .45f * clamp(t / .18f) * clamp((.9f - t) / .4f)), target.h - drop);
    const float height = std::max(anchor.h * (1 - .2f * dip) + (target.h - anchor.h) * grown, tall);
    const float round = std::min(width, height) / 2;
    radius = std::lerp(round, radius, std::pow(clamp((t - .9f) / .09f), 2.f));
    angle = (up ? -1.f : 1.f) * interpolate(tilt, t) * (3.14159265f / 180);
    return {target.right() - width - .41f * anchor.w * interpolate(inset, t),
            target.y + (up ? target.h - drop - height : drop), width, height};
}

}

Demo::Demo(const Example* example) : spec(example), scene(example->scene) {
    const std::string_view id = spec->id;
    if (id == "switch" || id == "checkbox" || id.starts_with("sheet") || id.starts_with("modal") || id == "window") {
        check[0] = true;
        position.to(1, true);
    }
    if (id == "segmented-control") {
        selection = 1;
        pick.to(1, true);
    }
    if (id == "radio-group") selection = 2;
    if (id == "window") check[1] = true;
    if (id == "sidebar-icon") { open.to(0, 0, 0, ease, true); selection = 1; values[5] = 1; }
    if (id == "sidebar-scroll") selection = 1;
    if (id == "glass-lens" || id == "lens") values[0] = 150;
    if (id == "corners") { values[0] = 1; selection = 1; pick.to(1, true); }
    if (id == "input-trailing") { fields[0] = "240"; fields[1] = "Kelvin"; }
    if (id == "modal-save") fields[0] = "Untitled";
    if (id == "combobox") fields[0] = "Lisbon";
}

void Showcase::drawDemo(int index, Rect stage) {
    auto& state = demos[index];
    const std::string_view id = state.spec->id;
    const auto p = palette(inStage);
    const float cx = stage.cx(), cy = stage.cy();
    const float wideControl = std::min(260.f, stage.w - 44);
    const auto center = [&](float w, float h) -> Rect { return {cx - w / 2, cy - h / 2, w, h}; };
    const auto action = [&](std::string_view text, Variant variant = Variant::Glass) {
        button(center(paint.measure(text, 14) + 32, 40), text, Action::Open, index, 0, variant);
    };

    // Example: tab-bar
    if (id == "tab-bar") {
        segments(center(224, 60), index, Action::Segment, state.selection, {"Home", "Search", "Library"}, true);
    // End example
    // Example: segmented-control
    } else if (id == "segmented-control") {
        segments(center(256, 32), index, Action::Segment, state.selection, ranges);
    // End example
    // Example: switch
    } else if (id == "switch") {
        switchControl(center(160.f * (26.f / 67.f), 26), index, 0, "Wi-Fi", state.check[0]);
    // End example
    // Example: slider
    } else if (id == "slider") {
        slider(center(wideControl, 40), index, 0, "Volume", 0, 100, 1);
    // End example
    // Example: button
    } else if (id == "button") {
        const std::array<std::string_view, 4> texts{"Cancel", "Continue", "Delete", "Remind me"};
        std::array<float, 4> widths{};
        float total = 0;
        for (int i = 0; i < 4; ++i) {
            widths[i] = paint.measure(texts[i], 14) + 32;
            total += widths[i] + (i == 0 ? 0 : 12);
        }
        const bool wrap = total > stage.w - 36;
        const float width = wrap ? widths[0] + widths[1] + widths[2] + 24 : total;
        float x = cx - width / 2, y = cy - (wrap ? 46 : 20);
        for (int i = 0; i < 4; ++i) {
            if (i == 3 && wrap) { x = cx - widths[3] / 2; y += 52; }
            const Variant variant = i == 2 ? Variant::Destructive : (i == 0 ? Variant::Glass : Variant::Filled);
            button({x, y, widths[i], 40}, texts[i], Action::Press, index, i, variant, i == 3 ? 0xff9500 : 0);
            x += widths[i] + 12;
        }
    // End example
    // Example: button-icon
    } else if (id == "button-icon") {
        // An icon alone is a 40px circle; with a label, 12 + 20 + 8 ahead of it and 16 after.
        const float labelled = 12 + 20 + 8 + paint.measure("New note", 14) + 16;
        const float left = cx - (40 + 12 + labelled) / 2;
        button({left, cy - 20, 40, 40}, "+", Action::Press, index);
        button({left + 52, cy - 20, labelled, 40}, "New note", Action::Press, index, 1, Variant::Glass, 0, false, -1, "+");
    // End example
    // Example: glass, glass-tint
    } else if (id == "glass" || id == "glass-tint") {
        const bool tinted = id == "glass-tint";
        const std::array<std::string_view, 3> names = tinted
            ? std::array<std::string_view, 3>{"Regular, blue", "Clear, blue", "Clear, pink"}
            : std::array<std::string_view, 3>{"Regular", "Clear", "Default"};
        const std::array<std::string_view, 3> descriptions{"Frosted", "See-through", "For controls"};
        // Cards 16 18 in (132 wide, or 150 tinted), corners 24, in a row that wraps, 12 apart, in the
        // stage's 24px of padding; tinted, the glass is 86% of the colour (70% on clear).
        const float width = tinted ? 150 : 132;
        const float line = std::floor(24.75f * 64) / 64, note = std::floor(19.8f * 64) / 64;
        const float height = 16 + line + (tinted ? 0 : 2 + note) + 16;
        const int columns = std::clamp(int((stage.w - 48 + 12) / (width + 12)), 1, 3);
        const int rows = (3 + columns - 1) / columns;
        for (int i = 0; i < 3; ++i) {
            const int column = i % columns, row = i / columns;
            const int count = std::min(columns, 3 - row * columns);
            const Rect at{cx - (count * (width + 12) - 12) / 2 + column * (width + 12),
                          cy - (rows * (height + 12) - 12) / 2 + row * (height + 12), width, height};
            // Interactive: a press grows and pulls it as it does a button.
            const Rect card = pressedBox(at, index, Action::Press, i, i);
            const float frost = i == 0 ? 14 : (i == 1 ? .5f : 3);
            const auto tint = tinted ? rgb(i == 2 ? 0xff375f : 0x0088ff, i == 0 ? .86f : .7f) : (i == 1 ? p.clear : p.glass);
            paint.glass(card, 24, tint, frost, 12, 1.1f, 1, 1, .42f);
            paint.text(names[i], card.x + 18, cssBaseline(card.y + 16, 15, line), 15, tinted ? rgb(0xffffff) : p.foreground, Semibold);
            if (!tinted) paint.text(descriptions[i], card.x + 18, cssBaseline(card.y + 16 + line + 2, 12, note), 12, p.foreground.alpha(.7f));
            Hit button{at, Action::Press, index, i, std::string(names[i])};
            button.pressArea = at;
            add(std::move(button));
        }
    // End example
    // Example: lens, glass-lens
    } else if (id == "lens" || id == "glass-lens") {
        const float size = state.values[0];
        const float held = std::clamp(float(state.lift.value), 0.f, 1.f);
        const float edgeX = std::max(0.f, (stage.w - size) / 2);
        state.lensX = std::clamp(state.lensX, -edgeX, edgeX);
        state.lensY = std::clamp(state.lensY, -(stage.h - size) / 2, std::max(0.f, (stage.h - size) / 2));
        auto lens = center(size, size).scaled(1 + held * .06f, 1 + held * .06f);
        lens.x += state.lensX;
        lens.y += state.lensY;
        paint.glass(lens, lens.w / 2, rgb(0xffffff, .03f), state.values[5], state.values[1] * size / 2,
                    state.values[2], state.values[3], state.values[4] + held * .16f, .62f + .2f * held, 1);
        hit(Action::Lens, index, 0, lens, "Lens. Move it with the arrow keys.");
    // End example
    // Example: input, input-trailing
    } else if (id == "input" || id == "input-trailing") {
        auto box = center(std::min(240.f, wideControl), 40);
        if (id == "input-trailing") {
            box.y -= 26;
            input(box, "Width", state.fields[0], index);
            paint.text("px", box.right() - 32, box.cy() + 4, 13, p.muted);
            box.y += 52;
            input(box, "Name", state.fields[1], index, 1, true);
        } else {
            input(box, "Name", state.fields[0], index);
        }
    // End example
    // Example: search-field, search-field-shortcut
    } else if (id.starts_with("search-field")) {
        const auto box = center(std::min(240.f, wideControl), 40);
        input(box, "Search", state.fields[0], index, 0, true);
        if (id == "search-field-shortcut" && state.fields[0].empty()) paint.text("⌘K", box.right() - 39, cy + 4, 13, p.muted, Monospace);
    // End example
    // Example: checkbox, radio-group
    } else if (id == "checkbox" || id == "radio-group") {
        const bool radio = id == "radio-group";
        const std::array<std::string_view, 3> choices = radio
            ? std::array<std::string_view, 3>{"Light", "Dark", "Automatic"}
            : std::array<std::string_view, 3>{"Show hidden files", "Keep folders on top", "Sync all albums"};
        // Rows of a 20px box and its label 8px after it: 15px labels 12px apart in the
        // checkbox example, a radio group's 14px ones 10px apart; the block centred.
        const float size = radio ? 14 : 15, line = size * 1.65f, gap = radio ? 10 : 12;
        float width = 0;
        for (const auto choice : choices) width = std::max(width, 28 + paint.measure(choice, size));
        const float top = cy - (3 * line + 2 * gap) / 2;
        for (int i = 0; i < 3; ++i) {
            check({cx - width / 2, top + (line + gap) * i, width, line}, index, i, choices[i],
                  radio ? state.selection == i : state.check[i], radio, !radio && i == 2 && state.panel == 0, size);
        }
    // End example
    // Example: stepper
    } else if (id == "stepper") {
        // A 15px label, 12px, then the 88x32 stepper, centred together.
        const auto label = "Copies: " + std::to_string(state.count);
        const float labelWidth = paint.measure(label, 15);
        const float left = cx - (labelWidth + 12 + 88) / 2;
        paint.text(label, left, cssBaseline(cy - 12.375f, 15, 24.75f), 15, p.text);
        stepper({left + labelWidth + 12, cy - 16, 88, 32}, index, state.count, 1, 10);
    // End example
    // Example: select
    } else if (id == "select") {
        // As wide as its widest choice, as a <select> is.
        float widest = 0;
        for (const auto choice : appearances) widest = std::max(widest, paint.measure(choice, 14));
        fieldChevron(center(16 + widest + 36, 40), index, "Appearance", appearances[state.choice]);
    // End example
    // Example: combobox
    } else if (id == "combobox") {
        input(center(wideControl, 40), "Choose a city", state.fields[0], index, 0, true);
        icon("↓", {cx + wideControl / 2 - 28, cy - 7, 16, 16}, p.foreground);
    // End example
    // Example: menu, menu-icons
    } else if (id == "menu" || id == "menu-icons") {
        if (overlayDemo != index || overlay != Popup::Menu || opening.value < .08) {
            button(center(40, 40), "⋯", Action::Open, index);
        }
    // End example
    // Example: context-menu
    } else if (id == "context-menu") {
        // .context-area: 420 by 220, a dashed line of 55% of the text round it (corners 20; dashes
        // 3 long and 2 apart, as Chromium draws a 1px dashed border), and its words in the middle,
        // 14px 500 with a shadow (0 1px 8px, 35% black).
        const auto area = center(std::min(420.f, stage.w - 48), 220);
        const auto dash = p.foreground.alpha(p.foreground.a * .55f);
        const Rect line = area.inset(.5f, .5f);
        const float r = 19.5f, straightW = line.w - 2 * r, straightH = line.h - 2 * r, arc = 3.14159265f * r / 2;
        const float perimeter = 2 * (straightW + straightH) + 4 * arc;
        // A point on the line at a length round it, clockwise from the top's start.
        const auto along = [&](float at) -> std::pair<float, float> {
            const std::array<float, 8> lengths{straightW, arc, straightH, arc, straightW, arc, straightH, arc};
            const std::array<std::array<float, 2>, 4> corners{{{line.right() - r, line.y + r}, {line.right() - r, line.bottom() - r},
                                                              {line.x + r, line.bottom() - r}, {line.x + r, line.y + r}}};
            for (int part = 0; part < 8; ++part) {
                if (at > lengths[part] && part < 7) { at -= lengths[part]; continue; }
                const int side = part / 2;
                if (part % 2 == 0) {
                    switch (side) {
                    case 0: return {line.x + r + at, line.y};
                    case 1: return {line.right(), line.y + r + at};
                    case 2: return {line.right() - r - at, line.bottom()};
                    default: return {line.x, line.bottom() - r - at};
                    }
                }
                const float angle = -1.5707963f + side * 1.5707963f + at / r;
                return {corners[side][0] + r * std::cos(angle), corners[side][1] + r * std::sin(angle)};
            }
            return {line.x + r, line.y};
        };
        // Each a path of its own, so no pixel of it is covered twice; round caps add half a pixel
        // at each end of its 2.
        for (float at = .5f; at < perimeter; at += 5) {
            const auto [ox, oy] = along(at);
            const Rect box{std::floor(ox) - 4, std::floor(oy) - 4, 8, 8};
            std::string d;
            for (float step = at; step <= at + 2.01f; step += .5f) {
                const auto [x, y] = along(std::min(step, perimeter));
                d += (d.empty() ? "M" : "L") + std::to_string(x - box.x) + " " + std::to_string(y - box.y);
            }
            paint.path(d, box, 8, 1, dash);
        }
        const float wide = paint.measure("Right-click here", 14, Medium);
        paint.shadow({cx - wide / 2, cy - 7 + 1, wide, 14}, 7, 7, rgb(0, .12f));
        paint.text("Right-click here", cx - wide / 2, cssBaseline(cy - 11.55f, 14, 23.1f), 14, p.foreground, Medium);
        hit(Action::Context, index, 0, area, "Photo");
    // End example
    // Example: progress
    } else if (id == "progress") {
        const float w = std::min(stage.w - 48, 280.f);
        progress({cx - w / 2, cy - 17, w, 6}, .4f);
        progress({cx - w / 2, cy + 10, w, 6}, -1);
    // End example
    // Example: spinner
    } else if (id == "spinner") {
        float x = cx - 62;
        for (int i = 0; i < 3; ++i) {
            const float size = i == 0 ? 16 : (i == 1 ? 20 : 32);
            spinner({x, cy - size / 2, size, size});
            x += size + 28;
        }
    // End example
    // Example: spinner-button
    } else if (id == "spinner-button") {
        const bool saving = now < state.loadingUntil;
        const std::string_view label = saving ? "Saving…" : "Save";
        // Its width springs (600/46) from what it held to what it now holds, measured with
        // the spinner all the way in (12 + 16 + 8 ahead of the label) or out.
        const float natural = saving ? 12 + 16 + 8 + paint.measure(label, 14) + 16 : paint.measure(label, 14) + 32;
        if (state.morphWidth.target == 0) state.morphWidth.to(natural, true);
        if (saving != state.loading) {
            state.loading = saving;
            state.spin.to(saving ? 1 : 0);
            moving = true;
        }
        state.morphWidth.to(natural);
        const bool spinning = saving || state.spin.moving() || state.spin.value > 0;
        button(center(float(state.morphWidth.value), 40), label, Action::Press, index, 0, Variant::Filled, 0, saving,
               spinning ? float(state.spin.value) : -1.f);
        moving = moving || saving;
    // End example
    // Example: press
    } else if (id == "press") {
        // Two buttons as wide as their labels, 12 apart and centred.
        const float first = paint.measure("Normal", 14) + 32, second = paint.measure("None", 14) + 32;
        const float left = cx - (first + 12 + second) / 2;
        button({left, cy - 20, first, 40}, "Normal", Action::Press, index);
        button({left + first + 12, cy - 20, second, 40}, "None", Action::Press, index, 1);
    // End example
    // Example: corners
    } else if (id == "corners") {
        // A grid, 20 apart and centred: clear glass 240 by 120 (corners 44), a button and the
        // segmented control on "week", all with --lg-corner-shape: superellipse(1 + the slider).
        paint.corners = std::exp2(1 + state.values[0]);
        const float top = cy - 116;
        paint.glass({cx - 120, top, 240, 120}, 44, p.clear, 1, 18, 1.25f, 1, 1, .58f, 1.35f);
        const float w = paint.measure("Continue", 14) + 32;
        button({cx - w / 2, top + 140, w, 40}, "Continue", Action::Press, index);
        segments({cx - 126, top + 200, 252, 32}, index, Action::Segment, state.selection, ranges);
        paint.corners = 2;
    // End example
    // Example: refraction
    } else if (id == "refraction") {
        // A grid, 20 apart and centred: clear glass 240 by 120 (corners 36) and the switch for it.
        const float w = std::min(240.f, stage.w - 48), top = cy - 86;
        paint.glass({cx - w / 2, top, w, 120}, 36, p.clear, 1, state.selection == 1 ? 0 : 18, 1.25f, 1, 1, .58f, 1.35f);
        segments({cx - 84, top + 140, 168, 32}, index, Action::Segment, state.selection, {"On", "Off"});
    // End example
    // Example: backdrop
    } else if (id == "backdrop") {
        const float w = std::min(420.f, stage.w - 48);
        auto art = center(w, w * .625f);
        paint.wallpaper(3, art, 20);
        const Rect caption{art.x + 16, art.bottom() - 80, art.w - 32, 64};
        paint.glass(caption, 22, rgb(0x282828, .62f), 4, 11);
        paint.text("Over a picture", caption.x + 16, caption.y + 27, 15, rgb(0xfafafa), Semibold);
        paint.text("Bends in every browser", caption.x + 16, caption.y + 47, 12, rgb(0xfafafa, .70f));
    // End example
    // Example: sheet, sheet-close, sheet-full-width, sheet-snap
    } else if (id.starts_with("sheet")) {
        action("Open sheet");
    // End example
    // Example: dialog
    } else if (id == "dialog") {
        action("Delete…", Variant::Destructive);
    // End example
    // Example: modal, modal-compact, modal-scroll, modal-network, modal-save, modal-print, modal-assistant, combobox-modal
    } else if (id.starts_with("modal") || id == "combobox-modal") {
        const std::string_view label = id == "modal-network" ? "Details…" : id == "modal-save" ? "Save…" :
            (id == "modal-print" || id == "modal-compact") ? "Print…" : id == "modal-assistant" ? "Add Account…" :
            id == "modal-scroll" ? "Release notes…" : id == "combobox-modal" ? "New event…" : "New project…";
        action(label);
    // End example
    // Example: toolbar
    } else if (id == "toolbar") {
        // As toolbar.tsx: groups of the field's glass 8px apart, its title and subtitle, a
        // spacer, and a 150px search field, all 36 tall and as wide as they are, centred.
        const float titleWidth = std::max(paint.measure("Library", 15, Bold), paint.measure("24 albums", 11)) + 8;
        const float total = 84 + 8 + titleWidth + 8 + 8 + 84 + 8 + 84 + 8 + 150;
        float x = cx - total / 2;
        const float y = cy - 18;
        toolbarGroup({x, y, 84, 36}, index, 20, {"M11 4 6 9l5 5", "m7 4 5 5-5 5"}, -1, 21);
        x += 92;
        paint.text("Library", x + 4, cssBaseline(y + 2.4f, 15, 18), 15, p.text, Bold);
        paint.text("24 albums", x + 4, cssBaseline(y + 20.4f, 11, 13.2f), 11, p.quiet);
        x += titleWidth + 16;
        toolbarGroup({x, y, 84, 36}, index, 22, {"M3.5 3.5h4v4h-4zM10.5 3.5h4v4h-4zM3.5 10.5h4v4h-4zM10.5 10.5h4v4h-4z",
                                                 "M6.5 5h8M6.5 9h8M6.5 13h8M3.5 5h.01M3.5 9h.01M3.5 13h.01"}, 22 + state.selection);
        x += 92;
        toolbarGroup({x, y, 84, 36}, index, 24, {"M9 11V2.5M6 5l3-3 3 3M4.5 8.5v6h9v-6", "M9 3.5v11M3.5 9h11"});
        x += 92;
        input({x, y, 150, 36}, "Search", state.fields[0], index, 0, true);
    // End example
    // Example: scroll-area
    } else if (id == "scroll-area") {
        // A window 420 by 320 (corners 14, a hairline, 0 12px 40px of shadow), its Toolbar over a
        // ScrollArea whose bar is the toolbar's 56: what scrolls starts below it and softens as it
        // passes up behind it. Each note a paragraph, 10 above and below and a line under it.
        static constexpr std::array<const char*, 4> notes{
            "Glass that's held in the bar bends what scrolls under it.",
            "What passes behind the bar goes out of focus, and fades by more than half.",
            "It ends in a line at the bar's foot, which shows once anything has passed under.",
            "The scroller starts below the bar, so it's never softened with the rest."};
        // It keeps its size: where the stage is narrower, it starts at the stage's padding and runs
        // on past the far edge.
        const Rect window{stage.x + std::max(24.f, (stage.w - 420) / 2), cy - 160, 420, 320};
        paint.shadow({window.x, window.y + 12, window.w, window.h}, 14, 24, rgb(0, .06f));
        paint.fill(window, 14, p.background);
        const Rect view = window.inset(1, 1);
        const Rect bar{view.x, view.y, view.w, 56};
        const auto held = paint.clip(view);
        const auto behind = paint.grab(bar);
        float y = view.y + 56 + 4 - state.scrolls[0];
        for (int i = 0; i < 24; ++i) {
            const std::string name = "Note " + std::to_string(i + 1);
            paint.text(name, view.x + 16, cssBaseline(y + 10, 14, 23.1f), 14, p.foreground, Bold);
            const Span body{notes[i % notes.size()], 0, nullptr};
            const float h = richText(&body, 1, {view.x + 16, y + 33.1f, view.w - 32, 0}, 14, 23.1f,
                                     p.foreground.alpha(p.foreground.a * .6f), Regular, true);
            y += 33.1f + h + 10;
            paint.fill({view.x + 16, y, view.w - 32, 1}, 0, p.foreground.alpha(.1f));
            y += 1;
        }
        state.scrollLimits[0] = std::max(0.f, y + 16 + state.scrolls[0] - view.bottom());
        Hit area{view, Action::Scroll, index, 0, "Notes"};
        area.upper = state.scrollLimits[0] + 2;
        add(std::move(area));
        paint.soften(bar, false, behind);
        paint.restore(held);
        paint.outline(window, 14, 1, p.line);
        // The toolbar, 12 in: its title, a spacer, and a New Note group of one.
        paint.text("Notes", view.x + 16, cssBaseline(view.y + 14.4f, 15, 18), 15, p.text, Bold);
        paint.text("24 notes", view.x + 16, cssBaseline(view.y + 32.4f, 11, 13.2f), 11, p.quiet);
        toolbarGroup({view.right() - 12 - 36, view.y + 12, 36, 36}, index, 1, {"M9 3.5v11M3.5 9h11"}, -1, -1, std::nullopt,
                     std::nullopt, 1.5f);
    // End example
    // Example: window
    } else if (id == "window") {
        windowDemo(state, index, stage);
    // End example
    // Example: sidebar, sidebar-icon, sidebar-rows, sidebar-scroll
    } else if (id.starts_with("sidebar")) {
        appDemo(state, index, stage);
    // End example
    }
}

// A sidebar's groups as SidebarGroup lays them out: a 24px label (11px, 600) 8px in, rows 30 tall
// 2 apart, 14 between groups, each an 18-unit icon (1.6 wide, in the fill colour) 8px in and its
// 13px label at 34; the chosen row on --lg-sidebar-selection, one under a mouse on --lg-highlight.
float Showcase::sidebarRows(Rect column, float y, int demo, int first, int chosen, const std::vector<SideGroup>& groups,
                            bool labels) {
    const auto p = palette(inStage);
    int item = first;
    for (size_t g = 0; g < groups.size(); ++g) {
        if (g) y += 14;
        if (labels && !groups[g].title.empty()) {
            paint.text(groups[g].title, column.x + 8, cssBaseline(y + (24 - 13.75f) / 2, 11, 13.75f), 11, p.quiet, Bold);
            y += 24;
        }
        for (size_t i = 0; i < groups[g].rows.size(); ++i, ++item) {
            if (i) y += 2;
            const Rect row{column.x, y, column.w, 30};
            if (item - first == chosen) paint.fill(row, 8, p.selected);
            else if (!touching && row.contains(hoverX, hoverY)) paint.fill(row, 8, p.highlight);
            paint.path(groups[g].rows[i].icon, {row.x + 8, row.y + 6, 18, 18}, 18, 1.6f, p.fill);
            if (labels) paint.text(groups[g].rows[i].label, row.x + 34, cssBaseline(row.y + 6.875f, 13, 16.25f), 13, p.text, Medium);
            hit(Action::Segment, demo, item, row, groups[g].rows[i].label);
            y += 30;
        }
    }
    return y;
}

// window.tsx: a Sidebar beside a toolbar and a card of glass holding one of every control, laid
// out as the browser lays it out; on a phone the sidebar is away and the card wraps its rows.
void Showcase::windowDemo(Demo& state, int index, Rect stage) {
    const auto p = palette(inStage);
    const bool phone = paint.bounds().w < 768;
    const float outerWidth = phone ? std::min(422.f, std::max(374.f, stage.w - 48)) : std::min(680.f, stage.w - 48);
    const Rect outer{phone && outerWidth > stage.w - 48 ? stage.x + 24 : stage.cx() - outerWidth / 2, stage.cy() - 240, outerWidth, 480};
    float x = outer.x;
    if (!phone) {
        const Rect panel{outer.x + 68, outer.y + 8, 180, 464};
        paint.glass(panel, 16, inStage ? rgb(0x131313, .62f) : rgb(0xe3e2e1, .6f), 16, 12, 1, .5f, 1, inStage ? .18f : .42f);
        const std::vector<SideGroup> groups{
            {"Library", {{"Controls", "M3 6h6M13 6h2M3 12h2M9 12h6M11 4v4M7 10v4"}, {"Sheet", "M3 4.5h12v9H3zM3 10.5h12"},
                         {"Dialog", "M3 4h12v8H8l-3 2.5V12H3zM9 6.5v2.5M9 10.2v.1"}}},
            {"Favourites", {{"Recents", "M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v3l2 1.5"},
                            {"Trash", "M4 5.5h10M7 5.5V4h4v1.5M5.5 5.5l.5 9h6l.5-9"}}}};
        sidebarRows({panel.x + 10, panel.y, 160, panel.h}, panel.y + 10, index, 40, state.page, groups, true);
        x = outer.x + 260;
    }
    const float width = outer.right() - x;
    // The toolbar: back and forward, a spacer, the views, Add alone on its glass, and a 130px search field.
    const float top = outer.y;
    toolbarGroup({x, top, 84, 36}, index, 20, {"M11 4 6 9l5 5", "m7 4 5 5-5 5"}, -1, 21);
    input({outer.right() - 130, top, 130, 36}, "Search", state.fields[0], index, 0, true);
    toolbarGroup({outer.right() - 182, top, 44, 36}, index, 24, {"M9 3.5v11M3.5 9h11"});
    toolbarGroup({outer.right() - 274, top, 84, 36}, index, 22, {"M3.5 3.5h4v4h-4zM10.5 3.5h4v4h-4zM3.5 10.5h4v4h-4zM10.5 10.5h4v4h-4z",
                                                                  "M6.5 5h8M6.5 9h8M6.5 13h8M3.5 5h.01M3.5 9h.01M3.5 13h.01"},
                 22 + int(state.values[5]));

    // The card: 20px in, its rows 16px apart; a row's items 12px apart, wrapped as flex-wrap wraps.
    const float inner = width - 40;
    const float switchWidth = paint.measure("Switch", 14) + 12 + 62.1f;
    const float checkboxWidth = 28 + paint.measure("Checkbox", 14);
    const auto countLabel = "Count " + std::to_string(state.count);
    const float countWidth = paint.measure(countLabel, 14) + 8 + 88;
    const bool firstWraps = switchWidth + 12 + checkboxWidth + 12 + countWidth > inner;
    const float firstHeight = firstWraps ? 26 + 12 + 32 : 32;
    float widest = 0;
    for (const auto choice : appearances) widest = std::max(widest, paint.measure(choice, 14));
    const float selectWidth = 16 + widest + 36;
    const bool thirdWraps = selectWidth + 12 + 252 > inner;
    const float thirdHeight = thirdWraps ? 40 + 12 + 32 : 40;
    const float cardHeight = 20 + firstHeight + 16 + 23.1f + 16 + thirdHeight + 16 + 40 + 16 + 6 + 16 + 40 + 20;
    const Rect card{x, top + 52, width, cardHeight};
    paint.glass(card, 24, p.glass, 14, 12, 1.1f, 1, 1, .42f);
    const float left = card.x + 20;
    float y = card.y + 20;
    {
        const float line = firstWraps ? 26 : 32;
        paint.text("Switch", left, cssBaseline(y + (line - 23.1f) / 2, 14, 23.1f), 14, p.text);
        switchControl({left + paint.measure("Switch", 14) + 12, y + (line - 26) / 2, 62.1f, 26}, index, 0, "Switch", state.check[0]);
        check({left + switchWidth + 12, y + (line - 23.1f) / 2, checkboxWidth, 23.1f}, index, 1, "Checkbox", state.check[1]);
        float countX = left + switchWidth + 12 + checkboxWidth + 12, countY = y;
        if (firstWraps) { countX = left; countY = y + 26 + 12; }
        paint.text(countLabel, countX, cssBaseline(countY + (32 - 23.1f) / 2, 14, 23.1f), 14, p.text);
        stepper({countX + paint.measure(countLabel, 14) + 8, countY, 88, 32}, index, state.count, 0, 9);
        y += firstHeight + 16;
    }
    {
        const std::array<std::string_view, 3> radios{"One", "Two", "Three"};
        float radioX = left;
        for (int i = 0; i < 3; ++i) {
            const float itemWidth = 28 + paint.measure(radios[i], 14);
            check({radioX, y, itemWidth, 23.1f}, index, 30 + i, radios[i], state.radio == i, true);
            radioX += itemWidth + 16;
        }
        y += 23.1f + 16;
    }
    {
        fieldChevron({left, y, selectWidth, 40}, index, "Pop-up", appearances[state.choice]);
        if (thirdWraps) segments({left, y + 52, 252, 32}, index, Action::Segment, state.selection, {"Day", "Week", "Month"});
        else segments({left + selectWidth + 12, y + 4, 252, 32}, index, Action::Segment, state.selection, {"Day", "Week", "Month"});
        y += thirdHeight + 16;
    }
    slider({left, y, inner, 40}, index, 0, "Volume", 0, 100, 1);
    y += 40 + 16;
    progress({left, y, inner, 6}, .4f);
    y += 6 + 16;
    const float sheetWidth = paint.measure("Show Sheet", 14) + 32, alertWidth = paint.measure("Show Alert", 14) + 32;
    button({left, y, sheetWidth, 40}, "Show Sheet", Action::Open, index, 1);
    button({left + sheetWidth + 12, y, alertWidth, 40}, "Show Alert", Action::Open, index, 2);
    button({left + sheetWidth + alertWidth + 24, y, paint.measure("Prominent", 14) + 32, 40}, "Prominent", Action::Press, index, 3,
           Variant::Filled);
}

void Showcase::popup() {
    if (overlay == Popup::None || overlayDemo < 0) return;
    const float openness = std::clamp(float(opening.value), 0.f, 1.f);
    if (openness <= 0) return;
    const auto& demo = demos[overlayDemo];
    inStage = dark() || (demo.scene < 4 && overlay != Popup::Dialog && overlay != Popup::Modal && overlay != Popup::Sheet);
    // A modal owns interaction until dismissal, including its closing transition.
    hits.clear();
    if (overlay == Popup::Menu || overlay == Popup::Select || overlay == Popup::Combo) listPopup(demos[overlayDemo], openness);
    else modal(demos[overlayDemo], openness);
    inStage = dark();
}

void Showcase::listPopup(Demo& demo, float openness) {
    auto list = options(demo, overlay);
    if (overlay == Popup::Combo && demo.panel != 0 && !demo.fields[0].empty()) {
        std::erase_if(list, [&](std::string_view entry) {
            auto candidate = std::string(entry), needle = demo.fields[0];
            auto lower = [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); };
            std::transform(candidate.begin(), candidate.end(), candidate.begin(), lower);
            std::transform(needle.begin(), needle.end(), needle.begin(), lower);
            return candidate.find(needle) == std::string::npos;
        });
    }
    if (list.empty()) list.push_back("No results");
    const auto p = palette(inStage);
    const auto bounds = paint.bounds();
    hit(Action::Close, overlayDemo, 0, bounds, "Dismiss");
    const float w = std::max(168.f, std::min(275.f, trigger.w));
    const float naturalHeight = 16 + 29 * static_cast<float>(list.size());
    const bool morph = overlay == Popup::Menu && trigger.w > 0;
    const float below = bounds.h - (morph ? trigger.y : trigger.bottom()) - 6;
    const float above = (morph ? trigger.bottom() : trigger.y) - 6;
    const bool up = naturalHeight > below && above > below;
    const float height = std::min(naturalHeight, std::max(44.f, up ? above : below));
    const float left = std::clamp(morph ? trigger.right() - w : trigger.x, 6.f, std::max(6.f, bounds.w - w - 6.f));
    const float top = up ? (morph ? trigger.bottom() : trigger.y - 5) - height : (morph ? trigger.y : trigger.bottom() + 5);
    const Rect target{left, top, w, height};
    float corner = 19, angle = 0;
    const float scale = morph ? 1 : .63f + .37f * openness;
    const auto card = morph ? menuShape(trigger, target, up, openness, corner, angle) : target.scaled(scale, scale);
    const float surfaceAlpha = morph ? std::min(openness / .08f, 1.f) : openness;
    paint.glass(card, corner, p.glass.alpha(.82f), 9, 12, 1.1f, .8f, 1, .38f, 1.3f, surfaceAlpha, angle);
    const bool closing = opening.target == 0;
    const float rowsAlpha = morph ? std::clamp(closing ? (openness - .55f) / .45f : (openness - .3f) / .4f, 0.f, 1.f) : openness;
    if (morph && openness < .22f) icon("⋯", {card.cx() - 9, card.cy() - 9, 18, 18},
                                       p.foreground.alpha(std::clamp(1 - (openness - .06f) / .16f, 0.f, 1.f)));
    const auto before = paint.clip(card.inset(3, 5));
    const float rowScroll = std::min(previewScroll, std::max(0.f, naturalHeight - height));
    // As menu.tsx: the items are larger than the glass they're in until it's most of the
    // card's width, laid out from its top about its middle and clipped to it.
    const float rows = morph ? std::min(1.f, 1.3f * card.w / w) : scale;
    const float across = morph ? card.x + (card.w - w * rows) / 2 : card.x;
    const float downFrom = morph && up ? card.bottom() - height * rows : card.y;
    for (int i = 0; i < static_cast<int>(list.size()); ++i) {
        const Rect row{across + 7 * rows, downFrom + 8 * rows + 29 * rows * i - rowScroll, (w - 14) * rows, 28 * rows};
        if (list[i].empty()) {
            paint.fill({row.x + 3, row.cy(), row.w - 6, 1}, 0, p.foreground.alpha(.15f * rowsAlpha));
            continue;
        }
        const bool enabled = list[i] != "Oslo" && (list[i] != "Share…" || std::string_view(demo.spec->id) != "context-menu");
        const bool red = list[i] == "Delete" || list[i] == "Move to Trash";
        const auto ink = red ? rgb(0xff4245) : p.foreground;
        if (isHeld(Action::Choose, overlayDemo, i + 1)) paint.fill(row, 7, p.selected);
        paint.text(list[i], row.x + 10 * rows, row.cy() + 4 * rows, 13 * rows, ink.alpha((enabled ? 1.f : .42f) * rowsAlpha), Medium);
        if (enabled && rowsAlpha > .5f && list[i] != "No results") hit(Action::Choose, overlayDemo, i + 1, row, list[i]);
    }
    paint.restore(before);
    if (overlay == Popup::Combo) input(trigger, "Choose a city", demo.fields[0], overlayDemo, 0, true);
}

void Showcase::modal(Demo& demo, float openness) {
    const std::string_view id = demo.spec->id;
    const bool sheet = overlay == Popup::Sheet;
    const bool dialog = overlay == Popup::Dialog;
    const bool full = id == "sheet-full-width";
    const bool snap = id == "sheet-snap";
    const auto p = palette(inStage);
    const auto bounds = paint.bounds();
    Rect box;
    if (sheet) {
        // As .lg-sheet-panel: in from the window's edges by its gap (20 from 700 wide), at most
        // 580 wide; full width it spans the bottom edge and hangs a 96px tail below it.
        const float gap = bounds.w >= 700 ? 20 : 8;
        const float width = full ? bounds.w : std::min(bounds.w - 2 * gap, 580.f);
        const float most = full ? bounds.h - 24 : bounds.h - 2 * gap - 18;
        float heights[3] = {std::min(240.f, most)};
        sheetRestCount = 1;
        if (snap) {
            heights[0] = 148;
            heights[1] = 355;
            heights[2] = bounds.h * .95f;
            sheetRestCount = 3;
        }
        float tallest = 0;
        for (int i = 0; i < sheetRestCount; ++i) tallest = std::max(tallest, std::min(heights[i], most));
        const float top = bounds.h - (full ? 0 : gap) - tallest;
        for (int i = 0; i < sheetRestCount; ++i) sheetRests[i] = std::max(0.f, tallest - std::min(heights[i], most));
        sheetClosed = bounds.h - top + 48;
        sheetRoom = std::max(1.f, tallest);
        sheetAt = std::min(sheetAt, sheetRestCount - 1);
        if (!sheetMeasured) {
            sheetMeasured = true;
            sheetY.to(sheetClosed, true);
            sheetRest();
        } else if (!sheetDrag || !sheetDrag->held) {
            // Resized, it's put where it now belongs.
            const float want = sheetLeaving ? sheetClosed : sheetRests[sheetAt];
            if (sheetY.target != want) sheetY.to(want, !sheetY.moving());
        }
        const float y = float(sheetY.value);
        box = {bounds.cx() - width / 2, top + y, width, tallest + (full ? 96 : 0)};
        // The page dims as far as the sheet has come: as an iPad's, only on the way to its tallest.
        const int from = sheetRestCount - 1;
        const float clear = from > 0 ? sheetRests[from - 1] : sheetClosed;
        const float dim = from > 0 ? sheetRests[from] : sheetRests[0];
        paint.fill(bounds, 0, rgb(0, .2f * std::clamp((clear - y) / std::max(1.f, clear - dim), 0.f, 1.f)));
        openness = 1;
    } else paint.fill(bounds, 0, rgb(0, .2f * openness));
    hit(Action::Close, overlayDemo, 0, bounds, "Dismiss");
    if (!sheet) {
        const float idealWidth = dialog ? 300 : (demo.panel > 0 && id == "modal-save" ? 620 : 476);
        const float width = std::min(idealWidth, bounds.w - 20);
        const float desired = dialog ? 144 : id == "modal-scroll" ? 430.f :
            id == "modal-network" || id == "modal-print" ? 388.f : 316.f;
        const float height = std::min(desired, bounds.h - 25);
        box = {bounds.cx() - width / 2, bounds.cy() - height / 2 + (dialog ? 0 : (1 - openness) * 24), width, height};
        const float scale = (dialog ? .92f : .88f) + (dialog ? .08f : .12f) * openness;
        box = box.scaled(scale, scale);
    }
    const float radius = sheet ? (full ? 28.f : 36.f) : dialog ? 27.f : 28.f;
    paint.glass(box, radius, (inStage ? rgb(0x1c1c1f, .86f) : rgb(0xffffff, .90f)).alpha(.88f * openness),
                sheet ? 16 : 17, 14, .85f, .55f, 1, .37f, 1.16f, openness);
    paint.outline(box, radius, sheet ? .5f : 1, p.edge.alpha(p.edge.a * openness));
    if (sheet) {
        // Anywhere on the panel drags it; the grabber also steps it through its heights.
        hit(Action::Option, overlayDemo, 13, box, "Sheet");
        paint.fill({box.cx() - 18, box.y + 7, 36, 4}, 2, p.muted.alpha(.56f));
        hit(Action::Option, overlayDemo, 12, {box.cx() - 30, box.y, 60, 24}, "Drag sheet");
    }

    const auto guard = paint.clip(box.inset(10, 8));
    const std::string_view title = dialog ? "Delete “Notes”?" :
        sheet ? (snap ? "Places" : "Share album") : id == "modal-assistant" ? "Add Account" :
        id == "combobox-modal" ? "New event" : id == "modal-save" ? "Save" :
        id == "modal-network" ? "Wi-Fi" : id == "modal-compact" || id == "modal-print" ? "Print" :
        id == "modal-scroll" ? "Release notes" : "New project";
    const auto header = Rect{box.x + 20, box.y + (sheet ? 20.f : 15.f), box.w - 40, 37};
    if (dialog) {
        paint.text(title, box.x + 20, box.y + 33, 13, p.foreground, Semibold);
        paint.paragraph("This item will be deleted immediately. You can’t undo this action.",
                        {box.x + 20, box.y + 38, box.w - 40, 45}, 13, 16.9f, p.foreground);
        const float w = (box.w - 40) / 2;
        button({box.x + 16, box.bottom() - 47, w, 32}, "Cancel", Action::Close, overlayDemo, 1);
        button({box.right() - 16 - w, box.bottom() - 47, w, 32}, "Delete",
               Action::Close, overlayDemo, 2, Variant::Destructive);
        paint.restore(guard);
        return;
    }
    paint.center(title, header, 17, p.foreground, Semibold);
    if (!dialog && (!sheet || id == "sheet-close")) button({box.x + 17, header.cy() - 14, 28, 28}, "×", Action::Close, overlayDemo, 1);
    const auto body = Rect{box.x + 22, header.bottom() + 9, box.w - 44, box.bottom() - header.bottom() - 65};
    const auto bodyClip = paint.clip(body);
    sheetBody = sheet && snap ? body : Rect{};
    if (sheet && snap) {
        for (int i = 0; i < 30; ++i) {
            const float y = body.y + 37 * i - previewScroll;
            paint.fill({body.x, y, body.w, .7f}, 0, p.line);
            paint.text("Place " + std::to_string(i + 1), body.x + 4, y + 25, 14, p.foreground);
        }
    } else if (sheet) {
        paint.paragraph("Anyone with the link can see these photos.", body, 14, 21, p.muted);
        paint.text("Allow comments", body.x, body.y + 52, 14, p.foreground);
        switchControl({body.right() - 62, body.y + 34, 62, 26}, overlayDemo, 0, "Allow comments", demo.check[0]);
    } else {
        overlayForm(demo, body, p.foreground, p.muted);
    }
    paint.restore(bodyClip);

    if (!snap) {
        const auto primary = dialog ? "Delete" : sheet ? "Copy link" :
            id == "modal-assistant" ? (demo.panel >= 3 ? "Done" : "Continue") :
            id == "modal-scroll" ? "Done" : id == "combobox-modal" ? "Create" : id == "modal-save" ? "Save" :
            id == "modal-network" ? "OK" : id.starts_with("modal-p") || id == "modal-compact" ? "Print" : "Create";
        const float y = box.bottom() - 47;
        const float actionWidth = std::max(75.f, paint.measure(primary, 13) + 25);
        button({body.right() - actionWidth, y, actionWidth, 34}, primary,
               id == "modal-assistant" && demo.panel < 3 ? Action::Option : Action::Close, overlayDemo, 11,
               dialog ? Variant::Destructive : Variant::Filled);
        button({body.right() - actionWidth - 82, y, 74, 34}, "Cancel", Action::Close, overlayDemo, 1);
    }
    paint.restore(guard);
}

float Showcase::overlayForm(Demo& demo, Rect body, Color label, Color quiet) {
    const std::string_view id = demo.spec->id;
    float y = body.y;
    const auto row = [&](std::string_view caption, int field) {
        float x = body.x;
        if (body.w > 320) {
            paint.text(caption, x, y + 21, 13, label);
            x += 104;
        }
        input({x, y, body.right() - x, 33}, caption, demo.fields[field], overlayDemo, field);
        y += 41;
    };
    const auto toggle = [&](std::string_view caption, int field) {
        paint.text(caption, body.x, y + 19, 13, label);
        switchControl({body.right() - 62, y + 1, 62, 26}, overlayDemo, field, caption, demo.check[field]);
        y += 38;
    };

    if (id == "modal-save") {
        row("Save As", 0); row("Tags", 1); row("Where", 2);
        button({body.x, y, 144, 30}, demo.panel == 0 ? "Show the browser" : "Hide the browser", Action::Option, overlayDemo, 10);
        if (demo.panel > 0) {
            y += 40;
            for (const auto name : {"Documents", "Downloads", "Desktop"}) {
                paint.text(name, body.x + 15, y, 13, label);
                y += 23;
            }
        }
    } else if (id == "modal-network") {
        row("Configure IPv4", 0); row("IP address", 1); row("Router", 2);
        toggle("Limit IP address tracking", 0); toggle("Low data mode", 1);
    } else if (id == "modal-print" || id == "modal-compact") {
        row("Printer", 0); row("Presets", 1);
        paint.text("Copies: " + std::to_string(demo.count), body.x, y + 20, 13, label);
        stepper({body.right() - 88, y, 88, 32}, overlayDemo, demo.count, 1, id == "modal-print" ? 99 : 10);
        y += 38;
        check({body.x, y, body.w, 23}, overlayDemo, 0, "Print in colour", demo.check[0]);
        check({body.x, y + 28, body.w, 23}, overlayDemo, 1, "Double-sided", demo.check[1]);
    } else if (id == "modal-assistant") {
        if (demo.panel == 0) {
            check({body.x, y, body.w, 25}, overlayDemo, 0, "Personal", demo.selection == 0, true);
            check({body.x, y + 31, body.w, 25}, overlayDemo, 1, "Work", demo.selection == 1, true);
        } else if (demo.panel == 1) {
            row("Email", 0); row("Password", 1);
        } else if (demo.panel == 2) {
            toggle("Mail", 0); toggle("Contacts", 1); toggle("Calendars", 2);
        } else {
            progress({body.x, y + 27, body.w, 6}, 1);
            paint.text("Account added", body.x, y + 17, 14, label);
        }
    } else if (id == "modal-scroll") {
        hit(Action::Scroll, overlayDemo, 0, body, "Release notes");
        for (int i = 0; i < 12; ++i) {
            paint.paragraph("Glass that bends what's behind it, a lens that lifts as it's held, and springs that take up where a drag lets go.",
                            {body.x, y + 66 * i - previewScroll, body.w, 63}, 13, 19, quiet);
        }
    } else if (id == "combobox-modal") {
        row("Title", 0); row("Time zone", 1);
    } else {
        row("Name", 0); row("Description", 1);
        toggle("Share with the team", 0);
    }
    return y;
}

}
