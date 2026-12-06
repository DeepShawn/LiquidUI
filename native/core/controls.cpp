#include "showcase.hpp"

#include <algorithm>
#include <cmath>

namespace liquidui {

Palette palette(bool dark) {
    return dark
        ? Palette{rgb(0x0a0a0a), rgb(0xfafafa), rgb(0xa1a1a6), rgb(0x232326), rgb(0x141416),
                  rgb(0x282828, .62f), rgb(0xffffff, .12f), rgb(0xffffff, .12f),
                  rgb(0x0091ff), rgb(0xebebf5, .3f), rgb(0xffffff, .145f), rgb(0x111113),
                  rgb(0xffffff), rgb(0xebebf5, .6f), rgb(0xffffff, .66f), rgb(0x6e6e6e, .35f), rgb(0, .2f),
                  rgb(0xffffff, .09f), rgb(0xebebf5, .13f), rgb(0xffffff, .145f), rgb(0x2f2e2d, .62f), rgb(0x282828, .62f)}
        : Palette{rgb(0xffffff), rgb(0x0a0a0a), rgb(0x6b6b70), rgb(0xe7e7ea), rgb(0xf6f6f7),
                  rgb(0xffffff, .55f), rgb(0xffffff, .36f), rgb(0x000000, .105f),
                  rgb(0x0088ff), rgb(0x787880, .28f), rgb(0, .08f), rgb(0xf6f6f7),
                  rgb(0, .88f), rgb(0x3c3c43, .6f), rgb(0, .5f), rgb(0xfcfcfc, .5f), rgb(0, .06f),
                  rgb(0, .06f), rgb(0x3c3c43, .09f), rgb(0, .1f), rgb(0xecebea, .6f), rgb(0xefeeed, .6f)};
}

bool Showcase::isHeld(Action action, int demo, int item) const {
    return pressed && !scrollGesture && pressed->action == action && pressed->demo == demo && pressed->item == item;
}

float Showcase::add(Hit next) {
    const auto visible = intersection(next.box, paint.clipping());
    const bool focused = focus && focus->same(next);
    if (editor && editor->same(next)) editor->box = next.box;
    if (visible.w > 0 && visible.h > 0) {
        next.box = visible;
        hits.push_back(std::move(next));
        if (focused && keyboardFocus) paint.outline(visible.inset(-3, -3), 9, 2, palette(inStage).foreground.alpha(.68f));
    }
    return focused ? 1.f : 0.f;
}

void Showcase::hit(Action action, int demo, int item, Rect box, std::string_view label) {
    add({box, action, demo, item, std::string(label)});
}

Color Showcase::fade(long long key, Color target, bool immediately) {
    auto& fill = buttonFills[key];
    const auto same = [](Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    if (!fill.set || immediately) {
        fill = {target, target, target, now, true};
        return target;
    }
    if (!same(fill.to, target)) {
        fill.from = fill.value;
        fill.to = target;
        fill.start = now;
    }
    const double t = std::clamp((now - fill.start) / .2, 0.0, 1.0);
    fill.value = t >= 1 ? fill.to : mix(fill.from, fill.to, float(ease.at(t)));
    moving |= t < 1;
    return fill.value;
}

void Showcase::button(Rect box, std::string_view label, Action action, int demo, int item, Variant variant, unsigned tint, bool busy, float spin, std::string_view leading) {
    const auto p = palette(inStage);
    Rect draw = box;
    if (demo >= 0) {
        const auto& motion = demos[demo];
        if (motion.pressedAction == action && motion.pressedItem == item) {
            const float sx = float(motion.press[0].value), sy = float(motion.press[1].value);
            draw = box.scaled(sx, sy);
            draw.x += float(motion.press[2].value);
            draw.y += float(motion.press[3].value);
        }
    }
    const bool filled = variant != Variant::Glass;
    const auto ink = tint != 0 ? rgb(tint) : (variant == Variant::Destructive ? rgb(inStage ? 0xff4245 : 0xff383c) : p.fill);
    // Lit at once when pressed, as on iOS, and faded on release; under a mouse, lit too.
    const bool held = demo >= 0 ? demos[demo].pressedAction == action && demos[demo].pressedItem == item &&
                                      demos[demo].lift.target > 0
                                : isHeld(action, demo, item);
    const bool over = !held && !touching && box.contains(hoverX, hoverY) && !busy;
    const long long key = (static_cast<long long>(demo + 1) << 40) ^ (static_cast<long long>(action) << 32) ^ unsigned(item);
    if (filled) {
        const auto target = held ? mix(ink, rgb(0), .15f) : over ? mix(ink, rgb(0xffffff), .12f) : ink;
        const auto color = fade(key, target, held);
        paint.fill(draw, draw.h / 2, color);
        paint.outline(draw, draw.h / 2, 1.2f, rgb(0xffffff, .2f));
    } else {
        // Of the field's glass, as an input is: --lg-field-glass, and -active pressed or under a mouse.
        const auto active = inStage ? rgb(0x969696, .4f) : rgb(0xececf0, .8f);
        const auto color = fade(key, held || over ? active : p.field, held);
        paint.glass(draw, draw.h / 2, color, 3, 6, 1, .5f, 1, inStage ? .27f : .5f, 1.95f, 1, 0, 2, 1, RimLight::Along);
        paint.outline(draw.inset(-.5f, -.5f), draw.h / 2 + .5f, .5f, p.fieldEdge);
    }

    const auto foreground = filled ? rgb(0xffffff) : (tint ? ink : p.text);
    // As .lg-button: 14px at 40 tall, 13px smaller; the body's weight.
    const float size = box.h >= 40 ? 14.f : 13.f;
    if (spin >= 0) {
        // Its spinner (16px) comes in as spin goes 0 to 1, grown from half its size, and takes up
        // its room as it comes (margin-inline-end (spin - 1) * 20px) so the label slides over;
        // the label is laid out from its start, and clipped, while the width is on its way.
        const float amount = std::clamp(spin, 0.f, 1.f);
        const float grown = 16 * (.5f + .5f * amount);
        spinner({draw.x + 20 - grown / 2, draw.cy() - grown / 2, grown, grown}, foreground, amount);
        const auto guard = paint.clip(draw);
        paint.text(label, draw.x + 16 + 20 * spin, draw.cy() + size * .34f, size, foreground);
        paint.restore(guard);
    } else if (label == "+" || leading == "+") {
        // The example's plus: a 16-unit glyph drawn at 20px, strokes 1.8 units, round ends;
        // alone in the middle, or 12px in ahead of the label with an 8px gap.
        const float x = label == "+" ? draw.cx() - 10 : draw.x + 12, cy = draw.cy();
        paint.line(x + 3.75f, cy, x + 16.25f, cy, 2.25f, foreground);
        paint.line(x + 10, cy - 6.25f, x + 10, cy + 6.25f, 2.25f, foreground);
        if (label != "+") paint.text(label, x + 28, cy + size * .34f, size, foreground);
    } else if (label == "⋯" || label == "×" || label == "☰" || label == "◐") {
        icon(label, {draw.cx() - 9, draw.cy() - 9, 18, 18}, foreground);
    } else {
        paint.center(label, draw, size, foreground);
    }
    if (!busy) hit(action, demo, item, box, label);
}

void Showcase::icon(std::string_view kind, Rect box, Color color, float thickness) {
    const auto name = kind == "◐" ? std::string_view("halves") : kind == "☰" ? std::string_view("sidebar-trigger") : kind;
    if (paint.symbol(name, box, color)) return;
    const auto stroke = [&](float x1, float y1, float x2, float y2) {
        paint.line(box.x + x1 * box.w, box.y + y1 * box.h, box.x + x2 * box.w, box.y + y2 * box.h, thickness, color);
    };
    const auto dot = [&](float x, float y, float size) {
        paint.fill({box.x + x * box.w - size, box.y + y * box.h - size, size * 2, size * 2}, size, color);
    };
    if (kind == "+" || kind == "−") {
        stroke(.21f, .5f, .79f, .5f);
        if (kind == "+") stroke(.5f, .21f, .5f, .79f);
    } else if (kind == "×") {
        stroke(.29f, .29f, .71f, .71f);
        stroke(.71f, .29f, .29f, .71f);
    } else if (kind == "⋯") {
        for (float at : {.24f, .5f, .76f}) dot(at, .5f, 1.25f);
    } else if (kind == "↓" || kind == "›") {
        if (kind == "↓") {
            stroke(.28f, .37f, .5f, .61f);
            stroke(.5f, .61f, .72f, .37f);
        } else {
            stroke(.4f, .26f, .65f, .5f);
            stroke(.65f, .5f, .4f, .74f);
        }
    } else if (kind == "search") {
        paint.outline({box.x + .17f * box.w, box.y + .15f * box.h, .55f * box.w, .55f * box.h}, box.w, thickness, color);
        stroke(.62f, .64f, .84f, .86f);
    } else if (kind == "home") {
        stroke(.17f, .45f, .5f, .17f); stroke(.5f, .17f, .83f, .45f);
        stroke(.21f, .45f, .21f, .8f); stroke(.79f, .45f, .79f, .8f);
        stroke(.21f, .8f, .42f, .8f); stroke(.58f, .8f, .79f, .8f);
        stroke(.42f, .8f, .42f, .57f); stroke(.58f, .8f, .58f, .57f); stroke(.42f, .57f, .58f, .57f);
    } else if (kind == "library") {
        stroke(.13f, .38f, .5f, .21f); stroke(.5f, .21f, .87f, .38f);
        stroke(.87f, .38f, .5f, .55f); stroke(.5f, .55f, .13f, .38f);
        for (float at : {.17f, .34f}) {
            stroke(.13f, .38f + at, .5f, .55f + at);
            stroke(.5f, .55f + at, .87f, .38f + at);
        }
    } else if (kind == "◐") {
        paint.outline(box.inset(2, 2), box.w / 2, thickness, color);
        const auto held = paint.clip({box.x, box.y, box.w / 2, box.h});
        paint.fill(box.inset(3, 3), box.w / 2, color);
        paint.restore(held);
    } else {
        paint.outline(box.inset(2, 4), 3, thickness, color);
        stroke(.4f, .23f, .4f, .77f);
        stroke(.24f, .43f, .31f, .43f); stroke(.24f, .56f, .31f, .56f);
    }
}

void Showcase::input(Rect box, std::string_view label, std::string_view value, int demo, int item, bool magnifier,
                     std::optional<Color> tint, float shine, std::optional<Color> edge) {
    // .lg-input: a field of glass, 14px in from its ends, a 16px icon 10px before its 14px text.
    const auto p = palette(inStage);
    const Action action = demo < 0 ? Action::Search : Action::Edit;
    const bool writing = editor && editor->action == action && editor->demo == demo && editor->item == item;
    paint.glass(box, box.h / 2, tint.value_or(p.field), 3, 6, 1, .5f, 1, shine >= 0 ? shine : inStage ? .27f : .5f, 1.95f, 1, 0, 2, 1,
                RimLight::Along);
    paint.outline(box.inset(-.5f, -.5f), box.h / 2 + .5f, writing ? 1.3f : .5f, writing ? p.fill : edge.value_or(p.fieldEdge));
    if (magnifier) icon("search", {box.x + 14, box.cy() - 8, 16, 16}, p.placeholder.alpha(p.placeholder.a * (inStage ? .65f : .75f)));
    const float x = box.x + 14 + (magnifier ? 26 : 0);
    if (demo < 0) {
        searchKey.to(writing ? 0 : 1, now, .15, ease);
        moving |= searchKey.step(now);
    }
    const bool key = demo < 0 && value.empty() && searchKey.value > 0;
    const auto clipped = paint.clip({x, box.y, box.right() - x - (key ? 34 : 14), box.h});
    const float baseline = cssBaseline(box.y + (box.h - 17.5f) / 2, 14, 17.5f);
    paint.text(value.empty() ? label : value, x, baseline, 14, value.empty() ? p.placeholder : p.text);
    if (writing && (reduced || int(now * 2) % 2 == 0)) {
        const float caret = x + (value.empty() ? 0 : width(value, 14));
        paint.line(caret, box.cy() - 8, caret, box.cy() + 8, 1, p.fill);
    }
    paint.restore(clipped);
    hit(action, demo, item, box, label);
    if (!value.empty() && magnifier) {
        Rect clear{box.right() - 28, box.y + 3, 25, box.h - 6};
        icon("×", clear.inset(5, 4), p.placeholder);
        hit(Action::Clear, demo, item, clear, "Clear search");
    } else if (key) {
        // .lg-input-trailing kbd: a 20px key, 10px in from the field's end.
        const Rect cap{box.right() - 30, box.cy() - 10, 20, 20};
        const float shown = float(searchKey.value);
        paint.fill(cap, 6, p.within.alpha(p.within.a * shown));
        paint.outline(cap, 6, .5f, p.quiet.alpha(p.quiet.a * .3f * shown));
        paint.center("/", cap, 12, p.quiet.alpha(p.quiet.a * shown), Monospace);
    }
}

void Showcase::switchControl(Rect box, int demo, int item, std::string_view label, bool checked) {
    auto& state = demos[demo];
    const auto p = palette(inStage);
    const float position = item == 0 ? std::clamp(float(state.position.value), 0.f, 1.f) : float(checked);
    const float lift = state.pressedAction == Action::Toggle && state.pressedItem == item ?
                       std::clamp(float(state.lift.value), 0.f, 1.f) : 0;
    paint.fill(box, 13, p.track);
    paint.fill(box, 13, rgb(inStage ? 0x30d158 : 0x34c759, position));
    const float travel = 57.9f * (26.f / 67.f);
    const float w = 146.f * (26.f / 67.f) * (.65f + .35f * lift);
    const float h = 92.f * (26.f / 67.f) * (.65f + .35f * lift);
    Rect thumb{box.x + 19.8f + travel * position - w / 2, box.cy() - h / 2, w, h};
    paint.shadow({thumb.x, thumb.y + 4, thumb.w, thumb.h}, thumb.h / 2, 6, rgb(0, .14f));
    paint.glass(thumb, thumb.h / 2, rgb(0xffffff, 1 - .92f * lift), 2 - 1.5f * lift, 8, 1.6f, 1, 1, .52f);
    hit(Action::Toggle, demo, item, box.inset(-8, -9), label);
}

void Showcase::slider(Rect box, int demo, int item, std::string_view label, float min, float max, float step) {
    auto& state = demos[demo];
    const auto p = palette(inStage);
    const float fraction = std::clamp((state.values[item] - min) / (max - min), 0.f, 1.f);
    const float lift = state.pressedAction == Action::Slider && state.pressedItem == item ?
                       std::clamp(float(state.lift.value), 0.f, 1.f) : 0;
    const Rect track{box.x, box.y + 17, box.w, 6};
    const float halfThumb = sliderThumbWidth / 2;
    const float progress = halfThumb + std::max(0.f, track.w - sliderThumbWidth) * fraction;
    paint.fill(track, 3, rgb(inStage ? 0xffffff : 0, .1f));
    paint.fill({track.x, track.y, progress, track.h}, 3, p.fill);
    Rect thumb{track.x + progress - halfThumb, track.cy() - 12, sliderThumbWidth, 24};
    const float growth = 1 + (2.f / 3) * lift;
    thumb = thumb.scaled(growth, growth);
    paint.shadow({thumb.x, thumb.y + 3.6f * growth, thumb.w, thumb.h}, thumb.h / 2, 8.5f * growth, rgb(0, .10f));
    paint.glass(thumb, thumb.h / 2, rgb(0xffffff, 1 - .95f * lift), std::lerp(2.f, .3f, lift),
                thumb.h * .15f, 2.6f, -.4f, 1 + .08f * lift, .9f * lift);
    add({box, Action::Slider, demo, item, std::string(label), min, max, step});
}

void Showcase::segments(Rect box, int demo, Action action, int selected, const std::vector<std::string_view>& choices, bool icons) {
    if (choices.empty()) return;
    const auto p = palette(inStage);
    const float inset = icons ? 4.f : 0.f;
    const float slotWidth = (box.w - 2 * inset) / choices.size();
    const bool animated = demo >= 0;
    const float offset = animated ? float((action == Action::Tab ? demos[demo].previewPick : demos[demo].pick).value) : float(selected);
    const float lift = animated && demos[demo].pressedAction == action ?
                       std::clamp(float(demos[demo].lift.value), 0.f, 1.f) : 0;
    const float lensOpacity = std::clamp(lift / .6f, 0.f, 1.f);
    if (!icons && !inStage) {
        paint.fill(box, box.h / 2, rgb(0x767680, .13f));
    } else {
        const auto tint = inStage ? rgb(0x6e6e6e, .35f) : rgb(0xfcfcfc, .5f);
        paint.glass(box, box.h / 2, tint, 3, std::min(.3f * box.h, 36.f), 1, .6f, 1,
                    inStage ? .27f : .5f, inStage ? 1.7f : 1.95f, 1, 0, 2, inStage ? 1.1f : 1.f, RimLight::Along);
        paint.outline(box, box.h / 2, .5f, rgb(0, inStage ? .2f : .06f));
        if (lensOpacity > 0) paint.fill(box, box.h / 2, rgb(0xffffff, .07f * lensOpacity));
    }
    Rect thumb{box.x + inset + slotWidth * offset, box.y + inset, slotWidth, box.h - 2 * inset};
    if (!icons) thumb = thumb.inset(2, 2);
    const auto lens = thumb.inset(-12 * lift, -8 * lift);
    const auto rest = icons ? rgb(0, inStage ? .25f : .1f) : inStage ? rgb(0xebebf5, .3f) : rgb(0xffffff);
    paint.fill(thumb, thumb.h / 2, rest.alpha(rest.a * (1 - lensOpacity)));
    if (lensOpacity > 0) {
        if (inStage) {
            paint.fill(lens, lens.h / 2, rgb(0xffffff, .055f * lensOpacity));
            paint.outline(lens, lens.h / 2, 1, rgb(0xffffff, .25f * lensOpacity));
        } else {
            paint.glass(lens, lens.h / 2, p.clear.alpha(p.clear.a * lift), 1, 9, 1.3f * lift, 1.2f, 1, .58f * lift);
        }
    }
    for (int i = 0; i < static_cast<int>(choices.size()); ++i) {
        const Rect item{box.x + inset + slotWidth * i, box.y + inset, slotWidth, box.h - 2 * inset};
        if (icons) {
            constexpr std::string_view names[]{"tab-home", "tab-search", "tab-library"};
            const auto vivid = inStage ? mix(p.fill, rgb(0xffffff), .18f) : mix(p.fill, rgb(0), .08f);
            const float underLens = std::clamp((lens.w / 2 - std::abs(lens.cx() - item.cx())) / 16.f, 0.f, 1.f);
            const auto ink = mix(p.foreground, vivid, std::lerp(float(i == selected), underLens, lensOpacity));
            icon(names[i % 3], {item.cx() - 13, item.y + 4.25f, 26, 26}, ink);
            paint.text(choices[i], item.cx() - paint.measure(choices[i], 10, Medium) / 2, item.y + 40.75f, 10, ink, Medium);
        } else {
            paint.center(choices[i], item, 13, p.foreground, i == selected ? Medium : Regular);
        }
        add({item, action, demo, i, std::string(choices[i]), 0, 1, .01f, static_cast<int>(choices.size())});
    }
}

// .lg-checkbox and .lg-radio input: 20px, corners 6 (a circle for a radio), of the rail with a
// hairline in and out, or the fill once on, with a white tick (m5.5 10.5 3 3 6-7, 2.2 wide), dash
// or 3.5px dot; pressed, 92% of its size (scale 120 ms ease). The label 8px after it.
void Showcase::check(Rect row, int demo, int item, std::string_view label, bool checked, bool radio, bool mixed, float size) {
    const auto p = palette(inStage);
    const long long key = (static_cast<long long>(demo + 7) << 36) ^ (static_cast<long long>(radio) << 34) ^ unsigned(item);
    auto& pressing = transitions[key];
    pressing.to(isHeld(radio ? Action::Segment : Action::Toggle, demo, item) ? 1 : 0, now, .12, ease);
    moving |= pressing.step(now);
    const float scale = 1 - .08f * float(pressing.value);
    const Rect mark = Rect{row.x, row.cy() - 10, 20, 20}.scaled(scale, scale);
    const float radius = radio ? 10 * scale : 6 * scale;
    if (checked || mixed) paint.fill(mark, radius, p.fill);
    else {
        paint.fill(mark, radius, inStage ? rgb(0xffffff, .1f) : rgb(0, .1f));
        paint.outline(mark.inset(.25f, .25f), radius, .5f, p.edge);
        paint.outline(mark.inset(-.25f, -.25f), radius, .5f, p.fieldEdge);
    }
    const auto white = rgb(0xffffff);
    if (radio && checked) paint.fill({mark.cx() - 3.75f * scale, mark.cy() - 3.75f * scale, 7.5f * scale, 7.5f * scale}, 3.75f * scale, white);
    else if (mixed) paint.path("M5.5 10h9", mark, 20, 2.2f, white);
    else if (checked) paint.path("m5.5 10.5 3 3 6-7", mark, 20, 2.2f, white);
    const float lineHeight = size * 1.65f;
    paint.text(label, row.x + 28, cssBaseline(row.cy() - lineHeight / 2, size, lineHeight), size, p.text);
    hit(radio ? Action::Segment : Action::Toggle, demo, item, {row.x, row.y, 28 + paint.measure(label, size), row.h}, label);
}

Rect Showcase::pressedBox(Rect box, int demo, Action action, int first, int last) const {
    if (demo < 0) return box;
    const auto& motion = demos[demo];
    if (motion.pressedAction != action || motion.pressedItem < first || motion.pressedItem > last) return box;
    Rect draw = box.scaled(float(motion.press[0].value), float(motion.press[1].value));
    draw.x += float(motion.press[2].value);
    draw.y += float(motion.press[3].value);
    return draw;
}

// .lg-toolbar-group: a capsule of the field's glass, 4px round 36x28 buttons 4px apart, each an
// 18-unit icon stroked 1.6 (round); one that's on (aria-pressed) or pressed takes --lg-selection,
// one under a mouse --lg-hover over it, one disabled 35% opacity. The group takes the press whole.
void Showcase::toolbarGroup(Rect group, int demo, int first, const std::vector<std::string_view>& icons,
                            int onItem, int disabledItem, std::optional<Color> tint, std::optional<Color> color, float stroke) {
    const auto p = palette(inStage);
    const int last = first + static_cast<int>(icons.size()) - 1;
    const Rect draw = pressedBox(group, demo, Action::Press, first, last);
    paint.glass(draw, draw.h / 2, tint.value_or(p.field), 3, 6, 1, .5f, 1, inStage ? .27f : .5f, 1.95f, 1, 0, 2, 1, RimLight::Along);
    paint.outline(draw.inset(-.5f, -.5f), draw.h / 2 + .5f, .5f, p.fieldEdge);
    const float k = draw.w / group.w;
    const auto text = color.value_or(p.text);
    for (int i = 0; i < static_cast<int>(icons.size()); ++i) {
        const int item = first + i;
        // A button alone on its glass is the glass, edge to edge.
        const bool alone = icons.size() == 1;
        const Rect at = alone ? group : Rect{group.x + 4 + 40 * i, group.y + 4, 36, 28};
        const Rect shown{draw.x + (at.x - group.x) * k, draw.y + (at.y - group.y) * draw.h / group.h, at.w * k, at.h * draw.h / group.h};
        const bool disabled = item == disabledItem;
        const bool held = !disabled && isHeld(Action::Press, demo, item);
        const float round = shown.h / 2;
        if (item == onItem || held) paint.fill(shown, round, p.selection);
        if (!disabled && !touching && at.contains(hoverX, hoverY)) paint.fill(shown, round, inStage ? rgb(0xffffff, .1f) : rgb(0, .05f));
        const auto ink = text.alpha(text.a * (disabled ? .35f : 1));
        // An icon written "*..." is filled, as the Menu's ellipsis is.
        const bool filled = !icons[i].empty() && icons[i][0] == '*';
        paint.path(filled ? icons[i].substr(1) : icons[i], {shown.cx() - 9 * k, shown.cy() - 9 * k, 18 * k, 18 * k}, 18, stroke, ink, filled);
        if (!disabled) {
            Hit button{at, Action::Press, demo, item, std::string(icons[i])};
            button.pressArea = group;
            add(std::move(button));
        }
    }
}

// .lg-stepper: one capsule of glass, two halves (the control's height + 12 wide) with a 1x16
// hairline between them, a 16-unit minus and plus (strokes 1.8, round); a half that can go no
// further only marked off. The whole capsule takes the press (usePress on the group).
void Showcase::stepper(Rect r, int demo, int value, int least, int most) {
    const auto p = palette(inStage);
    const Rect draw = pressedBox(r, demo, Action::Step, -1, 1);
    paint.glass(draw, draw.h / 2, p.glass, 3, 6, 1.15f, .6f, 1, inStage ? .24f : .44f);
    paint.outline(draw, draw.h / 2, .6f, p.edge);
    const float half = draw.w / 2;
    const auto separator = inStage ? rgb(0xebebf5, .16f) : rgb(0x3c3c43, .15f);
    paint.fill({draw.x + half, draw.cy() - 8, 1, 16}, 0, separator);
    for (int side = 0; side < 2; ++side) {
        const int direction = side ? 1 : -1;
        const Rect part{draw.x + half * side, draw.y, half, draw.h};
        const bool spent = direction < 0 ? value <= least : value >= most;
        if (!spent && isHeld(Action::Step, demo, direction)) {
            const auto guard = paint.clip(part);
            paint.fill(draw, draw.h / 2, p.highlight);
            paint.restore(guard);
        }
        const auto ink = spent ? p.quiet : p.text;
        const float x = part.cx() - 8, cy = part.cy();
        // 16px glyph: x 3.5 to 12.5 at 8, and for plus y 3.5 to 12.5 at 8.
        paint.line(x + 3.5f, cy, x + 12.5f, cy, 1.8f, ink);
        if (side) paint.line(x + 8, cy - 4.5f, x + 8, cy + 4.5f, 1.8f, ink);
        Hit half{{r.x + r.w / 2 * side, r.y, r.w / 2, r.h}, Action::Step, demo, direction, side ? "Increase" : "Decrease"};
        half.pressArea = r;
        add(std::move(half));
    }
}

// A Mac's spinner, as .lg-spinner: eight spokes (12.5% wide, 30% long, from the rim in),
// each lit in turn and fading until its turn comes round again, a turn every 0.8 s.
void Showcase::spinner(Rect r, std::optional<Color> color, float opacity) {
    const auto ink = color.value_or(palette(inStage).foreground);
    const float size = r.w, thick = .125f * size;
    for (int i = 0; i < 8; ++i) {
        const float angle = i * .7853981634f;
        const float sx = std::sin(angle), sy = -std::cos(angle);
        // Keyframes 0% .05, 12.5% .6, 100% .05, each eased; spoke i runs 0.1 s behind the one before.
        const double phase = std::fmod(now + .8 - .1 * i + 8, .8) / .8;
        const float lit = phase < .125 ? .05f + .55f * float(ease.at(phase / .125))
                                       : .6f - .55f * float(ease.at((phase - .125) / .875));
        const float inner = .2f * size + thick / 2, outer = .5f * size - thick / 2;
        paint.line(r.cx() + inner * sx, r.cy() + inner * sy, r.cx() + outer * sx, r.cy() + outer * sy,
                   thick, ink.alpha(ink.a * lit * opacity));
    }
    moving = true;
}

void Showcase::progress(Rect r, float value) {
    const auto p = palette(inStage);
    paint.fill(r, r.h / 2, p.track);
    if (value >= 0) {
        paint.fill({r.x, r.y, r.w * std::clamp(value, 0.f, 1.f), r.h}, r.h / 2, p.fill);
    } else if (reduced) {
        // Reduced motion: the whole rail, its opacity pulsing .35 to 1 and back over 2 s each way.
        constexpr Easing inOut = Easing::bezier(.42, 0, .58, 1);
        const double cycle = std::fmod(now, 4.0) / 2;
        const float pulse = float(inOut.at(cycle <= 1 ? cycle : 2 - cycle));
        paint.fill(r, r.h / 2, p.fill.alpha(p.fill.a * (.35f + .65f * pulse)));
        moving = true;
    } else {
        // A fill 40% of the rail crossing it from -100% to 250% of its own width every 1.4 s, ease-in-out.
        constexpr Easing inOut = Easing::bezier(.42, 0, .58, 1);
        const float phase = float(inOut.at(std::fmod(now, 1.4) / 1.4));
        const auto previous = paint.clip(r);
        paint.fill({r.x + r.w * .4f * (phase * 3.5f - 1), r.y, r.w * .4f, r.h}, r.h / 2, p.fill);
        paint.restore(previous);
        moving = true;
    }
}

// .lg-select: a pop-up button of the field's glass, its value 16px in (14px), and up and down
// chevrons (m5 6.5 3-3 3 3M5 9.5l3 3 3-3, 1.8 wide) 12px from its end in --lg-muted.
void Showcase::fieldChevron(Rect r, int demo, std::string_view label, std::string_view value) {
    const auto p = palette(inStage);
    const bool over = !touching && r.contains(hoverX, hoverY);
    const auto active = inStage ? rgb(0x969696, .4f) : rgb(0xececf0, .8f);
    const auto color = fade((static_cast<long long>(demo + 3) << 44) ^ 0x5e1ec7, over ? active : p.field, false);
    paint.glass(r, r.h / 2, color, 3, 6, 1, .5f, 1, inStage ? .27f : .5f, 1.95f, 1, 0, 2, 1, RimLight::Along);
    paint.outline(r.inset(-.5f, -.5f), r.h / 2 + .5f, .5f, p.fieldEdge);
    paint.text(value, r.x + 16, r.cy() + 14 * .34f, 14, p.text);
    paint.path("m5 6.5 3-3 3 3M5 9.5l3 3 3-3", {r.right() - 28, r.cy() - 8, 16, 16}, 16, 1.8f, p.quiet);
    hit(Action::Choose, demo, 0, r, label);
}

}
