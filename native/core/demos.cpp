#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>

namespace liquidui {

namespace {

const std::vector<std::string_view> ranges{"Day", "Week", "Month"};
const std::vector<std::string_view> places{"Bergen", "Copenhagen", "Helsinki", "Oslo", "Reykjavík", "Stockholm"};
const std::vector<std::string_view> appearances{"Automatic", "Light", "Dark"};
const std::vector<std::string_view> folders{"Recently Added", "Artists", "Albums", "Songs", "Playlists", "Favourites", "Recents", "Trash"};

std::vector<std::string_view> options(const Demo& state, Popup kind) {
    const std::string_view name = state.spec->id;
    if (kind == Popup::Select) return appearances;
    if (kind == Popup::Combo) return places;
    if (name == "context-menu") return {"Open", "Get Info", "Rename", "", "Duplicate", "Share…", "", "Move to Trash"};
    if (name == "menu-icons") return {"New Folder", "Share…", "Duplicate", "", "Move to Trash"};
    return {"Rename", "Duplicate", "", "Delete"};
}

}

Demo::Demo(const Example* example) : spec(example), scene(example->scene) {
    const std::string_view id = spec->id;
    if (id == "switch" || id == "checkbox" || id.starts_with("sheet") || id.starts_with("modal")) {
        check[0] = true;
        position.to(1, true);
    }
    if (id == "segmented-control") {
        selection = 1;
        pick.to(1, true);
    }
    if (id == "radio-group") selection = 2;
    if (id == "glass-lens" || id == "lens") values[0] = 150;
    if (id == "corners") values[0] = 1;
    if (id == "input-trailing") { fields[0] = "240"; fields[1] = "Kelvin"; }
    if (id == "modal-save") fields[0] = "Untitled";
}

void Showcase::drawDemo(int index, Rect stage) {
    auto& state = demos[index];
    const std::string_view id = state.spec->id;
    const auto p = palette(inStage);
    const float cx = stage.cx(), cy = stage.cy();
    const float wideControl = std::min(260.f, stage.w - 44);
    const auto center = [&](float w, float h) -> Rect { return {cx - w / 2, cy - h / 2, w, h}; };
    const auto action = [&](std::string_view text, Variant variant = Variant::Glass) {
        button(center(paint.measure(text, 13, Medium) + 32, 40), text, Action::Open, index, 0, variant);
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
            widths[i] = paint.measure(texts[i], 13, Medium) + 32;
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
        button({cx - 77, cy - 20, 40, 40}, "+", Action::Press, index);
        button({cx - 25, cy - 20, 102, 40}, "New note", Action::Press, index, 1);
        icon("+", {cx - 15, cy - 7, 14, 14}, p.foreground);
    // End example
    // Example: glass, glass-tint
    } else if (id == "glass" || id == "glass-tint") {
        const bool tinted = id == "glass-tint";
        const std::array<std::string_view, 3> names = tinted
            ? std::array<std::string_view, 3>{"Regular, blue", "Clear, blue", "Clear, pink"}
            : std::array<std::string_view, 3>{"Regular", "Clear", "Default"};
        const std::array<std::string_view, 3> descriptions{"Frosted", "See-through", "For controls"};
        const float width = tinted ? 150 : 132;
        const float height = tinted ? 55 : 77;
        const int columns = std::clamp(int((stage.w - 36 + 12) / (width + 12)), 1, 3);
        const int rows = (3 + columns - 1) / columns;
        for (int i = 0; i < 3; ++i) {
            const int column = i % columns, row = i / columns;
            const int count = std::min(columns, 3 - row * columns);
            Rect card{cx - (count * (width + 12) - 12) / 2 + column * (width + 12),
                      cy - (rows * (height + 12) - 12) / 2 + row * (height + 12), width, height};
            if (isHeld(Action::Press, index, i) && !reduced) card = card.scaled(1.04f, 1.04f);
            const float frost = i == 0 ? 14 : (i == 1 ? .5f : 3);
            const auto tint = tinted ? rgb(i == 2 ? 0xff375f : 0x0088ff, i == 0 ? .55f : .38f) : (i == 1 ? p.clear : p.glass);
            paint.glass(card, 24, tint, frost, 12, 1.1f, 1, 1, .42f);
            paint.text(names[i], card.x + 18, card.y + 29, 15, p.foreground, Semibold);
            if (!tinted) paint.text(descriptions[i], card.x + 18, card.y + 49, 12, p.foreground.alpha(.7f));
            hit(Action::Press, index, i, card, names[i]);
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
        const float width = radio ? 92 : 151;
        for (int i = 0; i < 3; ++i) {
            check({cx - width / 2, cy - 38 + 27.f * i, width, 22}, index, i, choices[i],
                  radio ? state.selection == i : state.check[i], radio, !radio && i == 2 && state.panel == 0);
        }
    // End example
    // Example: stepper
    } else if (id == "stepper") {
        paint.text("Copies: " + std::to_string(state.count), cx - 76, cy + 5, 15, p.foreground);
        button({cx + 9, cy - 16, 32, 32}, "−", Action::Step, index, -1);
        button({cx + 43, cy - 16, 32, 32}, "+", Action::Step, index, 1);
    // End example
    // Example: select
    } else if (id == "select") {
        fieldChevron(center(130, 40), index, "Appearance", appearances[state.selection]);
    // End example
    // Example: combobox
    } else if (id == "combobox") {
        input(center(wideControl, 40), "Choose a city", state.fields[0], index, 0, true);
        icon("↓", {cx + wideControl / 2 - 28, cy - 7, 16, 16}, p.foreground);
    // End example
    // Example: menu, menu-icons
    } else if (id == "menu" || id == "menu-icons") {
        button(center(40, 40), "⋯", Action::Open, index);
    // End example
    // Example: context-menu
    } else if (id == "context-menu") {
        auto area = center(std::min(248.f, wideControl), 116);
        paint.glass(area, 24, p.clear, 1.5f);
        paint.center("Right-click here", area, 15, p.foreground, Medium);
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
        for (int i = 0; i < 3; ++i) {
            const float size = i == 0 ? 16 : (i == 1 ? 20 : 32);
            spinner({cx + 43 * (i - 1) - size / 2, cy - size / 2, size, size});
        }
    // End example
    // Example: spinner-button
    } else if (id == "spinner-button") {
        const bool saving = now < state.loadingUntil;
        button(center(saving ? 105 : 84, 40), "Save", Action::Press, index, 0, Variant::Filled, 0, saving);
        moving = moving || saving;
    // End example
    // Example: press
    } else if (id == "press") {
        button({cx - 86, cy - 20, 80, 40}, "Normal", Action::Press, index);
        button({cx + 6, cy - 20, 80, 40}, "None", Action::Press, index, 1);
    // End example
    // Example: refraction, corners
    } else if (id == "refraction" || id == "corners") {
        const bool corners = id == "corners";
        const float w = std::min(240.f, stage.w - 48);
        paint.glass({cx - w / 2, cy - 92, w, 120}, corners ? 44 : 36, p.clear, 1,
                    state.selection == 1 && !corners ? 0 : 18, 1.25f, 1, 1, .58f);
        if (corners) button({cx - 40, cy + 39, 80, 40}, "Continue", Action::Press, index);
        segments({cx - (corners ? 125 : 84), cy + (corners ? 96 : 43), corners ? 250.f : 168.f, 32},
                 index, Action::Segment, state.selection, corners ? ranges : std::vector<std::string_view>{"On", "Off"});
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
        const float w = std::min(615.f, stage.w - 38);
        const auto bar = center(w, 40);
        segments({bar.x, bar.y, 76, 40}, index, Action::Segment, state.selection, {"‹", "›"});
        if (w > 385) {
            paint.text("Library", bar.x + 88, bar.cy() - 2, 14, p.foreground, Semibold);
            paint.text("24 albums", bar.x + 88, bar.cy() + 13, 11, p.muted);
        }
        segments({bar.right() - 250, bar.y, 88, 40}, index, Action::Segment, state.selection, {"Grid", "List"});
        button({bar.right() - 154, bar.y, 35, 40}, "+", Action::Press, index, 3);
        input({bar.right() - 112, bar.y, 112, 40}, "Search", state.fields[0], index, 0, true);
    // End example
    // Example: scroll-area
    } else if (id == "scroll-area") {
        const float w = std::min(420.f, stage.w - 44);
        auto window = center(w, std::min(300.f, stage.h - 20));
        paint.fill(window, 20, p.background);
        paint.outline(window, 20, 1, p.line);
        auto before = paint.clip(window.inset(1, 4));
        for (int i = 0; i < 24; ++i) {
            const float y = window.y + 76 + 40 * i - previewScroll;
            paint.text("Note " + std::to_string(i + 1), window.x + 16, y, 14, p.foreground);
            paint.fill({window.x + 16, y + 13, window.w - 32, 1}, 0, p.line);
        }
        paint.restore(before);
        paint.glass({window.x + 4, window.y + 4, window.w - 8, 50}, 14, p.glass);
        paint.text("Notes", window.x + 15, window.y + 28, 15, p.foreground, Semibold);
        paint.text("24 notes", window.x + 15, window.y + 43, 11, p.muted);
        button({window.right() - 48, window.y + 9, 32, 32}, "+", Action::Press, index);
        hit(Action::Scroll, index, 0, window, "Notes");
    // End example
    // Example: sidebar, sidebar-icon, sidebar-rows, sidebar-scroll, window
    } else if (id.starts_with("sidebar") || id == "window") {
        const bool collapsed = (state.panel % 2 == 1);
        const bool messages = id == "sidebar-rows", controls = id == "window";
        const float side = collapsed ? (id == "sidebar-icon" ? 48.f : 0.f) : std::min(222.f, stage.w * .42f);
        paint.fill(stage, 0, dark() ? rgb(0x2a2a2a) : rgb(0xffffff));
        const Rect panel{stage.x + 8, stage.y + 8, side - 8, stage.h - 16};
        const std::string_view title = messages ? "Messages" : controls ? "Library" : id == "sidebar" ? "Music" : "Finder";
        const std::vector<std::string_view> items = messages
            ? std::vector<std::string_view>{"Ada Lovelace", "Grace Hopper", "Alan Turing", "Katherine Johnson", "Margaret Hamilton", "Edsger Dijkstra"}
            : controls ? std::vector<std::string_view>{"Controls", "Sheet", "Dialog", "Favourites", "Recents", "Trash"} : folders;
        if (side > 0) {
            paint.glass(panel, 21, p.glass);
            if (!collapsed) input({panel.x + 9, stage.y + 58, panel.w - 18, 32}, "Search", state.fields[0], index, 0, true);
            const auto before = paint.clip(panel);
            const float first = stage.y + (collapsed ? 55 : 111) - (id == "sidebar-scroll" ? previewScroll : 0);
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                const Rect row{panel.x + 7, first + (messages ? 41.f : 32.f) * i, panel.w - 14, messages ? 37.f : 29.f};
                if (state.selection == i) paint.fill(row, 8, p.selected);
                icon(i % 2 ? "library" : "home", {row.x + 6, row.cy() - 8, 16, 16}, p.foreground);
                if (!collapsed) paint.text(items[i], row.x + 31, row.cy() + 4.5f, 13, p.foreground);
                hit(Action::Segment, index, i, row, items[i]);
            }
            paint.restore(before);
        }
        button({stage.x + 15, stage.y + 16, 37, 34}, "☰", Action::Option, index, 10);
        const float left = stage.x + std::max(side + 20, 60.f);
        const float width = stage.right() - left - 16;
        paint.text(title, left, stage.y + 38, 16, p.foreground, Semibold);
        paint.text(items[std::clamp(state.selection, 0, static_cast<int>(items.size() - 1))], left, stage.y + 83, 22, p.foreground, Semibold);
        if (controls) {
            switchControl({left + 75, stage.y + 105, 62.1f, 26}, index, 0, "Switch", state.check[0]);
            paint.text("Switch", left, stage.y + 123, 14, p.foreground);
            check({left, stage.y + 153, width, 24}, index, 1, "Checkbox", state.check[1]);
            button({left, stage.y + 192, 105, 38}, "Show Sheet", Action::Open, index, 1);
            button({left, stage.y + 244, 105, 38}, "Show Alert", Action::Open, index, 2);
        } else if (messages) {
            paint.glass({left, stage.y + 120, width, 68}, 20, p.glass);
            paint.paragraph("Did the cards arrive? All four boxes.", {left + 9, stage.y + 131, width - 18, 44}, 13, 20, p.foreground);
            input({left, stage.bottom() - 52, width, 36}, "Message", state.fields[1], index, 1);
        } else {
            const float tile = std::max(45.f, std::min(98.f, (width - 12) / 3));
            for (int i = 0; i < 6; ++i) {
                const Rect cover{left + (i % 3) * (tile + 6), stage.y + 107 + (tile + 26) * (i / 3), tile, tile};
                paint.wallpaper(i % 4, cover, 5);
                paint.text("Album " + std::to_string(i + 1), cover.x, cover.bottom() + 14, 12, p.muted);
            }
        }
    }
    // End example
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
    if (overlay == Popup::Combo && !demo.fields[0].empty()) {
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
    const float height = 16 + 29 * static_cast<float>(list.size());
    const float left = std::clamp(trigger.x, 6.f, std::max(6.f, bounds.w - w - 6.f));
    const float top = trigger.bottom() + height + 8 <= bounds.h ? trigger.bottom() + 5 :
                      std::max(6.f, trigger.y - height - 5);
    const Rect target{left, top, w, height};
    const auto scale = .63f + .37f * openness;
    const auto card = target.scaled(scale, scale);
    paint.glass(card, 19, p.glass.alpha(.82f * openness), 9, 12, 1.1f, .8f, 1, .38f, 1.3f, openness);
    const auto before = paint.clip(card.inset(3, 5));
    for (int i = 0; i < static_cast<int>(list.size()); ++i) {
        const Rect row{card.x + 7, card.y + 8 + 29 * scale * i, card.w - 14, 28 * scale};
        if (list[i].empty()) {
            paint.fill({row.x + 3, row.cy(), row.w - 6, 1}, 0, p.foreground.alpha(.15f * openness));
            continue;
        }
        const bool enabled = list[i] != "Share…" || std::string_view(demo.spec->id) != "context-menu";
        const bool red = list[i] == "Delete" || list[i] == "Move to Trash";
        const auto ink = red ? rgb(0xff4245) : p.foreground;
        if (isHeld(Action::Choose, overlayDemo, i + 1)) paint.fill(row, 7, p.selected);
        paint.text(list[i], row.x + 10, row.cy() + 4, 13, ink.alpha((enabled ? 1.f : .42f) * openness), Medium);
        if (enabled && list[i] != "No results") hit(Action::Choose, overlayDemo, i + 1, row, list[i]);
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
    paint.fill(bounds, 0, rgb(0, .21f * openness));
    hit(Action::Close, overlayDemo, 0, bounds, "Dismiss");
    const float idealWidth = dialog ? 280 : (sheet ? 540 : (demo.panel > 0 && id == "modal-save" ? 620 : 476));
    const float width = full ? bounds.w : std::min(idealWidth, bounds.w - 20);
    const float desired = dialog ? 192 : sheet ? (snap ? (demo.panel >= 2 ? bounds.h * .95f : demo.panel == 1 ? 355.0f : 148.f) : 240.f)
        : id == "modal-scroll" ? 430.f : id == "modal-network" || id == "modal-print" ? 388.f : 316.f;
    const float height = std::min(desired, bounds.h - 25);
    Rect box{bounds.cx() - width / 2, sheet ? bounds.h - height * openness - (full ? 0 : 8) :
               bounds.cy() - height / 2 + (1 - openness) * 24, width, height};
    if (!sheet) box = box.scaled(.88f + .12f * openness, .88f + .12f * openness);
    paint.glass(box, dialog ? 27 : 28, (inStage ? rgb(0x1c1c1f, .86f) : rgb(0xffffff, .90f)).alpha(.88f * openness),
                17, 14, .85f, .55f, 1, .37f, 1.16f, openness);
    paint.outline(box, 28, 1, p.edge.alpha(p.edge.a * openness));
    if (sheet) {
        paint.fill({box.cx() - 18, box.y + 7, 36, 4}, 2, p.muted.alpha(.56f));
        hit(Action::Option, overlayDemo, 12, {box.x, box.y, box.w, 24}, "Drag sheet");
    }

    const auto guard = paint.clip(box.inset(10, 8));
    const std::string_view title = dialog ? "Delete “Notes”?" :
        sheet ? (snap ? "Places" : "Share album") : id == "modal-assistant" ? "Add Account" :
        id == "combobox-modal" ? "New event" : id == "modal-save" ? "Save" :
        id == "modal-network" ? "Wi-Fi" : id == "modal-compact" || id == "modal-print" ? "Print" :
        id == "modal-scroll" ? "Release notes" : "New project";
    const auto header = Rect{box.x + 20, box.y + (sheet ? 20.f : 15.f), box.w - 40, 37};
    paint.center(title, header, 17, p.foreground, Semibold);
    if (!dialog && (!sheet || id == "sheet-close")) button({box.x + 17, header.cy() - 14, 28, 28}, "×", Action::Close, overlayDemo, 1);
    const auto body = Rect{box.x + 22, header.bottom() + 9, box.w - 44, box.bottom() - header.bottom() - 65};
    const auto bodyClip = paint.clip(body);
    if (dialog) {
        paint.paragraph("This item will be deleted immediately. You can’t undo this action.", body, 13, 19, p.muted);
    } else if (sheet && snap) {
        for (int i = 0; i < static_cast<int>(places.size()); ++i) {
            paint.fill({body.x, body.y + 37 * i, body.w, .7f}, 0, p.line);
            paint.text(places[i], body.x + 4, body.y + 25 + 37 * i, 14, p.foreground);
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
        button({body.right() - 67, y, 31, 31}, "−", Action::Step, overlayDemo, -1);
        button({body.right() - 33, y, 31, 31}, "+", Action::Step, overlayDemo, 1);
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
