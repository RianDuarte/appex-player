// APPEXPlayer - Raw Input Proof of Concept
// Demonstrates Windows Raw Input API for high-frequency mouse capture.
// Shows polling rate, coordinates, and timing for each mouse event.
//
// Build: cl /EHsc RawInputPoc.cpp /link user32.lib
// Run:   RawInputPoc.exe

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <windowsx.h>
#include <hidusage.h>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>

// ============================================================
// Window class name
// ============================================================
static const char* WINDOW_CLASS = "RawInputPocWindow";
static const char* WINDOW_TITLE = "APPEXPlayer - Raw Input PoC (Press ESC to exit)";

// ============================================================
// Timing
// ============================================================
using Clock = std::chrono::high_resolution_clock;
static auto g_startTime = Clock::now();
static uint64_t g_eventCount = 0;
static uint64_t g_lastTimestamp = 0;
static double g_minDelta = 1000.0;
static double g_maxDelta = 0.0;
static double g_pollingRate = 0.0;

// ============================================================
// Register for Raw Input
// ============================================================
bool RegisterRawInput(HWND hwnd) {
    RAWINPUTDEVICE rid[2] = {};

    // Mouse
    rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
    rid[0].dwFlags = RIDEV_INPUTSINK;  // Capture even when not foreground
    rid[0].hwndTarget = hwnd;

    // Keyboard
    rid[1].usUsagePage = HID_USAGE_PAGE_GENERIC;
    rid[1].usUsage = HID_USAGE_GENERIC_KEYBOARD;
    rid[1].dwFlags = RIDEV_INPUTSINK;
    rid[1].hwndTarget = hwnd;

    if (!RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE))) {
        printf("[ERROR] RegisterRawInputDevices failed: %lu\n", GetLastError());
        return false;
    }

    printf("[OK] Raw Input registered (mouse + keyboard)\n");
    printf("     Using RIDEV_INPUTSINK for background capture\n");
    return true;
}

// ============================================================
// Handle Raw Input mouse data
// ============================================================
void HandleRawMouse(HRAWINPUT hRawInput) {
    RAWINPUT raw = { 0 };
    UINT size = sizeof(raw);
    UINT copied = GetRawInputData(hRawInput, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));

    if (copied == 0 || copied == (UINT)-1) return;
    if (raw.header.dwType != RIM_TYPEMOUSE) return;

    auto now = Clock::now();
    auto elapsed = std::chrono::duration<double, std::milli>(now - g_startTime).count();
    auto timestamp_us = std::chrono::duration<double, std::micro>(
        now.time_since_epoch()).count();

    auto& mouse = raw.data.mouse;
    g_eventCount++;

    // Calculate inter-event timing
    if (g_lastTimestamp > 0) {
        double delta = elapsed - g_lastTimestamp;
        if (delta > 0 && delta < 100) {  // Sanity check
            if (delta < g_minDelta) g_minDelta = delta;
            if (delta > g_maxDelta) g_maxDelta = delta;
            g_pollingRate = 1000.0 / delta;
        }
    }
    g_lastTimestamp = (uint64_t)(elapsed * 1000);

    // Only print every 100 events to avoid console spam
    if (g_eventCount % 100 == 1) {
        printf("\r  Events: %llu | Polling: %.0f Hz | Delta: %.2fms (min %.2f, max %.2f) | "
               "Flags: 0x%04X | Buttons: %04X | X: %+4d  Y: %+4d  Wheel: %+4d   ",
               g_eventCount, g_pollingRate, elapsed - (double)g_lastTimestamp / 1000.0,
               g_minDelta, g_maxDelta,
               mouse.usFlags, mouse.ulButtons,
               mouse.lLastX, mouse.lLastY, mouse.usButtonFlags);
    }
}

// ============================================================
// Window Procedure
// ============================================================
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INPUT: {
            HandleRawMouse((HRAWINPUT)lParam);
            return 0;
        }

        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE) {
                PostQuitMessage(0);
                return 0;
            }
            break;
        }

        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ============================================================
// Main
// ============================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // Enable console
    AllocConsole();
    FILE* fDummy;
    freopen_s(&fDummy, "CONOUT$", "w", stdout);
    freopen_s(&fDummy, "CONOUT$", "w", stderr);

    printf("========================================\n");
    printf(" APPEXPlayer - Raw Input PoC\n");
    printf("========================================\n\n");
    printf("Move your mouse to see Raw Input events.\n");
    printf("Press ESC to exit.\n\n");

    // Register window class
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = WINDOW_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassA(&wc)) {
        printf("[ERROR] RegisterClass failed: %lu\n", GetLastError());
        return 1;
    }

    // Create window (hidden, we just need it for the message pump)
    HWND hwnd = CreateWindowExA(
        0, WINDOW_CLASS, WINDOW_TITLE,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 400,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) {
        printf("[ERROR] CreateWindow failed: %lu\n", GetLastError());
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Register Raw Input
    if (!RegisterRawInput(hwnd)) {
        return 1;
    }

    // Get actual mouse device info
    UINT deviceCount = 0;
    GetRawInputDeviceList(nullptr, &deviceCount, sizeof(RAWINPUTDEVICELIST));
    if (deviceCount > 0) {
        std::vector<RAWINPUTDEVICELIST> devices(deviceCount);
        GetRawInputDeviceList(devices.data(), &deviceCount, sizeof(RAWINPUTDEVICELIST));

        printf("\nRaw Input devices found: %u\n", deviceCount);
        for (UINT i = 0; i < deviceCount; i++) {
            char deviceName[256] = {};
            UINT nameSize = sizeof(deviceName);
            GetRawInputDeviceInfoA(devices[i].hDevice, RIDI_DEVICENAME,
                                   deviceName, &nameSize);

            RID_DEVICE_INFO info = { .cbSize = sizeof(RID_DEVICE_INFO) };
            UINT infoSize = sizeof(info);
            GetRawInputDeviceInfoA(devices[i].hDevice, RIDI_DEVICEINFO,
                                   &info, &infoSize);

            const char* typeStr = "Unknown";
            if (info.dwType == RIM_TYPEMOUSE) {
                typeStr = "MOUSE";
                printf("  [%u] %s: %s (ID=%lu, Buttons=%lu, SampleRate=%lu)\n",
                       i, typeStr, deviceName,
                       info.mouse.dwId, info.mouse.dwNumberOfButtons,
                       info.mouse.dwSampleRate);
            } else if (info.dwType == RIM_TYPEKEYBOARD) {
                typeStr = "KEYBOARD";
                printf("  [%u] %s: %s (Mode=%lu, FnKeys=%lu)\n",
                       i, typeStr, deviceName,
                       info.keyboard.dwKeyboardMode, info.keyboard.dwNumberOfFunctionKeys);
            } else if (info.dwType == RIM_TYPEHID) {
                typeStr = "HID";
                printf("  [%u] %s: %s (Usage=0x%X, Page=0x%X)\n",
                       i, typeStr, deviceName,
                       info.hid.usUsage, info.hid.usUsagePage);
            }
        }
    }

    printf("\n--- Raw Input capture started ---\n");
    g_startTime = Clock::now();

    // Message pump
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Final summary
    auto totalTime = std::chrono::duration<double>(Clock::now() - g_startTime).count();
    printf("\n\n========================================\n");
    printf(" RESULTS\n");
    printf("========================================\n");
    printf("  Total events:  %llu\n", g_eventCount);
    printf("  Duration:      %.2fs\n", totalTime);
    printf("  Avg rate:      %.0f Hz\n", g_eventCount / totalTime);
    printf("  Min delta:     %.3f ms (%.0f Hz)\n", g_minDelta, 1000.0 / g_minDelta);
    printf("  Max delta:     %.3f ms (%.0f Hz)\n", g_maxDelta, 1000.0 / g_maxDelta);
    printf("========================================\n");
    printf("Raw Input PoC completed successfully!\n");

    FreeConsole();
    return 0;
}
