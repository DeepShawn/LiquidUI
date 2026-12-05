#ifndef LIQUIDUI_NATIVE_H
#define LIQUIDUI_NATIVE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LiquidUI LiquidUI;

enum LiquidUIPointer { LUI_DOWN, LUI_MOVE, LUI_UP, LUI_CANCEL, LUI_CONTEXT };
enum LiquidUIKey {
    LUI_TAB = 1, LUI_ENTER, LUI_ESCAPE, LUI_BACKSPACE, LUI_LEFT, LUI_RIGHT, LUI_UP_ARROW,
    LUI_DOWN_ARROW, LUI_HOME, LUI_END, LUI_SLASH, LUI_SPACE, LUI_BACK
};
enum LiquidUIModifier { LUI_SHIFT = 1, LUI_COMMAND = 2 };

typedef struct {
    float x, y, width, height;
    const char* text;
    const char* label;
    int search;
} LiquidUIField;

LiquidUI* liquidui_create(void);
void liquidui_destroy(LiquidUI* ui);
void liquidui_theme(LiquidUI* ui, int dark);
void liquidui_reduce_motion(LiquidUI* ui, int reduced);
int liquidui_route(LiquidUI* ui, const char* path);
const char* liquidui_current_route(const LiquidUI* ui);
void liquidui_pointer(LiquidUI* ui, enum LiquidUIPointer event, float x, float y, int touch);
void liquidui_scroll(LiquidUI* ui, float x, float y, float distance);
int liquidui_key(LiquidUI* ui, enum LiquidUIKey key, unsigned modifiers);
int liquidui_field(const LiquidUI* ui, LiquidUIField* field);
void liquidui_text(LiquidUI* ui, const char* text);
const char* liquidui_take_copy(LiquidUI* ui);
const char* liquidui_take_url(LiquidUI* ui);

// Pixels are opaque 0xFFRRGGBB in row-major order, valid until the next draw.
const uint32_t* liquidui_draw(LiquidUI* ui, int width, int height, float scale, double seconds);
int liquidui_needs_frame(const LiquidUI* ui);

#ifdef __cplusplus
}
#endif

#endif
