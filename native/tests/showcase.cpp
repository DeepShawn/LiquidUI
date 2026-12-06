#include "assets.hpp"
#include "liquidui.h"
#include "spring.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string_view>

namespace {

void require(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

std::uint64_t signature(const std::uint32_t* pixels, int count) {
    std::uint64_t hash = 14695981039346656037ull;
    for (int i = 0; i < count; ++i) hash = (hash ^ pixels[i]) * 1099511628211ull;
    return hash;
}

void snapshot(const char* path, const std::uint32_t* pixels, int width, int height) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (int i = 0; i < width * height; ++i) {
        const auto pixel = pixels[i];
        const std::array<char, 3> rgb{char(pixel >> 16), char(pixel >> 8), char(pixel)};
        out.write(rgb.data(), rgb.size());
    }
    require(out.good(), "Could not save snapshot");
}

void press(LiquidUI* app, float x, float y, int touch = 0) {
    liquidui_pointer(app, LUI_DOWN, x, y, touch);
    liquidui_pointer(app, LUI_UP, x, y, touch);
}

}

int main(int argc, char** argv) {
    auto app = std::unique_ptr<LiquidUI, decltype(&liquidui_destroy)>(liquidui_create(), liquidui_destroy);
    liquidui_theme(app.get(), 0);
    if (argc >= 3) {
        require(liquidui_route(app.get(), argv[1]), "Unknown route");
        const int w = argc >= 5 ? std::atoi(argv[3]) : 1280, h = argc >= 5 ? std::atoi(argv[4]) : 850;
        // A sixth argument draws the dark theme.
        if (argc >= 7 && std::string_view(argv[6]) == "dark") liquidui_theme(app.get(), 1);
        liquidui_draw(app.get(), w, h, 1, 0);
        // An optional fifth argument scrolls the page down that far first.
        if (argc >= 6) liquidui_scroll(app.get(), w / 2.f + 200, h / 2.f, static_cast<float>(std::atof(argv[5])));
        // Let what the scroll set going settle, as a browser's screenshot is taken after it has.
        for (int frame = 1; frame < 120; ++frame) liquidui_draw(app.get(), w, h, 1, frame / 60.0);
        snapshot(argv[2], liquidui_draw(app.get(), w, h, 1, 2), w, h);
        return 0;
    }

    const int width = 1280, height = 850;
    std::set<std::string_view> examples;
    for (int i = 0; i < liquidui::pageCount; ++i) {
        const auto& page = liquidui::pages[i];
        require(liquidui_route(app.get(), page.path), page.path);
        require(std::string_view(liquidui_current_route(app.get())) == page.path, "Wrong page");
        for (int e = 0; e < page.exampleCount; ++e) {
            require(page.examples[e].lineCount > 0, "Empty native example");
            examples.insert(page.examples[e].id);
        }
        // The rendered surface includes the real navigation, artwork, and controls.
        require(liquidui_draw(app.get(), width, height, 1, i) != nullptr, "Missing frame");
        liquidui_scroll(app.get(), width / 2.f, height / 2.f, 10000);
        require(liquidui_draw(app.get(), 390, 844, 1, i + .016) != nullptr, "Missing mobile frame");
    }
    require(examples.size() == 49 && liquidui::pageCount == 28, "Showcase examples differ from React");

    auto spring = liquidui::Spring(0);
    spring.to(1);
    spring.step(.016, 1000, 80);
    require(std::abs(spring.value - .08551760463443406) < 1e-8, "16 ms switch spring changed");
    for (int i = 0; i < 80; ++i) spring.step(.016, 1000, 80);
    require(!spring.moving() && spring.value == 1, "Spring never settled");

    require(liquidui_route(app.get(), "/docs/components/switch"), "Switch route missing");
    auto at = [&](double time) { return signature(liquidui_draw(app.get(), width, height, 1, time), width * height); };
    const auto before = at(30);
    press(app.get(), 659, 406);
    require(before != at(30.08), "Switch click did not change its animated frame");
    require(liquidui_route(app.get(), "/"), "Home route missing");
    liquidui_reduce_motion(app.get(), 1);
    auto phone = [&](double time) { return liquidui_draw(app.get(), 390, 844, 1, time); };
    const auto preview = signature(phone(31), 390 * 844);
    liquidui_pointer(app.get(), LUI_DOWN, 70, 278, 1);
    liquidui_pointer(app.get(), LUI_MOVE, 159, 278, 1);
    liquidui_pointer(app.get(), LUI_UP, 159, 320, 1);
    require(signature(phone(31.1), 390 * 844) != preview, "Dragging the preview selector did not open Code");
    press(app.get(), 70, 278, 1);
    require(signature(phone(31.2), 390 * 844) == preview, "Returning to Preview did not restore its original frame");
    require(liquidui_key(app.get(), LUI_SLASH, 0), "Search shortcut not accepted");
    liquidui_text(app.get(), "Sheet");
    LiquidUIField field{};
    require(liquidui_field(app.get(), &field) && std::string_view(field.text) == "Sheet", "Search input did not accept native text");
    liquidui_key(app.get(), LUI_ESCAPE, 0);
    require(!liquidui_field(app.get(), &field), "Escape left the editor open");
    std::cout << liquidui::pageCount << " routes and " << examples.size() << " example sources verified\n";
}
