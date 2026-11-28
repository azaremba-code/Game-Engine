#pragma once

#include <windows.h>
#include <cstdint>
#include <vector>
#include <cassert>

class Window {
public:
    Window(const std::vector<std::uint32_t>& pixels, int width, int height) :
        pixels_ {pixels},
        width_ {width},
        height_ {height},
        bitmap_info_ {getConfiguredBitmapInfo(width, height)},
        window_class_ {getRegisteredWindowClass()},
        window_handle_ {createWindowAndGetHandle(window_class_, width, height)}
    {
        assert(window_handle_);
        ShowWindow(window_handle_, SW_SHOW);
    }

    void setPixels(const std::vector<std::uint32_t>& pixels) {
        pixels_ = pixels;
        InvalidateRect(window_handle_, nullptr, FALSE);
    }
    
private:
    std::vector<std::uint32_t> pixels_ {};
    int width_ {};
    int height_ {};
    BITMAPINFO bitmap_info_ {};
    WNDCLASS window_class_ {};
    HWND window_handle_ {};

    static WNDCLASS getRegisteredWindowClass() {
        WNDCLASS window_class {
            .style {},
            .lpfnWndProc {WindowProc},
            .cbClsExtra {},
            .cbWndExtra {},
            .hInstance {GetModuleHandle(nullptr)},
            .hIcon {},
            .hCursor {},
            .hbrBackground {},
            .lpszMenuName {},
            .lpszClassName {L"MyWindowClass"}
        };
        RegisterClass(&window_class);
        return window_class;
    }

    HWND createWindowAndGetHandle(WNDCLASS registered_window_class, int width, int height) {
        auto information_to_send_to_window {this};
        return CreateWindowEx(
            0,
            registered_window_class.lpszClassName,
            L"My Software Renderer",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            width, height,
            nullptr, nullptr,
            registered_window_class.hInstance, information_to_send_to_window
        );
    }

    void drawPixels(HDC hdc) {
        StretchDIBits(
            hdc,
            0, 0, width_, height_,       // Destination rectangle
            0, 0, width_, height_,       // Source rectangle
            pixels_.data(),
            &bitmap_info_,
            DIB_RGB_COLORS,
            SRCCOPY
        );
    }

    LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_PAINT: 
            {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);

                drawPixels(hdc);

                EndPaint(hwnd, &ps);
                return 0;
            }

            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
        }

        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        Window* window {nullptr};

        if (msg == WM_NCCREATE) {
            CREATESTRUCT* cs {reinterpret_cast<CREATESTRUCT*>(lParam)};
            window = static_cast<Window*>(cs->lpCreateParams);

            SetWindowLongPtr(
                hwnd,
                GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(window)
            );
        } else {
            window = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        }

        if (window) {
            return window->handleMessage(hwnd, msg, wParam, lParam);
        }

        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    static BITMAPINFO getConfiguredBitmapInfo(int width, int height) {
        BITMAPINFO bitmap_info {};

        bitmap_info.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bitmap_info.bmiHeader.biWidth       = width;
        bitmap_info.bmiHeader.biHeight      = -height; // Top-down
        bitmap_info.bmiHeader.biPlanes      = 1;
        bitmap_info.bmiHeader.biBitCount    = 32;
        bitmap_info.bmiHeader.biCompression = BI_RGB;

        return bitmap_info;
    }
};

