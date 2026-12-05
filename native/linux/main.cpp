#include "liquidui.h"

#include <gtk/gtk.h>
#include <memory>
#include <string_view>

namespace {

struct State {
    std::unique_ptr<LiquidUI, decltype(&liquidui_destroy)> model{liquidui_create(), liquidui_destroy};
    GtkWidget* frame = nullptr;
    GtkWidget* entry = nullptr;
    bool updating = false;
};

void syncField(State& state) {
    LiquidUIField field{};
    state.updating = true;
    if (liquidui_field(state.model.get(), &field)) {
        if (std::string_view(gtk_entry_get_text(GTK_ENTRY(state.entry))) != field.text) {
            gtk_entry_set_text(GTK_ENTRY(state.entry), field.text);
            gtk_editable_set_position(GTK_EDITABLE(state.entry), -1);
        }
        gtk_widget_grab_focus(state.entry);
    } else if (gtk_widget_has_focus(state.entry)) {
        gtk_widget_grab_focus(state.frame);
    }
    state.updating = false;
}

void update(State& state) {
    syncField(state);
    if (const auto* copied = liquidui_take_copy(state.model.get())) {
        auto* clipboard = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
        gtk_clipboard_set_text(clipboard, copied, -1);
        gtk_clipboard_store(clipboard);
    }
    if (const auto* url = liquidui_take_url(state.model.get())) gtk_show_uri_on_window(
        GTK_WINDOW(gtk_widget_get_toplevel(state.frame)), url, GDK_CURRENT_TIME, nullptr);
    gtk_widget_queue_draw(state.frame);
}

gboolean draw(GtkWidget* widget, cairo_t* context, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    const int scale = gtk_widget_get_scale_factor(widget);
    const int width = gtk_widget_get_allocated_width(widget) * scale;
    const int height = gtk_widget_get_allocated_height(widget) * scale;
    const auto* source = liquidui_draw(state.model.get(), width, height, float(scale), g_get_monotonic_time() / 1e6);
    auto* frame = cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(const_cast<uint32_t*>(source)),
                                                       CAIRO_FORMAT_RGB24, width, height, width * 4);
    cairo_surface_set_device_scale(frame, scale, scale);
    cairo_set_source_surface(context, frame, 0, 0);
    cairo_paint(context);
    cairo_surface_destroy(frame);
    return TRUE;
}

gboolean button(GtkWidget*, GdkEventButton* event, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    if (event->button != 1 && event->button != 3) return FALSE;
    const bool down = event->type == GDK_BUTTON_PRESS;
    if (event->button == 3 && !down) return TRUE;
    liquidui_pointer(state.model.get(), event->button == 3 ? LUI_CONTEXT : down ? LUI_DOWN : LUI_UP,
                     static_cast<float>(event->x), static_cast<float>(event->y), 0);
    update(state);
    return TRUE;
}

gboolean move(GtkWidget*, GdkEventMotion* event, gpointer userdata) {
    if (!(event->state & GDK_BUTTON1_MASK)) return FALSE;
    auto& state = *static_cast<State*>(userdata);
    liquidui_pointer(state.model.get(), LUI_MOVE, float(event->x), float(event->y), 0);
    gtk_widget_queue_draw(state.frame);
    return TRUE;
}

gboolean touch(GtkWidget*, GdkEventTouch* event, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    const auto phase = event->type == GDK_TOUCH_BEGIN ? LUI_DOWN : event->type == GDK_TOUCH_UPDATE ? LUI_MOVE :
                       event->type == GDK_TOUCH_END ? LUI_UP : LUI_CANCEL;
    liquidui_pointer(state.model.get(), phase, float(event->x), float(event->y), 1);
    update(state);
    return TRUE;
}

gboolean scroll(GtkWidget*, GdkEventScroll* event, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    const auto vertical = event->direction == GDK_SCROLL_SMOOTH ? event->delta_y :
                          (event->direction == GDK_SCROLL_UP ? -1.0 : 1.0);
    liquidui_scroll(state.model.get(), float(event->x), float(event->y), float(vertical) * 48);
    gtk_widget_queue_draw(state.frame);
    return TRUE;
}

gboolean key(GtkWidget*, GdkEventKey* event, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    LiquidUIKey key;
    switch (event->keyval) {
        case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: key = LUI_TAB; break;
        case GDK_KEY_Escape: key = LUI_ESCAPE; break;
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: key = LUI_ENTER; break;
        case GDK_KEY_Left: key = LUI_LEFT; break;
        case GDK_KEY_Right: key = LUI_RIGHT; break;
        case GDK_KEY_Up: key = LUI_UP_ARROW; break;
        case GDK_KEY_Down: key = LUI_DOWN_ARROW; break;
        case GDK_KEY_Home: key = LUI_HOME; break;
        case GDK_KEY_End: key = LUI_END; break;
        case GDK_KEY_space: key = LUI_SPACE; break;
        case GDK_KEY_slash: key = LUI_SLASH; break;
        case GDK_KEY_Back: key = LUI_BACK; break;
        default: return FALSE;
    }
    const unsigned modifiers = ((event->state & GDK_SHIFT_MASK) ? LUI_SHIFT : 0) |
                               ((event->state & GDK_CONTROL_MASK) ? LUI_COMMAND : 0);
    if (!liquidui_key(state.model.get(), key, modifiers)) return FALSE;
    update(state);
    return TRUE;
}

void syncAppearance(GtkSettings* settings, GParamSpec*, gpointer userdata) {
    auto& state = *static_cast<State*>(userdata);
    gboolean dark = FALSE, animations = TRUE;
    gchar* theme = nullptr;
    g_object_get(settings, "gtk-application-prefer-dark-theme", &dark, "gtk-enable-animations", &animations,
                 "gtk-theme-name", &theme, nullptr);
    liquidui_theme(state.model.get(), dark || (theme && g_strrstr(theme, "dark")));
    liquidui_reduce_motion(state.model.get(), !animations);
    g_free(theme);
    gtk_widget_queue_draw(state.frame);
}

void activate(GtkApplication* app, gpointer) {
    auto* window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "LiquidUI");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 840);
    gtk_widget_set_size_request(window, 360, 420);

    auto* state = new State;
    g_object_set_data_full(G_OBJECT(window), "liquidui", state, [](gpointer value) { delete static_cast<State*>(value); });
    auto* overlay = gtk_overlay_new();
    state->frame = gtk_drawing_area_new();
    gtk_widget_set_can_focus(state->frame, TRUE);
    gtk_container_add(GTK_CONTAINER(overlay), state->frame);
    // GTK keeps the native IME and text selection. The glass field paints its own text.
    state->entry = gtk_entry_new();
    gtk_widget_set_opacity(state->entry, 0);
    gtk_widget_set_halign(state->entry, GTK_ALIGN_START);
    gtk_widget_set_valign(state->entry, GTK_ALIGN_START);
    gtk_widget_set_margin_top(state->entry, 0);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), state->entry);
    gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(overlay), state->entry, TRUE);
    gtk_container_add(GTK_CONTAINER(window), overlay);

    gtk_widget_add_events(state->frame, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON_MOTION_MASK |
                          GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK | GDK_TOUCH_MASK);
    g_signal_connect(state->frame, "draw", G_CALLBACK(draw), state);
    g_signal_connect(state->frame, "button-press-event", G_CALLBACK(button), state);
    g_signal_connect(state->frame, "button-release-event", G_CALLBACK(button), state);
    g_signal_connect(state->frame, "motion-notify-event", G_CALLBACK(move), state);
    g_signal_connect(state->frame, "touch-event", G_CALLBACK(touch), state);
    g_signal_connect(state->frame, "scroll-event", G_CALLBACK(scroll), state);
    g_signal_connect(window, "key-press-event", G_CALLBACK(key), state);
    g_signal_connect(state->entry, "changed", G_CALLBACK(+[](GtkEditable* field, gpointer userdata) {
        auto& current = *static_cast<State*>(userdata);
        if (current.updating) return;
        liquidui_text(current.model.get(), gtk_entry_get_text(GTK_ENTRY(field)));
        gtk_widget_queue_draw(current.frame);
    }), state);
    gtk_widget_add_tick_callback(state->frame, [](GtkWidget* view, GdkFrameClock*, gpointer userdata) -> gboolean {
        if (liquidui_needs_frame(static_cast<State*>(userdata)->model.get())) gtk_widget_queue_draw(view);
        return G_SOURCE_CONTINUE;
    }, state, nullptr);
    auto* settings = gtk_settings_get_default();
    for (const auto* property : {"notify::gtk-theme-name", "notify::gtk-application-prefer-dark-theme", "notify::gtk-enable-animations"}) {
        const auto connection = g_signal_connect(settings, property, G_CALLBACK(syncAppearance), state);
        auto* id = new gulong(connection);
        g_signal_connect_data(window, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer data) {
            g_signal_handler_disconnect(gtk_settings_get_default(), *static_cast<gulong*>(data));
        }), id, [](gpointer data, GClosure*) { delete static_cast<gulong*>(data); }, G_CONNECT_DEFAULT);
    }
    syncAppearance(settings, nullptr, state);
    gtk_widget_show_all(window);
    gtk_widget_grab_focus(state->frame);
}

}

int main(int argc, char** argv) {
    auto* app = gtk_application_new("io.github.deepshawn.LiquidUI", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    const int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
