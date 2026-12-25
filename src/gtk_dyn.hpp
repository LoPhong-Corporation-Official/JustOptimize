#pragma once

#include <dlfcn.h>
#include <stdexcept>
#include <string>

namespace gtkdyn {

using GCallback = void (*)();
using GSourceFunc = int (*)(void*);
using GClosureNotify = void (*)(void*, void*);

constexpr int GTK_WINDOW_TOPLEVEL = 0;
constexpr int GTK_ORIENTATION_HORIZONTAL = 0;
constexpr int GTK_ORIENTATION_VERTICAL = 1;
constexpr int GTK_POLICY_AUTOMATIC = 1;
constexpr int GTK_POLICY_NEVER = 2;
constexpr int GTK_SELECTION_NONE = 0;
constexpr int GTK_ALIGN_START = 1;
constexpr int GTK_ALIGN_END = 2;
constexpr int GTK_ALIGN_CENTER = 3;
constexpr int GTK_ALIGN_FILL = 0;
constexpr int GTK_WRAP_WORD_CHAR = 3;
constexpr int GTK_DIALOG_MODAL = 1;
constexpr int GTK_DIALOG_DESTROY_WITH_PARENT = 2;
constexpr int GTK_MESSAGE_INFO = 0;
constexpr int GTK_MESSAGE_WARNING = 1;
constexpr int GTK_MESSAGE_QUESTION = 2;
constexpr int GTK_MESSAGE_ERROR = 3;
constexpr int GTK_BUTTONS_OK = 1;
constexpr int GTK_BUTTONS_YES_NO = 4;
constexpr int GTK_RESPONSE_ACCEPT = -3;
constexpr int GTK_RESPONSE_CANCEL = -6;
constexpr int GTK_RESPONSE_YES = -8;
constexpr int GTK_FILE_CHOOSER_ACTION_SAVE = 1;
constexpr int GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER = 2;
constexpr int GTK_ICON_SIZE_DND = 5;
constexpr int GTK_ICON_SIZE_LARGE_TOOLBAR = 3;
constexpr int GTK_ICON_SIZE_BUTTON = 4;
constexpr unsigned int GTK_STYLE_PROVIDER_PRIORITY_APPLICATION = 600;
constexpr int GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT = 4;
constexpr int GTK_STACK_TRANSITION_TYPE_CROSSFADE = 1;
constexpr int GTK_STACK_TRANSITION_TYPE_OVER_RIGHT_LEFT = 14;
constexpr int GTK_POS_LEFT = 0;

struct GtkApi {
    void* lib_gtk = nullptr;
    void* lib_gdk = nullptr;
    void* lib_pixbuf = nullptr;
    void* lib_gobj = nullptr;
    void* lib_glib = nullptr;

    // GLib / GObject
    unsigned long (*g_signal_connect_data)(void*, const char*, GCallback, void*, GClosureNotify, int) = nullptr;
    unsigned int (*g_idle_add)(GSourceFunc, void*) = nullptr;
    void (*g_free)(void*) = nullptr;
    void (*g_object_unref)(void*) = nullptr;

    // GDK
    void* (*gdk_screen_get_default)() = nullptr;
    void* (*gdk_display_get_default)() = nullptr;
    void* (*gdk_atom_intern)(const char*, int) = nullptr;
    void* (*gdk_pixbuf_new_from_file_at_scale)(const char*, int, int, int, void**) = nullptr;

    // Clipboard
    void* (*gtk_clipboard_get_for_display)(void*, void*) = nullptr;
    void (*gtk_clipboard_set_text)(void*, const char*, int) = nullptr;

    // GTK core
    void (*gtk_init)(int*, char***) = nullptr;
    void (*gtk_main)() = nullptr;
    void (*gtk_main_quit)() = nullptr;

    // CSS & Style
    void* (*gtk_css_provider_new)() = nullptr;
    int (*gtk_css_provider_load_from_data)(void*, const char*, long, void**) = nullptr;
    void (*gtk_style_context_add_provider_for_screen)(void*, void*, unsigned int) = nullptr;
    void (*gtk_style_context_remove_provider_for_screen)(void*, void*) = nullptr;
    void* (*gtk_widget_get_style_context)(void*) = nullptr;
    void (*gtk_style_context_add_class)(void*, const char*) = nullptr;
    void (*gtk_style_context_remove_class)(void*, const char*) = nullptr;

    // Window & Containers
    void* (*gtk_window_new)(int) = nullptr;
    void (*gtk_window_set_title)(void*, const char*) = nullptr;
    void (*gtk_window_set_default_size)(void*, int, int) = nullptr;
    void (*gtk_window_set_resizable)(void*, int) = nullptr;
    void (*gtk_window_set_position)(void*, int) = nullptr;
    void (*gtk_window_set_icon)(void*, void*) = nullptr;
    void (*gtk_window_set_titlebar)(void*, void*) = nullptr;
    void* (*gtk_header_bar_new)() = nullptr;
    void (*gtk_header_bar_set_title)(void*, const char*) = nullptr;
    void (*gtk_header_bar_set_subtitle)(void*, const char*) = nullptr;
    void (*gtk_header_bar_set_show_close_button)(void*, int) = nullptr;
    void (*gtk_header_bar_set_decoration_layout)(void*, const char*) = nullptr;
    void (*gtk_header_bar_pack_start)(void*, void*) = nullptr;
    void (*gtk_header_bar_pack_end)(void*, void*) = nullptr;

    void (*gtk_container_add)(void*, void*) = nullptr;
    void (*gtk_container_remove)(void*, void*) = nullptr;
    void (*gtk_container_set_border_width)(void*, unsigned int) = nullptr;

    void* (*gtk_box_new)(int, int) = nullptr;
    void (*gtk_box_pack_start)(void*, void*, int, int, unsigned int) = nullptr;
    void (*gtk_box_pack_end)(void*, void*, int, int, unsigned int) = nullptr;

    void* (*gtk_scrolled_window_new)(void*, void*) = nullptr;
    void (*gtk_scrolled_window_set_policy)(void*, int, int) = nullptr;
    void (*gtk_scrolled_window_set_shadow_type)(void*, int) = nullptr;

    void* (*gtk_list_box_new)() = nullptr;
    void (*gtk_list_box_set_selection_mode)(void*, int) = nullptr;
    void (*gtk_list_box_insert)(void*, void*, int) = nullptr;
    void* (*gtk_list_box_get_row_at_index)(void*, int) = nullptr;

    void* (*gtk_separator_new)(int) = nullptr;
    void* (*gtk_frame_new)(const char*) = nullptr;
    void* (*gtk_notebook_new)() = nullptr;
    int (*gtk_notebook_append_page)(void*, void*, void*) = nullptr;

    void* (*gtk_stack_new)() = nullptr;
    void (*gtk_stack_add_titled)(void*, void*, const char*, const char*) = nullptr;
    void (*gtk_stack_set_transition_type)(void*, int) = nullptr;
    void (*gtk_stack_set_transition_duration)(void*, unsigned int) = nullptr;
    void (*gtk_stack_set_visible_child_name)(void*, const char*) = nullptr;
    void* (*gtk_stack_switcher_new)() = nullptr;
    void (*gtk_stack_switcher_set_stack)(void*, void*) = nullptr;

    void* (*gtk_spinner_new)() = nullptr;
    void (*gtk_spinner_start)(void*) = nullptr;
    void (*gtk_spinner_stop)(void*) = nullptr;

    void* (*gtk_combo_box_text_new)() = nullptr;
    void (*gtk_combo_box_text_append_text)(void*, const char*) = nullptr;
    int (*gtk_combo_box_get_active)(void*) = nullptr;
    void (*gtk_combo_box_set_active)(void*, int) = nullptr;

    // Widgets
    void* (*gtk_label_new)(const char*) = nullptr;
    void (*gtk_label_set_text)(void*, const char*) = nullptr;
    void (*gtk_label_set_markup)(void*, const char*) = nullptr;
    void (*gtk_label_set_line_wrap)(void*, int) = nullptr;
    void (*gtk_label_set_xalign)(void*, float) = nullptr;
    void (*gtk_label_set_ellipsize)(void*, int) = nullptr;

    void* (*gtk_image_new_from_icon_name)(const char*, int) = nullptr;
    void* (*gtk_image_new_from_pixbuf)(void*) = nullptr;

    void* (*gtk_button_new)() = nullptr;
    void* (*gtk_button_new_with_label)(const char*) = nullptr;
    void (*gtk_button_set_label)(void*, const char*) = nullptr;
    void (*gtk_button_set_image)(void*, void*) = nullptr;
    void (*gtk_button_set_always_show_image)(void*, int) = nullptr;

    void* (*gtk_check_button_new_with_label)(const char*) = nullptr;
    void* (*gtk_check_button_new)() = nullptr;
    int (*gtk_toggle_button_get_active)(void*) = nullptr;
    void (*gtk_toggle_button_set_active)(void*, int) = nullptr;

    void* (*gtk_progress_bar_new)() = nullptr;
    void (*gtk_progress_bar_set_fraction)(void*, double) = nullptr;
    void (*gtk_progress_bar_set_text)(void*, const char*) = nullptr;
    void (*gtk_progress_bar_set_show_text)(void*, int) = nullptr;

    void* (*gtk_text_view_new)() = nullptr;
    void* (*gtk_text_view_get_buffer)(void*) = nullptr;
    void (*gtk_text_view_set_editable)(void*, int) = nullptr;
    void (*gtk_text_view_set_cursor_visible)(void*, int) = nullptr;
    void (*gtk_text_view_set_wrap_mode)(void*, int) = nullptr;
    void (*gtk_text_view_set_left_margin)(void*, int) = nullptr;
    void (*gtk_text_view_set_right_margin)(void*, int) = nullptr;
    void (*gtk_text_view_set_top_margin)(void*, int) = nullptr;
    void (*gtk_text_view_set_bottom_margin)(void*, int) = nullptr;
    void (*gtk_text_view_scroll_to_mark)(void*, void*, double, int, double, double) = nullptr;

    void (*gtk_text_buffer_set_text)(void*, const char*, int) = nullptr;
    void (*gtk_text_buffer_get_start_iter)(void*, void*) = nullptr;
    void (*gtk_text_buffer_get_end_iter)(void*, void*) = nullptr;
    char* (*gtk_text_buffer_get_text)(void*, const void*, const void*, int) = nullptr;
    void (*gtk_text_buffer_insert)(void*, void*, const char*, int) = nullptr;
    void* (*gtk_text_buffer_create_mark)(void*, const char*, const void*, int) = nullptr;
    void* (*gtk_text_buffer_get_mark)(void*, const char*) = nullptr;

    // Dialogs
    void* (*gtk_message_dialog_new)(void*, int, int, int, const char*, ...) = nullptr;
    void (*gtk_message_dialog_format_secondary_text)(void*, const char*, ...) = nullptr;
    void* (*gtk_file_chooser_dialog_new)(const char*, void*, int, const char*, ...) = nullptr;
    void (*gtk_file_chooser_set_current_name)(void*, const char*) = nullptr;
    void (*gtk_file_chooser_set_do_overwrite_confirmation)(void*, int) = nullptr;
    char* (*gtk_file_chooser_get_filename)(void*) = nullptr;
    int (*gtk_dialog_run)(void*) = nullptr;

    // Widget props
    void (*gtk_widget_show_all)(void*) = nullptr;
    void (*gtk_widget_show)(void*) = nullptr;
    void (*gtk_widget_hide)(void*) = nullptr;
    void (*gtk_widget_destroy)(void*) = nullptr;
    void (*gtk_widget_set_sensitive)(void*, int) = nullptr;
    void (*gtk_widget_set_hexpand)(void*, int) = nullptr;
    void (*gtk_widget_set_vexpand)(void*, int) = nullptr;
    void (*gtk_widget_set_halign)(void*, int) = nullptr;
    void (*gtk_widget_set_valign)(void*, int) = nullptr;
    void (*gtk_widget_set_size_request)(void*, int, int) = nullptr;
    void (*gtk_widget_set_margin_start)(void*, int) = nullptr;
    void (*gtk_widget_set_margin_end)(void*, int) = nullptr;
    void (*gtk_widget_set_margin_top)(void*, int) = nullptr;
    void (*gtk_widget_set_margin_bottom)(void*, int) = nullptr;
    void (*gtk_widget_set_tooltip_text)(void*, const char*) = nullptr;

    template <typename Fn>
    void load_sym(void* lib, const char* name, Fn& out) {
        void* sym = dlsym(lib, name);
        if (!sym) {
            throw std::runtime_error(std::string("Missing GTK/GLib symbol: ") + name);
        }
        out = reinterpret_cast<Fn>(sym);
    }

    bool load(std::string& error_out) {
        lib_glib = dlopen("libglib-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
        lib_gobj = dlopen("libgobject-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
        lib_pixbuf = dlopen("libgdk_pixbuf-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
        lib_gdk = dlopen("libgdk-3.so.0", RTLD_LAZY | RTLD_GLOBAL);
        lib_gtk = dlopen("libgtk-3.so.0", RTLD_LAZY | RTLD_GLOBAL);

        if (!lib_glib || !lib_gobj || !lib_pixbuf || !lib_gdk || !lib_gtk) {
            error_out = "Không tìm thấy thư viện GTK3 runtime (libgtk-3.so.0).";
            if (const char* err = dlerror()) {
                error_out += std::string(" Chi tiết: ") + err;
            }
            return false;
        }

        try {
            load_sym(lib_gobj, "g_signal_connect_data", g_signal_connect_data);
            load_sym(lib_gobj, "g_object_unref", g_object_unref);
            load_sym(lib_glib, "g_idle_add", g_idle_add);
            load_sym(lib_glib, "g_free", g_free);

            load_sym(lib_gdk, "gdk_screen_get_default", gdk_screen_get_default);
            load_sym(lib_gdk, "gdk_display_get_default", gdk_display_get_default);
            load_sym(lib_gdk, "gdk_atom_intern", gdk_atom_intern);
            load_sym(lib_pixbuf, "gdk_pixbuf_new_from_file_at_scale", gdk_pixbuf_new_from_file_at_scale);
            load_sym(lib_gtk, "gtk_clipboard_get_for_display", gtk_clipboard_get_for_display);
            load_sym(lib_gtk, "gtk_clipboard_set_text", gtk_clipboard_set_text);

            load_sym(lib_gtk, "gtk_init", gtk_init);
            load_sym(lib_gtk, "gtk_main", gtk_main);
            load_sym(lib_gtk, "gtk_main_quit", gtk_main_quit);

            load_sym(lib_gtk, "gtk_css_provider_new", gtk_css_provider_new);
            load_sym(lib_gtk, "gtk_css_provider_load_from_data", gtk_css_provider_load_from_data);
            load_sym(lib_gtk, "gtk_style_context_add_provider_for_screen", gtk_style_context_add_provider_for_screen);
            load_sym(lib_gtk, "gtk_style_context_remove_provider_for_screen", gtk_style_context_remove_provider_for_screen);
            load_sym(lib_gtk, "gtk_widget_get_style_context", gtk_widget_get_style_context);
            load_sym(lib_gtk, "gtk_style_context_add_class", gtk_style_context_add_class);
            load_sym(lib_gtk, "gtk_style_context_remove_class", gtk_style_context_remove_class);

            load_sym(lib_gtk, "gtk_window_new", gtk_window_new);
            load_sym(lib_gtk, "gtk_window_set_title", gtk_window_set_title);
            load_sym(lib_gtk, "gtk_window_set_default_size", gtk_window_set_default_size);
            load_sym(lib_gtk, "gtk_window_set_resizable", gtk_window_set_resizable);
            load_sym(lib_gtk, "gtk_window_set_position", gtk_window_set_position);
            load_sym(lib_gtk, "gtk_window_set_icon", gtk_window_set_icon);
            load_sym(lib_gtk, "gtk_window_set_titlebar", gtk_window_set_titlebar);
            load_sym(lib_gtk, "gtk_header_bar_new", gtk_header_bar_new);
            load_sym(lib_gtk, "gtk_header_bar_set_title", gtk_header_bar_set_title);
            load_sym(lib_gtk, "gtk_header_bar_set_subtitle", gtk_header_bar_set_subtitle);
            load_sym(lib_gtk, "gtk_header_bar_set_show_close_button", gtk_header_bar_set_show_close_button);
            load_sym(lib_gtk, "gtk_header_bar_set_decoration_layout", gtk_header_bar_set_decoration_layout);
            load_sym(lib_gtk, "gtk_header_bar_pack_start", gtk_header_bar_pack_start);
            load_sym(lib_gtk, "gtk_header_bar_pack_end", gtk_header_bar_pack_end);

            load_sym(lib_gtk, "gtk_container_add", gtk_container_add);
            load_sym(lib_gtk, "gtk_container_remove", gtk_container_remove);
            load_sym(lib_gtk, "gtk_container_set_border_width", gtk_container_set_border_width);

            load_sym(lib_gtk, "gtk_box_new", gtk_box_new);
            load_sym(lib_gtk, "gtk_box_pack_start", gtk_box_pack_start);
            load_sym(lib_gtk, "gtk_box_pack_end", gtk_box_pack_end);

            load_sym(lib_gtk, "gtk_scrolled_window_new", gtk_scrolled_window_new);
            load_sym(lib_gtk, "gtk_scrolled_window_set_policy", gtk_scrolled_window_set_policy);
            load_sym(lib_gtk, "gtk_scrolled_window_set_shadow_type", gtk_scrolled_window_set_shadow_type);

            load_sym(lib_gtk, "gtk_list_box_new", gtk_list_box_new);
            load_sym(lib_gtk, "gtk_list_box_set_selection_mode", gtk_list_box_set_selection_mode);
            load_sym(lib_gtk, "gtk_list_box_insert", gtk_list_box_insert);
            load_sym(lib_gtk, "gtk_list_box_get_row_at_index", gtk_list_box_get_row_at_index);

            load_sym(lib_gtk, "gtk_separator_new", gtk_separator_new);
            load_sym(lib_gtk, "gtk_frame_new", gtk_frame_new);
            load_sym(lib_gtk, "gtk_notebook_new", gtk_notebook_new);
            load_sym(lib_gtk, "gtk_notebook_append_page", gtk_notebook_append_page);

            load_sym(lib_gtk, "gtk_stack_new", gtk_stack_new);
            load_sym(lib_gtk, "gtk_stack_add_titled", gtk_stack_add_titled);
            load_sym(lib_gtk, "gtk_stack_set_transition_type", gtk_stack_set_transition_type);
            load_sym(lib_gtk, "gtk_stack_set_transition_duration", gtk_stack_set_transition_duration);
            load_sym(lib_gtk, "gtk_stack_set_visible_child_name", gtk_stack_set_visible_child_name);
            load_sym(lib_gtk, "gtk_stack_switcher_new", gtk_stack_switcher_new);
            load_sym(lib_gtk, "gtk_stack_switcher_set_stack", gtk_stack_switcher_set_stack);

            load_sym(lib_gtk, "gtk_spinner_new", gtk_spinner_new);
            load_sym(lib_gtk, "gtk_spinner_start", gtk_spinner_start);
            load_sym(lib_gtk, "gtk_spinner_stop", gtk_spinner_stop);

            load_sym(lib_gtk, "gtk_combo_box_text_new", gtk_combo_box_text_new);
            load_sym(lib_gtk, "gtk_combo_box_text_append_text", gtk_combo_box_text_append_text);
            load_sym(lib_gtk, "gtk_combo_box_get_active", gtk_combo_box_get_active);
            load_sym(lib_gtk, "gtk_combo_box_set_active", gtk_combo_box_set_active);

            load_sym(lib_gtk, "gtk_label_new", gtk_label_new);
            load_sym(lib_gtk, "gtk_label_set_text", gtk_label_set_text);
            load_sym(lib_gtk, "gtk_label_set_markup", gtk_label_set_markup);
            load_sym(lib_gtk, "gtk_label_set_line_wrap", gtk_label_set_line_wrap);
            load_sym(lib_gtk, "gtk_label_set_xalign", gtk_label_set_xalign);
            load_sym(lib_gtk, "gtk_label_set_ellipsize", gtk_label_set_ellipsize);

            load_sym(lib_gtk, "gtk_image_new_from_icon_name", gtk_image_new_from_icon_name);
            load_sym(lib_gtk, "gtk_image_new_from_pixbuf", gtk_image_new_from_pixbuf);

            load_sym(lib_gtk, "gtk_button_new", gtk_button_new);
            load_sym(lib_gtk, "gtk_button_new_with_label", gtk_button_new_with_label);
            load_sym(lib_gtk, "gtk_button_set_label", gtk_button_set_label);
            load_sym(lib_gtk, "gtk_button_set_image", gtk_button_set_image);
            load_sym(lib_gtk, "gtk_button_set_always_show_image", gtk_button_set_always_show_image);

            load_sym(lib_gtk, "gtk_check_button_new_with_label", gtk_check_button_new_with_label);
            load_sym(lib_gtk, "gtk_check_button_new", gtk_check_button_new);
            load_sym(lib_gtk, "gtk_toggle_button_get_active", gtk_toggle_button_get_active);
            load_sym(lib_gtk, "gtk_toggle_button_set_active", gtk_toggle_button_set_active);

            load_sym(lib_gtk, "gtk_progress_bar_new", gtk_progress_bar_new);
            load_sym(lib_gtk, "gtk_progress_bar_set_fraction", gtk_progress_bar_set_fraction);
            load_sym(lib_gtk, "gtk_progress_bar_set_text", gtk_progress_bar_set_text);
            load_sym(lib_gtk, "gtk_progress_bar_set_show_text", gtk_progress_bar_set_show_text);

            load_sym(lib_gtk, "gtk_text_view_new", gtk_text_view_new);
            load_sym(lib_gtk, "gtk_text_view_get_buffer", gtk_text_view_get_buffer);
            load_sym(lib_gtk, "gtk_text_view_set_editable", gtk_text_view_set_editable);
            load_sym(lib_gtk, "gtk_text_view_set_cursor_visible", gtk_text_view_set_cursor_visible);
            load_sym(lib_gtk, "gtk_text_view_set_wrap_mode", gtk_text_view_set_wrap_mode);
            load_sym(lib_gtk, "gtk_text_view_set_left_margin", gtk_text_view_set_left_margin);
            load_sym(lib_gtk, "gtk_text_view_set_right_margin", gtk_text_view_set_right_margin);
            load_sym(lib_gtk, "gtk_text_view_set_top_margin", gtk_text_view_set_top_margin);
            load_sym(lib_gtk, "gtk_text_view_set_bottom_margin", gtk_text_view_set_bottom_margin);
            load_sym(lib_gtk, "gtk_text_view_scroll_to_mark", gtk_text_view_scroll_to_mark);

            load_sym(lib_gtk, "gtk_text_buffer_set_text", gtk_text_buffer_set_text);
            load_sym(lib_gtk, "gtk_text_buffer_get_start_iter", gtk_text_buffer_get_start_iter);
            load_sym(lib_gtk, "gtk_text_buffer_get_end_iter", gtk_text_buffer_get_end_iter);
            load_sym(lib_gtk, "gtk_text_buffer_get_text", gtk_text_buffer_get_text);
            load_sym(lib_gtk, "gtk_text_buffer_insert", gtk_text_buffer_insert);
            load_sym(lib_gtk, "gtk_text_buffer_create_mark", gtk_text_buffer_create_mark);
            load_sym(lib_gtk, "gtk_text_buffer_get_mark", gtk_text_buffer_get_mark);

            load_sym(lib_gtk, "gtk_message_dialog_new", gtk_message_dialog_new);
            load_sym(lib_gtk, "gtk_message_dialog_format_secondary_text", gtk_message_dialog_format_secondary_text);
            load_sym(lib_gtk, "gtk_file_chooser_dialog_new", gtk_file_chooser_dialog_new);
            load_sym(lib_gtk, "gtk_file_chooser_set_current_name", gtk_file_chooser_set_current_name);
            load_sym(lib_gtk, "gtk_file_chooser_set_do_overwrite_confirmation", gtk_file_chooser_set_do_overwrite_confirmation);
            load_sym(lib_gtk, "gtk_file_chooser_get_filename", gtk_file_chooser_get_filename);
            load_sym(lib_gtk, "gtk_dialog_run", gtk_dialog_run);

            load_sym(lib_gtk, "gtk_widget_show_all", gtk_widget_show_all);
            load_sym(lib_gtk, "gtk_widget_show", gtk_widget_show);
            load_sym(lib_gtk, "gtk_widget_hide", gtk_widget_hide);
            load_sym(lib_gtk, "gtk_widget_destroy", gtk_widget_destroy);
            load_sym(lib_gtk, "gtk_widget_set_sensitive", gtk_widget_set_sensitive);
            load_sym(lib_gtk, "gtk_widget_set_hexpand", gtk_widget_set_hexpand);
            load_sym(lib_gtk, "gtk_widget_set_vexpand", gtk_widget_set_vexpand);
            load_sym(lib_gtk, "gtk_widget_set_halign", gtk_widget_set_halign);
            load_sym(lib_gtk, "gtk_widget_set_valign", gtk_widget_set_valign);
            load_sym(lib_gtk, "gtk_widget_set_size_request", gtk_widget_set_size_request);
            load_sym(lib_gtk, "gtk_widget_set_margin_start", gtk_widget_set_margin_start);
            load_sym(lib_gtk, "gtk_widget_set_margin_end", gtk_widget_set_margin_end);
            load_sym(lib_gtk, "gtk_widget_set_margin_top", gtk_widget_set_margin_top);
            load_sym(lib_gtk, "gtk_widget_set_margin_bottom", gtk_widget_set_margin_bottom);
            load_sym(lib_gtk, "gtk_widget_set_tooltip_text", gtk_widget_set_tooltip_text);
        } catch (const std::exception& e) {
            error_out = e.what();
            return false;
        }
        return true;
    }

    void connect(void* instance, const char* signal, GCallback cb, void* data) const {
        g_signal_connect_data(instance, signal, cb, data, nullptr, 0);
    }

    void add_class(void* widget, const char* cls) const {
        gtk_style_context_add_class(gtk_widget_get_style_context(widget), cls);
    }

    void remove_class(void* widget, const char* cls) const {
        gtk_style_context_remove_class(gtk_widget_get_style_context(widget), cls);
    }
};

} // namespace gtkdyn
