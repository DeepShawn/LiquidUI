// The Sidebar page's four examples, as sidebar.tsx, sidebar-icon.tsx, sidebar-rows.tsx and
// sidebar-scroll.tsx draw them: a window of an app on the site's own window colours, its
// sidebar of glass to the side with its trigger, a toolbar floating over what scrolls, and the
// app's own content. Measures are the browser's own, read from the built site.
#include "showcase.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace liquidui {

namespace {

constexpr std::string_view backIcon = "M11 4 6 9l5 5";
constexpr std::string_view forwardIcon = "m7 4 5 5-5 5";
constexpr std::string_view gridIcon = "M3.5 3.5h4v4h-4zM10.5 3.5h4v4h-4zM3.5 10.5h4v4h-4zM10.5 10.5h4v4h-4z";
constexpr std::string_view listIcon = "M6.5 5h8M6.5 9h8M6.5 13h8M3.5 5h.01M3.5 9h.01M3.5 13h.01";
constexpr std::string_view folderIcon = "M2.5 5.5a1 1 0 0 1 1-1h3.5l1.5 1.5h6a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1h-11a1 1 0 0 1-1-1z";
constexpr std::string_view sheetIcon = "M5 2.5h5.5L14 6v9.5H5zM10.5 2.5V6H14";
// The Menu's ellipsis, in a 16 box drawn at 18: filled.
constexpr std::string_view ellipsisIcon = "*M1.8 9a1.575 1.575 0 1 0 3.15 0a1.575 1.575 0 1 0-3.15 0zM7.425 9a1.575 1.575 0 1 0 3.15 0a1.575 1.575 0 1 0-3.15 0zM13.05 9a1.575 1.575 0 1 0 3.15 0a1.575 1.575 0 1 0-3.15 0z";

struct Row {
    std::string_view label, icon;
    int badge = 0;
};

struct Group {
    std::string_view title;
    std::vector<Row> rows;
};

struct Album {
    std::string_view title, artist;
    unsigned from, to;
};

constexpr std::array<Album, 8> albums{{
    {"Blue Hour", "Nils Aster", 0x0a84ff, 0x5ac8fa},       {"Paper Suns", "Mira Vale", 0xff9f0a, 0xffd60a},
    {"Low Tide", "The Quiet Hours", 0x30b0c7, 0x34c759},   {"Night Bus", "Okonkwo", 0x1c1c1e, 0x5e5ce6},
    {"Field Notes", "Ansel Reed", 0x34c759, 0xa2845e},     {"Ember", "Saoirse Lund", 0xff453a, 0xff9f0a},
    {"Glasshouse", "Io Park", 0x64d2ff, 0xbf5af2},         {"Slow Motion", "Calder", 0xff375f, 0xffd60a},
}};

struct File {
    std::string_view name, at, size, kind;
    bool folder;
};

constexpr std::array<File, 16> files{{
    {"Projects", "Today, 9:41", "--", "Folder", true},
    {"Screenshots", "Yesterday, 18:02", "--", "Folder", true},
    {"Invoice 2041.pdf", "Yesterday, 11:15", "184 KB", "PDF Document", false},
    {"Keynote Draft.key", "21 Nov 2026", "12.4 MB", "Keynote", false},
    {"Budget.numbers", "19 Nov 2026", "412 KB", "Numbers", false},
    {"Trip Notes.txt", "14 Nov 2026", "3 KB", "Plain Text", false},
    {"Floor Plan.png", "9 Nov 2026", "2.1 MB", "PNG Image", false},
    {"Recipe Book.pages", "2 Nov 2026", "880 KB", "Pages", false},
    {"Lease Agreement.pdf", "28 Oct 2026", "96 KB", "PDF Document", false},
    {"Harbour at Dusk.heic", "24 Oct 2026", "3.8 MB", "HEIF Image", false},
    {"Reading List.txt", "17 Oct 2026", "1 KB", "Plain Text", false},
    {"Workshop Slides.key", "11 Oct 2026", "28.6 MB", "Keynote", false},
    {"Expenses Q3.numbers", "2 Oct 2026", "256 KB", "Numbers", false},
    {"Cover Letter.pages", "26 Sep 2026", "140 KB", "Pages", false},
    {"Boarding Pass.pdf", "19 Sep 2026", "72 KB", "PDF Document", false},
    {"Garden Sketch.png", "8 Sep 2026", "1.2 MB", "PNG Image", false},
}};

struct Person {
    std::string_view name, says, at;
    unsigned tint;
};

constexpr std::array<Person, 10> people{{
    {"Ada Lovelace", "The engine is running at last.", "9:41", 0x5e5ce6},
    {"Grace Hopper", "Found the bug. It was a moth.", "Yesterday", 0x30b0c7},
    {"Alan Turing", "Can you prove you're not a machine?", "Tuesday", 0xff9f0a},
    {"Katherine Johnson", "The numbers check out.", "Monday", 0x34c759},
    {"Margaret Hamilton", "Priority displays held. We landed.", "Sunday", 0xff375f},
    {"Edsger Dijkstra", "Shortest path, as promised.", "Saturday", 0xbf5af2},
    {"Barbara Liskov", "It substitutes cleanly.", "Friday", 0x0a84ff},
    {"Donald Knuth", "Only proved it correct, not tried it.", "21 Nov", 0xff9f0a},
    {"Hedy Lamarr", "Hopping frequencies again.", "20 Nov", 0x30b0c7},
    {"Claude Shannon", "One bit at a time.", "18 Nov", 0x34c759},
}};

// The thread: who said it ("" for a time between), and what.
struct Said {
    bool me, time;
    std::string_view text;
};

constexpr std::array<Said, 15> thread{{
    {false, true, "Yesterday 18:12"},
    {false, false, "Did the cards arrive?"},
    {true, false, "All four boxes. Two got wet on the way, so I'm copying those out again tonight."},
    {false, false, "Leave the copying to me. You should check the gearing on the mill before anything runs through it."},
    {true, false, "Already done. The third column was sticking."},
    {true, false, "A drop of oil and it carries cleanly now."},
    {false, false, "Then tomorrow we find out whether any of this works."},
    {true, false, "It will work."},
    {false, true, "Today 9:38"},
    {false, false, "Are you still at the workshop?"},
    {true, false, "Yes. We fed it the first set of cards an hour ago."},
    {true, false, "It hasn't stopped since."},
    {false, false, ""},
    {true, false, "I'll be there in ten minutes."},
    {false, false, ""},
}};

std::string lower(std::string_view text) {
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

}

std::string Showcase::fitted(std::string_view text, float width, float size, Face face) {
    if (paint.measure(text, size, face) <= width) return std::string(text);
    std::string out(text);
    while (!out.empty() && paint.measure(out + "…", size, face) > width) {
        out.pop_back();
        while (!out.empty() && (static_cast<unsigned char>(out.back()) & 0xc0) == 0x80) out.pop_back();
    }
    return out + "…";
}

void Showcase::appDemo(Demo& state, int index, Rect stage) {
    const std::string_view id = state.spec->id;
    const bool music = id == "sidebar", finder = id == "sidebar-icon", messages = id == "sidebar-rows";
    const auto p = palette(inStage);
    const bool night = inStage;
    // The site's window colours: --window (--thread for Messages), --fg, --muted.
    const auto window = night ? (messages ? rgb(0x1e1e1e) : rgb(0x2a2a2a)) : rgb(0xffffff);
    const auto fg = night ? rgb(0xfafafa) : rgb(0x0a0a0a);
    const auto muted = p.muted;
    paint.fill(stage, 0, window);

    // Narrower than its breakpoint (480; Finder's is 0), it lies over the content: 280 wide at most.
    state.over = !finder && stage.w < 480;
    const bool over = state.over;
    const float amount = std::clamp(float((over ? state.openOver : state.open).value), 0.f, 1.f);
    const float sideWidth = over ? std::min(280.f, stage.w - 16) : messages ? 270 : 240;
    const float header = finder ? 54 : 102;
    // Offcanvas, the panel slides out to the left; as icons, it narrows to 50.
    const float panelWidth = finder ? 50 + (sideWidth - 50) * amount : sideWidth;
    const float slide = sideWidth + (over ? 8 : 9);
    const Rect panel{stage.x + 8 - (finder ? 0 : slide * (1 - amount)), stage.y + 8, panelWidth, stage.h - 16};
    // Down to its icons (Finder's, collapsed): rows go to the width of their icons with the panel's
    // timing, their labels cut off by them; counts are put away at once; the headings keep their line
    // and fade (opacity 200ms ease).
    const bool rail = finder && state.open.target == 0;
    auto& headings = transitions.try_emplace((static_cast<long long>(index) << 8) | 1, rail ? 0 : 1).first->second;
    if (finder) {
        headings.to(rail ? 0 : 1, now, reduced ? 0 : .2, ease);
        moving |= headings.step(now);
    }
    // The content keeps clear of the panel with a border, which is drawn on whole device pixels.
    // Over it, it takes none of the content's room.
    const float edge = over ? 0 : std::floor((finder ? panel.right() - stage.x : (8 + sideWidth) * amount) * paint.pixelScale()) / paint.pixelScale();
    const float mainX = stage.x + edge;
    const Rect main{mainX, stage.y, stage.right() - mainX, stage.h};

    // Lines as text-wrap: pretty breaks them (.page p): each as far as it goes, and a last line of
    // one word alone mended by breaking the last four again as evenly as they go.
    const auto pretty = [&](std::string_view text, float room, float size) {
        std::vector<std::string_view> words;
        for (size_t at = 0; at < text.size();) {
            size_t end = text.find(' ', at);
            if (end == std::string_view::npos) end = text.size();
            words.push_back(text.substr(at, end - at));
            at = end + 1;
        }
        const auto span = [&](size_t from, size_t to) {
            std::string joined;
            for (size_t w = from; w < to; ++w) joined += (w > from ? " " : "") + std::string(words[w]);
            return joined;
        };
        const size_t n = words.size();
        std::vector<size_t> starts{0};
        for (size_t at = 0, w = 1; w < n; ++w) {
            if (paint.measure(span(at, w + 1), size) > room) starts.push_back(at = w);
        }
        if (starts.size() > 1 && n - starts.back() == 1) {
            const size_t keep = starts.size() > 4 ? starts.size() - 4 : 0, base = starts[keep];
            std::vector<double> best(n + 1, 1e30);
            std::vector<size_t> from(n + 1, 0);
            best[base] = 0;
            for (size_t to = base + 1; to <= n; ++to) {
                for (size_t start = to; start-- > base;) {
                    const float w = paint.measure(span(start, to), size);
                    if (w > room && to - start > 1) break;
                    const double cost = to == n ? (to - start == 1 ? 1e12 : 0) : double(room - w) * (room - w);
                    if (best[start] + cost < best[to]) best[to] = best[start] + cost, from[to] = start;
                }
            }
            std::vector<size_t> tail;
            for (size_t to = n; to > base; to = from[to]) tail.insert(tail.begin(), from[to]);
            starts.resize(keep);
            starts.insert(starts.end(), tail.begin(), tail.end());
        }
        std::vector<std::string> lines;
        for (size_t l = 0; l < starts.size(); ++l) lines.push_back(span(starts[l], l + 1 < starts.size() ? starts[l + 1] : n));
        return lines;
    };

    // ---- What scrolls in the main area, under the toolbar's 60px.
    const float footer = messages ? 60 : 0;
    const Rect view{main.x, main.y, main.w, main.h - footer};
    const auto mainClip = paint.clip(view);
    const auto barBehind = paint.grab({view.x, view.y, view.w, 60});
    float top = view.y + 60 + 4 - state.scrolls[1];
    const float left = main.x + 16, width = main.w - 32;
    if (music) {
        const Rect hero{left, top, std::min(616.f, width), 150};
        paint.gradient(hero, 14, 135, {{rgb(0xff375f), 0}, {rgb(0xbf5af2), .55f}, {rgb(0x5e5ce6), 1}});
        paint.text("Made for You", hero.x + 16, cssBaseline(hero.y + 76.3f, 13, 21.45f), 13, rgb(0xffffff));
        paint.text("Morning Mix", hero.x + 16, cssBaseline(hero.y + 97.7f, 22, 36.3f), 22, rgb(0xffffff), Bold, -.02f);
        float y = hero.bottom() + 18;
        paint.text("Recently Played", left, cssBaseline(y, 13, 15.6f), 13, fg, Bold);
        y += 15.6f + 8;
        const int columns = std::max(1, static_cast<int>((width + 14) / 126));
        for (size_t i = 0; i < albums.size(); ++i) {
            const Rect cover{left + 126.f * (i % columns), y + 174.9f * (i / columns), 112, 112};
            paint.shadow({cover.x, cover.y + 1, cover.w, cover.h}, 8, 3, rgb(0, .2f));
            paint.gradient(cover, 8, 160, {{rgb(albums[i].from), 0}, {rgb(albums[i].to), 1}});
            paint.text(fitted(albums[i].title, 112, 13), cover.x, cssBaseline(cover.bottom() + 6, 13, 21.45f), 13, fg);
            paint.text(fitted(albums[i].artist, 112, 13), cover.x, cssBaseline(cover.bottom() + 27.45f, 13, 21.45f), 13, muted);
        }
        const int rows = (static_cast<int>(albums.size()) + columns - 1) / columns;
        top = y + rows * 160.9f + (rows - 1) * 14 + 16;
    } else if (finder) {
        // .demo-files: columns of 200, 140, 80 and the rest, at least 540 wide; even rows shaded.
        const float tableWidth = std::max(540.f, width);
        const std::array<float, 4> columns{0, 200, 340, 420};
        const std::array<std::string_view, 4> heads{"Name", "Date Modified", "Size", "Kind"};
        for (int c = 0; c < 4; ++c) paint.text(heads[c], left + columns[c] + 8, cssBaseline(top + 6, 11, 18.15f), 11, muted, Medium);
        paint.fill({left, top + 29.6f, tableWidth, 1}, 0, fg.alpha(.1f));
        float y = top + 30.6f;
        for (size_t i = 0; i < files.size(); ++i) {
            const Rect row{left, y, tableWidth, 33.45f};
            if (i % 2) paint.fill(row, 0, fg.alpha(.04f));
            paint.path(files[i].folder ? folderIcon : sheetIcon, {row.x + 8, row.cy() - 8, 16, 16}, 18, 1.5f, rgb(0x0a84ff));
            const float baseline = cssBaseline(row.y + 6, 13, 21.45f);
            paint.text(fitted(files[i].name, 160, 13), row.x + 32, baseline, 13, fg);
            paint.text(files[i].at, row.x + columns[1] + 8, baseline, 13, muted);
            paint.text(files[i].size, row.x + columns[2] + 8, baseline, 13, muted);
            paint.text(files[i].kind, row.x + columns[3] + 8, baseline, 13, muted);
            y += 33.45f;
        }
        top = y + 16;
    } else if (messages) {
        // .demo-thread: bubbles 70% wide at most, 7 12 in, 17 round; times 11px between.
        const float most = width * .7f;
        float y = top;
        for (const auto& said : thread) {
            std::string_view text = said.text;
            if (!said.time && text.empty()) {
                if (&said == &thread.back()) break;
                text = people[std::clamp(state.selection, 0, 9)].says;
            }
            if (said.time) {
                y += 10;
                const float w = paint.measure(text, 11);
                paint.text(text, left + (width - w) / 2, cssBaseline(y, 11, 18.15f), 11, muted);
                y += 18.15f + 4 + 4;
                continue;
            }
            const auto lines = pretty(text, most - 24, 13);
            float widest = 0;
            for (const auto& each : lines) widest = std::max(widest, paint.measure(each, 13));
            // Theirs stretch across the thread as far as 70% does; mine fit what they say.
            const float w = !said.me || lines.size() > 1 ? most : widest + 24;
            const float h = 14 + 17.55f * lines.size();
            const Rect bubble{said.me ? left + width - w : left, y, w, h};
            paint.fill(bubble, 17, said.me ? rgb(0x0a84ff) : (night ? rgb(0x3b3b3d) : rgb(0xe9e9eb)));
            for (size_t l = 0; l < lines.size(); ++l) {
                paint.text(lines[l], bubble.x + 12, cssBaseline(bubble.y + 7 + 17.55f * l, 13, 17.55f), 13,
                           said.me ? rgb(0xffffff) : fg);
            }
            y += h + 4;
        }
        top = y + 12;
    } else {
        // .demo-muted, 13px down (its margin) and 16 in.
        float y = top + 13;
        for (const auto& line : pretty("Scroll the folders: they pass up behind the search field and go out of focus there.", width, 13)) {
            paint.text(line, left, cssBaseline(y, 13, 21.45f), 13, muted);
            y += 21.45f;
        }
        top = y + 13 + 16;
    }
    state.scrollLimits[1] = std::max(0.f, top + state.scrolls[1] - view.bottom());
    {
        Hit area{view, Action::Scroll, index, 1, "Content"};
        area.upper = state.scrollLimits[1] + 2;
        add(std::move(area));
    }
    paint.soften({view.x, view.y, view.w, 60}, false, barBehind);
    paint.restore(mainClip);

    // ---- The toolbar over it: 16px in, past the trigger's room once the panel's away.
    // --lg-sidebar-trigger-room: whatever of the trigger's 44px the content's edge no longer covers.
    const float barLeft = main.x + 16 + (finder ? 0 : over ? 44 : std::max(0.f, 44 - edge));
    const auto groupGlass = night ? rgb(0x595755, .62f) : rgb(0xe6e6e6, .6f);
    // A Toolbar's row: its items 8 apart, groups as wide as they are, the title (4px in at each
    // end) giving way first, down to nothing, with its words cut short; the spacer takes what's
    // left. What still doesn't fit runs on past the end.
    struct Item {
        float width;
        bool title = false, spacer = false;
    };
    const auto place = [&](std::vector<Item>& items, std::string_view name, std::string_view subtitle) {
        float fixed = 8.f * (items.size() - 1);
        for (const auto& item : items) fixed += item.title || item.spacer ? 0 : item.width;
        const float natural = std::max(paint.measure(name, 15, Bold), subtitle.empty() ? 0 : paint.measure(subtitle, 11)) + 8;
        const float free = std::max(0.f, main.right() - 16 - barLeft - fixed);
        std::vector<float> at;
        float x = barLeft;
        for (auto& item : items) {
            if (item.title) item.width = std::min(natural, free);
            if (item.spacer) item.width = std::max(0.f, free - std::min(natural, free));
            at.push_back(x);
            x += item.width + 8;
        }
        return at;
    };
    const auto title = [&](std::string_view name, std::string_view subtitle, float x, float width) {
        const float room = width - 8;
        if (room <= 0) return;
        const auto held = paint.clip({x + 4, stage.y, room, 60});
        if (subtitle.empty()) paint.text(fitted(name, room, 15, Bold), x + 4, cssBaseline(stage.y + 25, 15, 18), 15, fg, Bold);
        else {
            paint.text(fitted(name, room, 15, Bold), x + 4, cssBaseline(stage.y + 18.4f, 15, 18), 15, fg, Bold);
            paint.text(fitted(subtitle, room, 11), x + 4, cssBaseline(stage.y + 36.4f, 11, 13.2f), 11, p.quiet);
        }
        paint.restore(held);
    };
    const float barTop = stage.y + 16;
    if (music) {
        static constexpr std::array<std::string_view, 9> titles{"Home", "Radio", "Recently Added", "Artists", "Albums", "Songs",
                                                               "All Playlists", "Focus", "Kelvin"};
        const auto name = titles[std::clamp(state.selection, 0, 8)];
        std::vector<Item> items{{84}, {0, true}, {0, false, true}, {84}, {36}};
        const auto at = place(items, name, "");
        toolbarGroup({at[0], barTop, 84, 36}, index, 20, {backIcon, forwardIcon}, -1, 21, groupGlass, fg, 1.5f);
        title(name, "", at[1], items[1].width);
        toolbarGroup({at[3], barTop, 84, 36}, index, 22,
                     {"M2.5 5h2.5c3 0 4 8 7 8h3.5M13.5 11l2 2-2 2M2.5 13h2.5c1 0 1.8-.9 2.5-2M10.5 7c.5-1.1 1.1-2 2-2h3M13.5 3l2 2-2 2",
                      "M5.5 3.5v11l9-5.5z"}, state.check[2] ? 22 : -1, -1, groupGlass, fg, 1.5f);
        toolbarGroup({at[4], barTop, 36, 36}, index, 24, {ellipsisIcon}, -1, -1, groupGlass, fg, 1);
    } else if (finder) {
        static constexpr std::array<std::string_view, 4> places{"Recents", "Desktop", "Documents", "Downloads"};
        const auto name = places[std::clamp(state.selection, 0, 3)];
        std::vector<Item> items{{84}, {0, true}, {0, false, true}, {124}, {84}};
        const auto at = place(items, name, "16 items");
        toolbarGroup({at[0], barTop, 84, 36}, index, 20, {backIcon, forwardIcon}, -1, 21, groupGlass, fg, 1.5f);
        title(name, "16 items", at[1], items[1].width);
        toolbarGroup({at[3], barTop, 124, 36}, index, 22, {gridIcon, listIcon, "M3 3.5h12v11H3zM7 3.5v11M11 3.5v11"},
                     22 + int(state.values[5]), -1, groupGlass, fg, 1.5f);
        toolbarGroup({at[4], barTop, 84, 36}, index, 25,
                     {"M9 11V2.5M6 5l3-3 3 3M4.5 8.5v6h9v-6", "M8 13A5 5 0 1 0 8 3a5 5 0 0 0 0 10zM11.5 11.5 15 15"}, -1, -1, groupGlass, fg, 1.5f);
    } else if (messages) {
        const auto name = people[std::clamp(state.selection, 0, 9)].name;
        std::vector<Item> items{{0, true}, {0, false, true}, {36}, {36}};
        const auto at = place(items, name, "");
        title(name, "", at[0], items[0].width);
        toolbarGroup({at[2], barTop, 36, 36}, index, 22,
                     {"M2.5 5.5a1 1 0 0 1 1-1h7a1 1 0 0 1 1 1v7a1 1 0 0 1-1 1h-7a1 1 0 0 1-1-1zM11.5 8l4-2.5v7l-4-2.5"}, -1, -1, groupGlass, fg, 1.5f);
        toolbarGroup({at[3], barTop, 36, 36}, index, 23,
                     {"M9 15.5a6.5 6.5 0 1 0 0-13 6.5 6.5 0 0 0 0 13zM9 8.5v4M9 5.5h.01"}, -1, -1, groupGlass, fg, 1.5f);
        // .demo-compose: a field for the message, 8px down and 16 in.
        input({main.x + 16, main.bottom() - 52, main.w - 32, 40}, "Message", state.fields[1], index, 1);
    } else {
        static constexpr std::array<std::string_view, 19> names{"All iCloud", "Notes", "Recipes", "Travel", "Reading", "Work", "Garden",
                                                                "House", "Drafts", "Receipts", "Sketches", "Meeting Notes", "Lists",
                                                                "Journal", "Archive", "Family", "Book Club", "Allotment", "Road Trip"};
        const auto name = names[std::clamp(state.selection, 0, 18)];
        std::vector<Item> items{{0, true}, {0, false, true}, {36}};
        const auto at = place(items, name, "iCloud");
        title(name, "iCloud", at[0], items[0].width);
        toolbarGroup({at[2], barTop, 36, 36}, index, 22, {"M9 3.5v11M3.5 9h11"}, -1, -1, groupGlass, fg, 1.5f);
    }

    // ---- The sidebar: a panel of glass, its header, its rows passing up under the header (and
    // the footer) and out of focus there, and its trigger.
    // Over the content, a scrim (20% black) comes and goes behind it over 300 ms, and closes it.
    if (over && state.scrim.value > 0) {
        paint.fill(stage, 0, rgb(0, .2f * float(state.scrim.value)));
        if (state.openOver.target > .5) hit(Action::Option, index, 14, stage, "Close Sidebar");
    }
    if (panel.right() > stage.x) {
        const auto sidebarGlass = messages ? (night ? rgb(0x2f2e2d, .62f) : rgb(0xecebea, .6f))
                                           : (night ? rgb(0x131313, .62f) : rgb(0xe3e2e1, .6f));
        paint.glass(panel, 16, sidebarGlass, 16, 12, 1, .5f, 1, night ? .18f : .42f);
        const auto held = paint.clip(panel);
        const float foot = music ? 66 : 0;
        const Rect head{panel.x, panel.y, panel.w, header};
        const Rect under{panel.x, panel.bottom() - foot, panel.w, foot};
        const auto headBehind = paint.grab(head);
        const auto footBehind = foot > 0 ? paint.grab(under) : std::vector<std::uint32_t>{};
        const Rect list{panel.x + (finder ? 8 + 2 * amount : 10), panel.y, finder ? panel.w - 16 - 4 * amount : panel.w - 20, panel.h - foot};
        float y = panel.y + header - state.scrolls[0];
        const auto selection = messages ? p.fill : p.selected;
        const auto rowText = p.text;
        int item = 0;
        const auto row = [&](float rowY, float h, float round) {
            const Rect at{list.x, rowY, finder ? 34 + (list.w - 34) * amount : list.w, h};
            if (item == state.selection) paint.fill(at, round, selection);
            else if (!touching && at.contains(hoverX, hoverY) && panel.contains(hoverX, hoverY)) paint.fill(at, round, p.highlight);
            return at;
        };
        if (messages) {
            for (const auto& person : people) {
                const Rect at = row(y, 48, 10);
                const bool chosen = item == state.selection;
                const auto ink = chosen ? rgb(0xffffff) : p.text;
                paint.fill({at.x + 8, at.y + 6, 36, 36}, 18, rgb(person.tint));
                const std::string letter(person.name.substr(0, 1));
                paint.center(letter, {at.x + 8, at.y + 6, 36, 36}, 13, rgb(0xffffff), Bold);
                const float when = paint.measure(person.at, 13);
                paint.text(person.at, at.right() - 10 - when, cssBaseline(at.y + 7.3f, 13, 16.25f), 13, ink.alpha(ink.a * .6f));
                paint.text(fitted(person.name, at.w - 64 - 8 - when, 13, Bold), at.x + 54, cssBaseline(at.y + 7.3f, 13, 16.25f), 13, ink, Bold);
                paint.text(fitted(person.says, at.w - 64, 13), at.x + 54, cssBaseline(at.y + 24.5f, 13, 16.25f), 13, ink.alpha(ink.a * .6f));
                hit(Action::Segment, index, item, at, person.name);
                y += 50;
                ++item;
            }
        } else {
            std::vector<Group> groups;
            if (music) {
                groups = {{"", {{"Home", "M3 8.5 9 3.5l6 5v6h-4v-4H7v4H3z"},
                                {"Radio", "M9 10.5a1.5 1.5 0 1 0 0-3 1.5 1.5 0 0 0 0 3zM5.5 12.5a5 5 0 0 1 0-7M12.5 5.5a5 5 0 0 1 0 7M3.5 14.5a8 8 0 0 1 0-11M14.5 3.5a8 8 0 0 1 0 11"}}},
                          {"Library", {{"Recently Added", "M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v3l2 1.5"},
                                       {"Artists", "M9 9.5a3 3 0 1 0 0-6 3 3 0 0 0 0 6zM3.5 15c.6-2.6 2.8-4 5.5-4s4.9 1.4 5.5 4"},
                                       {"Albums", "M3.5 3.5h11v11h-11zM9 11a2 2 0 1 0 0-4 2 2 0 0 0 0 4z", 128},
                                       {"Songs", "M7 13.5V4.5l7-1.5v9M7 13.5a2 2 0 1 1-4 0 2 2 0 0 1 4 0zM14 12a2 2 0 1 1-4 0 2 2 0 0 1 4 0z", 1204}}},
                          {"Playlists", {{"All Playlists", gridIcon}, {"Focus", folderIcon}}}};
            } else if (finder) {
                groups = {{"Favourites", {{"Recents", "M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v3l2 1.5"},
                                          {"Desktop", "M2.5 4h13v8h-13zM6.5 15h5M9 12v3"},
                                          {"Documents", sheetIcon},
                                          {"Downloads", "M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v6M6.5 9.5 9 12l2.5-2.5"}}}};
            } else {
                // Notes: its folders, as many as the search finds, with their counts.
                const std::string sought = lower(state.fields[0]);
                const std::vector<std::pair<std::string_view, std::vector<std::string_view>>> all{
                    {"iCloud", {"All iCloud", "Notes", "Recipes", "Travel", "Reading", "Work", "Garden", "House"}},
                    {"On My Mac", {"Drafts", "Receipts", "Sketches", "Meeting Notes", "Lists", "Journal", "Archive"}},
                    {"Shared", {"Family", "Book Club", "Allotment", "Road Trip"}}};
                for (const auto& [name, folders] : all) {
                    Group group{name, {}};
                    for (const auto folder : folders) {
                        if (lower(folder).find(sought) == std::string::npos) continue;
                        const int count = 3 + (static_cast<int>(group.rows.size()) * 7 + static_cast<int>(folder.size())) % 24;
                        group.rows.push_back({folder, folderIcon, count});
                    }
                    if (!group.rows.empty()) groups.push_back(group);
                }
            }
            for (size_t g = 0; g < groups.size(); ++g) {
                if (g) y += 14;
                if (!groups[g].title.empty()) {
                    paint.text(groups[g].title, list.x + 8, cssBaseline(y + (24 - 13.75f) / 2, 11, 13.75f), 11,
                               p.quiet.alpha(p.quiet.a * (finder ? float(headings.value) : 1)), Bold);
                    if (music && g == 2) {
                        // SidebarGroupAction: a 22px button, a 14px plus in --lg-muted.
                        paint.path("M9 4v10M4 9h10", {list.right() - 22, y + 5, 14, 14}, 18, 1.5f, p.quiet);
                    }
                    y += 24;
                }
                for (size_t r = 0; r < groups[g].rows.size(); ++r) {
                    if (r) y += 2;
                    const auto& entry = groups[g].rows[r];
                    const Rect at = row(y, 30, 8);
                    paint.path(entry.icon, {at.x + 8, at.y + 6, 18, 18}, 18, 1.5f, p.fill);
                    const bool disclosure = music && entry.label == "Focus";
                    const float room = at.w - 34 - 8 - (disclosure ? 22 : 0);
                    {
                        const auto cut = paint.clip(at);
                        paint.text(fitted(entry.label, std::max(0.f, room), 13, Medium), at.x + 34, cssBaseline(at.y + 6.875f, 13, 16.25f), 13,
                                   rowText, Medium);
                        paint.restore(cut);
                    }
                    if (entry.badge && !rail) {
                        const auto count = std::to_string(entry.badge);
                        paint.text(count, list.right() - 10 - paint.measure(count, 12), cssBaseline(at.y + 7.5f, 12, 15), 12, p.quiet);
                    }
                    if (disclosure) paint.path("m3.5 1.5 3.5 3.5-3.5 3.5", {at.right() - 20, at.y + 10, 10, 10}, 10, 1.7f, p.quiet);
                    hit(Action::Segment, index, item, at, entry.label);
                    y += 30;
                    ++item;
                }
            }
        }
        y += 10 + state.scrolls[0];
        state.scrollLimits[0] = std::max(0.f, y - (panel.bottom() - foot));
        {
            Hit area{{panel.x, panel.y + header, panel.w, panel.h - header - foot}, Action::Scroll, index, 0, "Sidebar"};
            area.upper = state.scrollLimits[0] + 2;
            add(std::move(area));
        }
        paint.soften(head, false, headBehind);
        if (foot > 0) {
            paint.soften(under, true, footBehind);
            // The footer's lg row: a 30px avatar 8px in and the name at 48.
            const Rect at{list.x, under.y + 10, list.w, 46};
            if (!touching && at.contains(hoverX, hoverY)) paint.fill(at, 10, p.highlight);
            paint.fill({at.x + 8, at.y + 8, 30, 30}, 15, rgb(0xff375f));
            paint.center("K", {at.x + 8, at.y + 8, 30, 30}, 13, rgb(0xffffff), Bold);
            paint.text("Kelvin", at.x + 48, cssBaseline(at.y + 14.875f, 13, 16.25f), 13, p.text, Medium);
        }
        if (!finder) {
            input({panel.x + 10, panel.y + 52, panel.w - 20, 40}, "Search", state.fields[0], index, 0, true,
                  night ? rgb(0x969696, .4f) : rgb(0xedeceb, .6f), night ? -1 : 1,
                  night ? std::nullopt : std::optional<Color>(rgb(0, .1f)));
        }
        paint.restore(held);
    }

    // The trigger: in the panel's header while it's out, at the window's corner once it's away.
    // .lg-sidebar-bar: offcanvas, it rides the panel's corner as that slides away and stops at the
    // content's (16); down to icons, it eases to the middle of the rail.
    const float gone = 1 - amount;
    const float triggerX = finder ? std::lerp(stage.x + 15, stage.x + 8 + sideWidth - 44, amount)
                                  : stage.x + std::max(16.f, 8 + sideWidth - 44 - gone * slide);
    const Rect trigger{triggerX, stage.y + 16, 36, 36};
    const Rect drawn = pressedBox(trigger, index, Action::Option, 10, 10);
    const auto onPanel = night ? rgb(0x595755, .62f) : rgb(0xfafafa, .6f);
    paint.glass(drawn, 18, mix(p.field, onPanel, finder ? 1 : amount), 3, 6, 1, .5f, 1, night ? .27f : .5f, 1.95f, 1, 0, 2, 1,
                RimLight::Along);
    paint.outline(drawn.inset(-.5f, -.5f), 18.5f, .5f, p.fieldEdge);
    if (isHeld(Action::Option, index, 10)) paint.fill(drawn, 18, p.selection);
    else if (!touching && trigger.contains(hoverX, hoverY)) paint.fill(drawn, 18, night ? rgb(0xffffff, .1f) : rgb(0, .05f));
    paint.path("M5 3.75h8a2.75 2.75 0 0 1 2.75 2.75v5a2.75 2.75 0 0 1-2.75 2.75h-8a2.75 2.75 0 0 1-2.75-2.75v-5A2.75 2.75 0 0 1 5 3.75zM6.75 3.75v10.5",
               {drawn.cx() - 10, drawn.cy() - 10, 20, 20}, 18, 1.5f, p.text);
    Hit button{trigger, Action::Option, index, 10, "Toggle Sidebar"};
    button.pressArea = trigger;
    add(std::move(button));
}

}
