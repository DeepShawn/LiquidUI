#pragma once

#include "assets.hpp"
#include "liquidui.h"
#include "paint.hpp"
#include "spring.hpp"

#include <optional>
#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace liquidui {

enum class Action {
    Page, Back, Sidebar, Theme, Package, Project, Credit, Tryouts, Search, Tab, Scene, Copy,
    Press, Toggle, Slider, Segment, Step, Edit, Clear, Choose, Open, Context, Close, Option, Lens, Scroll,
};
enum class Popup { None, Menu, Select, Combo, Dialog, Modal, Sheet };
enum class Variant { Glass, Filled, Destructive };
inline constexpr float sliderThumbWidth = 36;

struct Hit {
    Rect box;
    Action action;
    int demo;
    int item;
    std::string label;
    float lower = 0, upper = 1, step = .01f;
    int segmentCount = 0;
    bool same(const Hit& other) const {
        return action == other.action && demo == other.demo && item == other.item;
    }
};

struct Demo {
    const Example* spec;
    int scene;
    bool code = false;
    bool copied = false;
    int pressedItem = -1;
    Action pressedAction = Action::Press;
    bool pressedByTouch = false;
    bool check[3] = {false, false, false};
    int selection = 0;
    int count = 3;
    int panel = 0;
    float lensX = 0;
    float lensY = 0;
    float values[6] = {40, .55f, 1.7f, 1.4f, 1.29f, 0};
    double loadingUntil = 0;
    std::array<std::string, 8> fields;
    Spring position, lift, pick, previewPick;
    explicit Demo(const Example* example);
};

class Showcase {
public:
    bool go(std::string_view path, bool remember = true);
    const char* currentRoute() const { return pages[page].path; }
    void pointer(LiquidUIPointer event, float x, float y, bool touch);
    void scrollAt(float x, float y, float delta);
    bool key(LiquidUIKey key, unsigned modifiers);
    bool field(LiquidUIField& field) const;
    void text(std::string_view next);
    void setSystemTheme(bool isDark);
    void setReducedMotion(bool reduce);
    void draw(int pixelsWide, int pixelsHigh, float scale, double time);

    Paint paint;
    bool moving = true;
    std::string copy, url;

private:
    void navigate(int destination, bool remember = true);
    void activate(const Hit& hit, float x, float y);
    void adjust(const Hit& hit, float fraction);
    const Hit* segmentItem(const Hit& segment, int item) const;
    void show(Popup kind, int demo, Rect anchor);
    void dismiss();
    bool dark() const { return chosenTheme.value_or(systemDark); }
    bool isHeld(Action action, int demo, int item = 0) const;
    float add(Hit hit);
    void hit(Action action, int demo, int item, Rect box, std::string_view label);
    void button(Rect box, std::string_view label, Action action, int demo,
                int item = 0, Variant variant = Variant::Glass, unsigned tint = 0, bool busy = false);
    void icon(std::string_view name, Rect bounds, Color color, float thickness = 1.5f);
    void input(Rect r, std::string_view label, std::string_view value, int demo, int item = 0, bool search = false);
    void switchControl(Rect r, int demo, int item, std::string_view label, bool checked);
    void slider(Rect r, int demo, int item, std::string_view label, float min, float max, float step);
    void segments(Rect r, int demo, Action action, int selected, const std::vector<std::string_view>& choices, bool icons = false);
    void check(Rect r, int demo, int item, std::string_view label, bool checked, bool radio = false, bool mixed = false);
    void spinner(Rect r);
    void progress(Rect r, float value);
    void fieldChevron(Rect r, int demo, std::string_view label, std::string_view value);

    float pageContent(float x, float y, float width);
    float introControls(int index, float x, float y, float width);
    float preview(int index, float x, float y, float width);
    float codeBlock(std::string_view code, int index, float x, float y, float width);
    void navigation(float progress, bool mobile);
    void toolbar(float column, float width, float scroll);
    void drawDemo(int index, Rect stage);
    void popup();
    void listPopup(Demo& demo, float openness);
    void modal(Demo& demo, float openness);
    float overlayForm(Demo& demo, Rect body, Color label, Color quiet);
    void init();

    int page = 0;
    std::vector<int> history;
    std::vector<Demo> demos;
    std::vector<Hit> hits;
    std::optional<Hit> pressed, focus;
    bool keyboardFocus = false;
    bool scrollGesture = false;
    bool segmentDrag = false;
    bool touching = false;
    float touchX = 0, touchY = 0, previousY = 0;
    double downAt = 0;
    double repeatedAt = 0;
    float scroll = 0, scrollLimit = 0, navScroll = 0, navLimit = 0;
    float previewScroll = 0;
    bool wide = true, sidebarOpen = true, mobileOpen = false;
    bool reduced = false, systemDark = false, inStage = false;
    std::optional<bool> chosenTheme;
    std::optional<Hit> editor;
    std::string search, scratchText;
    Popup overlay = Popup::None;
    int overlayDemo = -1;
    Rect trigger{};
    Rect navPanel{};
    Spring sidebarAmount{1}, opening;
    std::vector<std::string_view> copyBlocks;
    double now = 0;
    double lastTime = -1;
    bool initialized = false;
};

struct Palette {
    Color background, foreground, muted, line, subtle, glass, clear, edge, fill, track, selected;
};

Palette palette(bool dark);

}
