#pragma once

#include "assets.hpp"
#include "liquidui.h"
#include "paint.hpp"
#include "spring.hpp"

#include <optional>
#include <array>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace liquidui {

enum class Action {
    Page, Back, Sidebar, Theme, Package, Project, Credit, Tryouts, Search, Tab, Scene, Copy,
    Press, Toggle, Slider, Segment, Step, Edit, Clear, Choose, Open, Context, Close, Option, Lens, Scroll, Link,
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
    // What a press grows and pulls, where that's more than the hit: a toolbar's group, a stepper.
    Rect pressArea{};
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
    // A pop-up button's choice, and the window example's radio and sidebar page.
    int choice = 0, radio = 1, page = 0;
    // A sidebar example's sidebar, open (1) or away, on the sidebar's own timing; and what its
    // scroll areas have scrolled (sidebar, main), and how far they can.
    Tween open{1};
    // Below its breakpoint it lies over the content instead, closed until asked for (its own
    // state, as SidebarProvider keeps openMobile), with a scrim behind it.
    Tween openOver{0}, scrim{0};
    bool over = false;
    float scrolls[2]{}, scrollLimits[2]{};
    int count = 3;
    int panel = 0;
    float lensX = 0;
    float lensY = 0;
    float values[6] = {40, .55f, 1.7f, 1.4f, 1.29f, 0};
    double loadingUntil = 0;
    std::array<std::string, 8> fields;
    Spring position, lift, pick, previewPick;
    // A loading button's spinner coming in or going (button.tsx), and its width on the way.
    Spring spin, morphWidth;
    bool loading = false;
    // A pressed glass button's scale across and down and its pull, as press.ts springs them.
    Spring press[4]{Spring(1), Spring(1), Spring(0), Spring(0)};
    float pressX = 0, pressY = 0;
    double keyHeldUntil = 0;
    Rect pressBox{};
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
    void track(Demo& demo, float x, float y);
    // A sidebar example's sidebar opened or closed: beside the content, or over it.
    void sidebarTo(Demo& demo, bool open);
    bool dark() const { return chosenTheme.value_or(systemDark); }
    bool isHeld(Action action, int demo, int item = 0) const;
    float add(Hit hit);
    void hit(Action action, int demo, int item, Rect box, std::string_view label);
    void button(Rect box, std::string_view label, Action action, int demo,
                int item = 0, Variant variant = Variant::Glass, unsigned tint = 0, bool busy = false, float spin = -1,
                std::string_view leading = {});
    void icon(std::string_view name, Rect bounds, Color color, float thickness = 1.5f);
    void input(Rect r, std::string_view label, std::string_view value, int demo, int item = 0, bool search = false,
               std::optional<Color> tint = std::nullopt, float shine = -1, std::optional<Color> edge = std::nullopt);
    void switchControl(Rect r, int demo, int item, std::string_view label, bool checked);
    void slider(Rect r, int demo, int item, std::string_view label, float min, float max, float step);
    void segments(Rect r, int demo, Action action, int selected, const std::vector<std::string_view>& choices, bool icons = false);
    void check(Rect r, int demo, int item, std::string_view label, bool checked, bool radio = false, bool mixed = false,
               float size = 14);
    void stepper(Rect r, int demo, int value, int least, int most);
    // `box` as a press on one of items [first, last] of `action` has grown and pulled it.
    Rect pressedBox(Rect box, int demo, Action action, int first, int last) const;
    void toolbarGroup(Rect group, int demo, int first, const std::vector<std::string_view>& icons,
                      int pressedItem = -1, int disabledItem = -1, std::optional<Color> tint = std::nullopt,
                      std::optional<Color> ink = std::nullopt, float stroke = 1.6f);
    void spinner(Rect r, std::optional<Color> color = std::nullopt, float opacity = 1);
    void progress(Rect r, float value);
    void fieldChevron(Rect r, int demo, std::string_view label, std::string_view value);

    struct Word {
        std::string_view text;
        int span, style;
        const char* link;
        float width;
        bool space, start, end;
    };
    float width(std::string_view value, float size, Face face = Regular, float tracking = 0);
    std::vector<Word> words(const Span* spans, int count, float size, Face face);
    float richText(const Span* spans, int count, Rect box, float size, float lineHeight, Color color,
                   Face face, bool draw, float* widest = nullptr, bool pretty = true);
    void contentWidths(const Span* spans, int count, float size, Face face, float& least, float& most);
    float code(const Line* lines, int count, std::string_view source, int demo, int item, Rect box, bool framed);
    float settings(int index, float x, float y, float width);
    float table(const Section& block, float x, float y, float width);
    float pageContent(float x, float y, float width);
    float preview(int index, float x, float y, float width);
    void navigation(float progress, bool mobile);
    void toolbar(float column, float width, float scroll);
    void drawDemo(int index, Rect stage);
    struct SideRow { std::string_view label, icon; };
    struct SideGroup { std::string_view title; std::vector<SideRow> rows; };
    float sidebarRows(Rect column, float y, int demo, int first, int chosen, const std::vector<SideGroup>& groups, bool labels);
    void windowDemo(Demo& state, int index, Rect stage);
    void appDemo(Demo& state, int index, Rect stage);
    std::string fitted(std::string_view text, float width, float size, Face face = Regular);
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
    Tween sidebarAmount{1}, titleShown;
    Spring opening;
    // A sheet, as sheet.tsx moves it: how far down it is from its tallest
    // (px), the heights it rests at, where it's gone once closed, and a drag.
    Spring sheetY;
    float sheetRests[3]{};
    int sheetRestCount = 1, sheetAt = 0;
    float sheetClosed = 0, sheetRoom = 1;
    bool sheetMeasured = false, sheetLeaving = false, sheetThrown = false;
    Rect sheetBody{};
    struct SheetDrag { float from, start; bool held, scrolls; std::vector<std::pair<double, float>> trail; };
    std::optional<SheetDrag> sheetDrag;
    void sheetRest(std::optional<double> velocity = std::nullopt);
    std::vector<std::string_view> copyBlocks;
    // Each code block's Copy button fading in and out (opacity .15s, ease), by demo and item.
    std::unordered_map<long long, Tween> copyShown;
    // The search field's "/" key, gone (opacity .15s) while the field has the caret.
    Tween searchKey{1};
    // CSS transitions of single numbers, by whatever key their control gives them.
    std::unordered_map<long long, Tween> transitions;
    // A button's background on its way to what the pointer makes it (background-color 200ms
    // ease; at once when pressed), by demo, action and item.
    struct Fade {
        Color from{}, to{}, value{};
        double start = 0;
        bool set = false;
    };
    std::unordered_map<long long, Fade> buttonFills;
    Color fade(long long key, Color target, bool immediately);
    int copiedBlock = -1;
    double copiedUntil = 0;
    float hoverX = -1, hoverY = -1;
    std::unordered_map<std::string, float> widths;
    double now = 0;
    double lastTime = -1;
    bool initialized = false;
};

struct Palette {
    Color background, foreground, muted, line, subtle, glass, clear, edge, fill, track, selected, code;
    // Glisse's own --lg-* colours, which its controls take, as against the site's.
    Color text, quiet, placeholder, field, fieldEdge, within, highlight, selection, sidebar, sidebarField;
};

Palette palette(bool dark);

}
