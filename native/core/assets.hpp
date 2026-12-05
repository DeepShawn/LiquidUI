#pragma once

#include <cstddef>

namespace liquidui {

struct Blob {
    const unsigned char* data;
    std::size_t size;
};

struct Example {
    const char* id;
    const char* title;
    const char* lead;
    const char* code;
    int scene;
    int height;
    unsigned excludedScenes;
    bool window;
};

struct Property {
    const char* name;
    const char* type;
    const char* description;
};

struct Page {
    const char* path;
    const char* title;
    const char* lead;
    const Example* examples;
    int exampleCount;
    const Property* properties;
    int propertyCount;
};

extern const Blob wallpapers[4];
extern const Blob fonts[4];
extern const Blob glyphAtlas;
extern const Blob wordmarks[2];
extern const char* const glyphNames[];
extern const char* const pageGlyphs[];
extern const int glyphCount;
extern const Page pages[];
extern const int pageCount;

}
