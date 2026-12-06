#pragma once

#include <cstddef>

namespace liquidui {

struct Blob {
    const unsigned char* data;
    std::size_t size;
};

// Inline styles of a paragraph's spans, as the Web React page marks them up.
enum SpanStyle { InlineCode = 1, InlineLink = 2, InlineStrong = 4, InlineEmphasis = 8,
                 InlineBare = 16 /* code drawn muted, without its pill: a props table's types */ };
// Sugar-high's token kinds, the style of a span in highlighted code.
enum class Token { Plain, Space, Sign, String, Entity, Property, Identifier, JsxLiterals, Class, Keyword, Comment, Break };

struct Span {
    const char* text;
    int style;
    const char* link;
};

struct Line {
    const Span* spans;
    int count;
};

// A table cell: inline text and code, then a note paragraph under it.
struct Cell {
    const Span* spans;
    int count;
    const Span* note;
    int noteCount;
};

enum class Block { Heading, Subheading, Paragraph, List, Code, Plain, Settings, Preview, Table };

// One block of a page, in the order the Web React page has it.
struct Section {
    Block kind;
    const char* text;   // A heading's words, or a code block's source to copy.
    const Line* lines;  // A paragraph's one line of spans, a list's items, or code's lines.
    int count;          // How many lines, or a table's rows under its head.
    const Cell* cells;  // A table's head and then its rows, `columns` to a row.
    int columns;
    int example;        // A preview's example.
};

struct Example {
    const char* id;
    const char* source;
    const Line* code;
    int lineCount;
    int scene;
    int height;
    unsigned excludedScenes;
    bool window;
};

struct Page {
    const char* path;
    const char* title;
    const char* lead;
    const Example* examples;
    int exampleCount;
    const Section* blocks;
    int blockCount;
    int section;
    int previous, next;
    const char* previousLabel;
    const char* nextLabel;
};

extern const Blob wallpapers[4];
extern const Blob fonts[5];
extern const Blob glyphAtlas;
extern const Blob wordmarks[2];
extern const char* const glyphNames[];
extern const char* const pageGlyphs[];
extern const int glyphCount;
extern const Page pages[];
extern const int pageCount;
extern const char* const sections[];
extern const int sectionCount;
extern const char* const version;

}
