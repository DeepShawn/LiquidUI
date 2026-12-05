#include "liquidui.h"

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <chrono>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

namespace {

struct State {
    std::unique_ptr<LiquidUI, decltype(&liquidui_destroy)> model{liquidui_create(), liquidui_destroy};
    HWND editor = nullptr;
    WNDPROC editProcedure = nullptr;
    bool updating = false;
};

std::wstring wide(std::string_view str) {
    if (str.empty()) return {};
    std::wstring result(MultiByteToWideChar(CP_UTF8, 0, str.data(), int(str.size()), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), int(str.size()), result.data(), int(result.size()));
    return result;
}

std::string utf8(std::wstring_view str) {
    if (str.empty()) return {};
    std::string result(WideCharToMultiByte(CP_UTF8, 0, str.data(), int(str.size()), nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, str.data(), int(str.size()), result.data(), int(result.size()), nullptr, nullptr);
    return result;
}

float scale(HWND window) { return GetDpiForWindow(window) / 96.f; }

void settings(HWND window, State& state) {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    BOOL dark = light == 0;
    // Windows 11 uses this preference for the native title bar.
    DwmSetWindowAttribute(window, 20, &dark, sizeof(dark));
    liquidui_theme(state.model.get(), dark);
    BOOL animation = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animation, 0);
    liquidui_reduce_motion(state.model.get(), !animation);
    InvalidateRect(window, nullptr, FALSE);
}

void syncInput(HWND window, State& state) {
    LiquidUIField field{};
    state.updating = true;
    if (liquidui_field(state.model.get(), &field)) {
        const auto value = wide(field.text);
        const int len = GetWindowTextLengthW(state.editor);
        std::wstring existing(len + 1, L'\0');
        GetWindowTextW(state.editor, existing.data(), len + 1);
        existing.resize(len);
        if (existing != value) {
            SetWindowTextW(state.editor, value.c_str());
            SendMessageW(state.editor, EM_SETSEL, value.size(), value.size());
        }
        SetFocus(state.editor);
    } else if (GetFocus() == state.editor) {
        SetFocus(window);
    }
    state.updating = false;
}

void update(HWND window, State& state) {
    syncInput(window, state);
    if (const auto* copied = liquidui_take_copy(state.model.get()); copied && OpenClipboard(window)) {
        const auto value = wide(copied);
        const auto bytes = (value.size() + 1) * sizeof(wchar_t);
        if (auto memory = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
            if (auto* dest = GlobalLock(memory)) {
                memcpy(dest, value.c_str(), bytes);
                GlobalUnlock(memory);
                EmptyClipboard();
                if (!SetClipboardData(CF_UNICODETEXT, memory)) GlobalFree(memory);
            } else GlobalFree(memory);
        }
        CloseClipboard();
    }
    if (const auto* url = liquidui_take_url(state.model.get())) {
        ShellExecuteW(window, L"open", wide(url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    InvalidateRect(window, nullptr, FALSE);
}

bool key(HWND window, State& state, WPARAM code) {
    LiquidUIKey mapped;
    switch (code) {
        case VK_TAB: mapped = LUI_TAB; break;
        case VK_ESCAPE: mapped = LUI_ESCAPE; break;
        case VK_RETURN: mapped = LUI_ENTER; break;
        case VK_LEFT: mapped = LUI_LEFT; break;
        case VK_RIGHT: mapped = LUI_RIGHT; break;
        case VK_UP: mapped = LUI_UP_ARROW; break;
        case VK_DOWN: mapped = LUI_DOWN_ARROW; break;
        case VK_HOME: mapped = LUI_HOME; break;
        case VK_END: mapped = LUI_END; break;
        case VK_SPACE: mapped = LUI_SPACE; break;
        case VK_OEM_2: mapped = LUI_SLASH; break;
        case VK_BROWSER_BACK: mapped = LUI_BACK; break;
        default: return false;
    }
    const unsigned modifiers = ((GetKeyState(VK_CONTROL) < 0) ? LUI_COMMAND : 0) |
                               ((GetKeyState(VK_SHIFT) < 0) ? LUI_SHIFT : 0);
    if (!liquidui_key(state.model.get(), mapped, modifiers)) return false;
    update(window, state);
    return true;
}

LRESULT CALLBACK editWindow(HWND editor, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* parent = GetParent(editor);
    auto* state = reinterpret_cast<State*>(GetWindowLongPtrW(parent, GWLP_USERDATA));
    if (message == WM_KEYDOWN && key(parent, *state, wParam)) return 0;
    return CallWindowProcW(state->editProcedure, editor, message, wParam, lParam);
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<State*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        state = static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    }
    if (!state) return DefWindowProcW(window, message, wParam, lParam);

    switch (message) {
        case WM_CREATE:
            // The OS edit control handles keyboard layouts and IME while the canvas renders the field.
            state->editor = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                            -2, -2, 1, 1, window, nullptr, nullptr, nullptr);
            state->editProcedure = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(state->editor, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(editWindow)));
            SetTimer(window, 1, 16, nullptr);
            settings(window, *state);
            return 0;
        case WM_COMMAND:
            if (reinterpret_cast<HWND>(lParam) == state->editor && HIWORD(wParam) == EN_CHANGE && !state->updating) {
                const int len = GetWindowTextLengthW(state->editor);
                std::wstring value(len + 1, L'\0');
                GetWindowTextW(state->editor, value.data(), len + 1);
                value.resize(len);
                liquidui_text(state->model.get(), utf8(value).c_str());
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            break;
        case WM_ERASEBKGND: return 1;
        case WM_TIMER:
            if (liquidui_needs_frame(state->model.get())) InvalidateRect(window, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            RECT client{};
            GetClientRect(window, &client);
            PAINTSTRUCT details{};
            HDC dc = BeginPaint(window, &details);
            const int width = client.right, height = client.bottom;
            if (width > 0 && height > 0) {
                const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
                const auto* frame = liquidui_draw(state->model.get(), width, height, scale(window), seconds);
                BITMAPINFO info{};
                info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                info.bmiHeader.biWidth = width;
                info.bmiHeader.biHeight = -height;
                info.bmiHeader.biPlanes = 1;
                info.bmiHeader.biBitCount = 32;
                info.bmiHeader.biCompression = BI_RGB;
                SetDIBitsToDevice(dc, 0, 0, width, height, 0, 0, 0, height, frame, &info, DIB_RGB_COLORS);
            }
            EndPaint(window, &details);
            return 0;
        }
        case WM_SETTINGCHANGE: settings(window, *state); return 0;
        case WM_SIZE: InvalidateRect(window, nullptr, FALSE); return 0;
        case WM_DPICHANGED: {
            const auto* box = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(window, nullptr, box->left, box->top, box->right - box->left, box->bottom - box->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* limits = reinterpret_cast<MINMAXINFO*>(lParam);
            limits->ptMinTrackSize = {LONG(370 * scale(window)), LONG(450 * scale(window))};
            return 0;
        }
        case WM_KEYDOWN: if (key(window, *state, wParam)) return 0; break;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_MOUSEMOVE: {
            if (message == WM_MOUSEMOVE && !(wParam & MK_LBUTTON)) break;
            if (message == WM_LBUTTONDOWN) SetCapture(window);
            if (message == WM_LBUTTONUP) ReleaseCapture();
            liquidui_pointer(state->model.get(), message == WM_MOUSEMOVE ? LUI_MOVE : message == WM_LBUTTONDOWN ? LUI_DOWN : LUI_UP,
                             GET_X_LPARAM(lParam) / scale(window), GET_Y_LPARAM(lParam) / scale(window), 0);
            update(window, *state);
            return 0;
        }
        case WM_RBUTTONUP:
            liquidui_pointer(state->model.get(), LUI_CONTEXT, GET_X_LPARAM(lParam) / scale(window), GET_Y_LPARAM(lParam) / scale(window), 0);
            update(window, *state);
            return 0;
        case WM_MOUSEWHEEL: {
            POINT at{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(window, &at);
            liquidui_scroll(state->model.get(), at.x / scale(window), at.y / scale(window), -GET_WHEEL_DELTA_WPARAM(wParam) * .6f);
            update(window, *state);
            return 0;
        }
        case WM_DESTROY: KillTimer(window, 1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW type{};
    type.cbSize = sizeof(type);
    type.lpfnWndProc = windowProc;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    type.lpszClassName = L"NativeLiquidUI";
    if (!RegisterClassExW(&type)) return 1;
    State state;
    auto window = CreateWindowExW(0, type.lpszClassName, L"LiquidUI", WS_OVERLAPPEDWINDOW,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 1200, 840, nullptr, nullptr, instance, &state);
    if (!window) return 1;
    ShowWindow(window, show);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
