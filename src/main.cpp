#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "engine-core/Engine.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/BootTracer.hpp"
#include "vm-manager/VmManager.hpp"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <filesystem>
#include <thread>
#include <atomic>
#include <vector>
#include <fstream>

namespace fs = std::filesystem;

// ===================================================================
// Constants
// ===================================================================
static constexpr const char* BLISSOS_KERNEL = "android-system/blissos_images/kernel";
static constexpr const char* BLISSOS_INITRD = "android-system/blissos_images/initrd.img";
static constexpr const char* BLISSOS_SYSTEM = "android-system/blissos_images/system.img";
static const char* BMP_DIR = "boot_frames";

// ===================================================================
// CRC32 (simplified, for frame change detection)
// ===================================================================
static uint32_t Crc32(const void* data, size_t size) {
    static const uint32_t table[256] = {
        0x00000000,0x77073096,0xEE0E612C,0x990951BA,0x076DC419,0x706AF48F,
        0xE963A535,0x9E6495A3,0x0EDB8832,0x79DCB8A4,0xE0D5E91E,0x97D2D988,
        0x09B64C2B,0x7EB17CBD,0xE7B82D07,0x90BF1D91,0x1DB71064,0x6AB020F2
    };
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < size; i++) {
        crc = (crc >> 8) ^ table[(crc ^ ((const uint8_t*)data)[i]) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
}

// ===================================================================
// Timeline events
// ===================================================================
static struct {
    uint64_t startTime = 0;       // QPC at VM start
    uint64_t firstVmexit = 0;
    uint64_t firstCpuid = 0;
    uint64_t firstMsr = 0;
    uint64_t firstSerial = 0;
    uint64_t firstFrame = 0;
    uint64_t lastFrame = 0;
    uint32_t frameCount = 0;
    uint32_t serialBytes = 0;
    uint32_t vmexits = 0;
    uint32_t sameCrcCount = 0;
    uint32_t lastCrc = 0;
    bool surfaceFlingerActive = false;
    bool frameSavedFirst = false;
    bool frameSavedSecond = false;
} g_timeline;

static uint64_t QpcMs() {
    LARGE_INTEGER freq, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return (uint64_t)(now.QuadPart * 1000LL / freq.QuadPart);
}

static uint64_t ElapsedMs() {
    if (g_timeline.startTime == 0) return 0;
    return QpcMs() - g_timeline.startTime;
}

// ===================================================================
// BMP writer
// ===================================================================
static void SaveBmp(const char* filename, const void* pixels,
                    uint32_t w, uint32_t h, uint32_t bpp) {
    struct BmpHeader {
        uint16_t bfType = 0x4D42;
        uint32_t bfSize;
        uint16_t bfReserved1 = 0;
        uint16_t bfReserved2 = 0;
        uint32_t bfOffBits = 54;
    };
    struct BmpInfo {
        uint32_t biSize = 40;
        int32_t biWidth;
        int32_t biHeight;
        uint16_t biPlanes = 1;
        uint16_t biBitCount;
        uint32_t biCompression = 0;
        uint32_t biSizeImage;
        int32_t biXPelsPerMeter = 2835;
        int32_t biYPelsPerMeter = 2835;
        uint32_t biClrUsed = 0;
        uint32_t biClrImportant = 0;
    };

    BmpHeader hdr;
    BmpInfo info;
    info.biWidth = (int32_t)w;
    info.biHeight = -(int32_t)h; // top-down
    info.biBitCount = (uint16_t)bpp;
    uint32_t rowSize = ((w * (bpp / 8) + 3) & ~3);
    info.biSizeImage = rowSize * h;
    hdr.bfSize = 54 + info.biSizeImage;

    std::ofstream f(filename, std::ios::binary);
    if (!f) return;
    f.write((const char*)&hdr, 14);
    f.write((const char*)&info, 40);

    // Write rows top-down (BMP expects BGRA, framebuffer is BGRA on little-endian)
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t* row = (const uint8_t*)pixels + y * w * (bpp / 8);
        f.write((const char*)row, w * (bpp / 8));
        // padding to 4-byte boundary
        for (uint32_t p = w * (bpp / 8); p < rowSize; p++)
            f.put(0);
    }
}

// ===================================================================
// Shared state
// ===================================================================
static struct {
    std::atomic<void*> framebufferVa{ nullptr };
    std::atomic<bool> vmRunning{ false };
    std::atomic<bool> exitRequested{ false };
    uint32_t fbWidth = 1920;
    uint32_t fbHeight = 1080;
    uint32_t fbBpp = 32;
    uint32_t fbSize = 0;
} g_shared;

// ===================================================================
// VM thread
// ===================================================================
static void VmThread(appex::Engine* engine) {
    g_timeline.startTime = QpcMs();

    appex::VmConfig config;
    config.cpuCount = 2;
    config.ramMB = 2048;
    config.kernelPath = BLISSOS_KERNEL;
    config.ramdiskPath = fs::exists(BLISSOS_INITRD) ? BLISSOS_INITRD : "";
    config.systemImagePath = fs::exists(BLISSOS_SYSTEM) ? BLISSOS_SYSTEM : "";

    printf("[VM] Creating VmManager...\n");
    appex::VmManager vm(engine->GetEventBus());

    if (!vm.Initialize(config)) { printf("[VM] FAIL: Initialize\n"); return; }
    if (!vm.CreateVm())       { printf("[VM] FAIL: CreateVm\n"); return; }

    auto& fb = vm.GetFramebufferInfo();
    g_shared.fbWidth = fb.WIDTH;
    g_shared.fbHeight = fb.HEIGHT;
    g_shared.fbBpp = fb.BPP;
    g_shared.fbSize = fb.SIZE;
    g_shared.framebufferVa.store(fb.hostVa);

    printf("[VM] Framebuffer: %dx%dx%d @ %p\n", fb.WIDTH, fb.HEIGHT, fb.BPP, fb.hostVa);
    printf("[VM] Booting...\n");
    printf("[VM] --- SERIAL OUTPUT ---\n");
    fflush(stdout);

    g_shared.vmRunning.store(true);
    if (!vm.Boot()) { printf("[VM] FAIL: Boot\n"); }
    g_shared.vmRunning.store(false);
}

// ===================================================================
// Framebuffer diagnostics
// ===================================================================
static void AnalyzeFrame(const void* fb, uint32_t w, uint32_t h, uint32_t bpp,
                          uint32_t& outCrc, uint32_t& outNonZero) {
    outCrc = Crc32(fb, (size_t)w * h * (bpp / 8));
    outNonZero = 0;
    const uint32_t* px = (const uint32_t*)fb;
    uint32_t count = w * h;
    for (uint32_t i = 0; i < count; i++) {
        if (px[i] != 0) outNonZero++;
    }
}

// ===================================================================
// Window procedure with diagnostics
// ===================================================================
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HBITMAP hBitmap = nullptr;
    static HDC hdcMem = nullptr;
    static BITMAPINFO bmi = {};
    static uint32_t lastCrc = 0;
    static uint32_t framesSinceChange = 0;
    static uint64_t lastFpsTime = 0;
    static uint32_t fpsFrames = 0;
    static float currentFps = 0;
    static std::vector<uint8_t> prevFrame;

    switch (msg) {
    case WM_CREATE: {
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = g_shared.fbWidth;
        bmi.bmiHeader.biHeight = -(int)g_shared.fbHeight;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        bmi.bmiHeader.biSizeImage = g_shared.fbSize;
        hdcMem = CreateCompatibleDC(nullptr);
        hBitmap = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, nullptr, nullptr, 0);
        if (hBitmap) SelectObject(hdcMem, hBitmap);
        prevFrame.resize(g_shared.fbSize, 0);
        SetTimer(hwnd, 1, 33, nullptr);
        fs::create_directories(BMP_DIR);
        break;
    }
    case WM_TIMER: {
        void* src = g_shared.framebufferVa.load();
        if (!src || !hBitmap) break;

        // Copy framebuffer
        BITMAP bmp;
        GetObject(hBitmap, sizeof(bmp), &bmp);
        memcpy(bmp.bmBits, src, g_shared.fbSize);

        // ---- FRAMEBUFFER DIAGNOSTICS ----
        g_timeline.frameCount++;
        fpsFrames++;

        uint32_t crc = 0, nonZero = 0;
        AnalyzeFrame(bmp.bmBits, g_shared.fbWidth, g_shared.fbHeight, g_shared.fbBpp, crc, nonZero);

        // FPS
        uint64_t now = QpcMs();
        if (lastFpsTime == 0) lastFpsTime = now;
        if (now - lastFpsTime >= 1000) {
            currentFps = (float)fpsFrames * 1000.0f / (float)(now - lastFpsTime);
            fpsFrames = 0;
            lastFpsTime = now;
        }

        // Detect CRC change
        if (crc != lastCrc) {
            framesSinceChange = 0;
            g_timeline.sameCrcCount = 0;

            if (lastCrc == 0 && crc != 0) {
                // First non-zero frame
                g_timeline.firstFrame = ElapsedMs();
                printf("[FRAMEBUFFER] FIRST NON-BLACK FRAME: CRC=0x%08X Pixels=%u/%u Time=%llums\n",
                       crc, nonZero, g_shared.fbWidth * g_shared.fbHeight,
                       (unsigned long long)g_timeline.firstFrame);

                if (!g_timeline.frameSavedFirst) {
                    char path[256];
                    snprintf(path, sizeof(path), "%s/boot_frame_0001.bmp", BMP_DIR);
                    SaveBmp(path, bmp.bmBits, g_shared.fbWidth, g_shared.fbHeight, g_shared.fbBpp);
                    printf("[FRAMEBUFFER] Saved: %s\n", path);
                    g_timeline.frameSavedFirst = true;
                }
            }

            // SurfaceFlinger heuristic: screen changing continuously
            if (nonZero > (g_shared.fbWidth * g_shared.fbHeight) / 10) { // >10% non-zero
                if (!g_timeline.surfaceFlingerActive) {
                    g_timeline.surfaceFlingerActive = true;
                    printf("[FRAMEBUFFER] SurfaceFlinger activity detected (%u%% non-zero pixels)\n",
                           nonZero * 100 / (g_shared.fbWidth * g_shared.fbHeight));
                }
            }

            lastCrc = crc;
            g_timeline.lastFrame = ElapsedMs();

        } else {
            framesSinceChange++;
            g_timeline.sameCrcCount = framesSinceChange;
        }

        // Log every 60 frames
        if (g_timeline.frameCount % 60 == 0) {
            printf("[FRAMEBUFFER] Frame #%u CRC=0x%08X NonZero=%u FPS=%.1f\n",
                   g_timeline.frameCount, crc, nonZero, currentFps);
        }

        // Log first frame info
        if (g_timeline.frameCount == 1) {
            printf("[FRAMEBUFFER] Frame #1 CRC=0x%08X NonZero=%u Size=%dx%dx%d\n",
                   crc, nonZero, g_shared.fbWidth, g_shared.fbHeight, g_shared.fbBpp);
            // Save even if black
            char path[256];
            snprintf(path, sizeof(path), "%s/boot_frame_0000.bmp", BMP_DIR);
            SaveBmp(path, bmp.bmBits, g_shared.fbWidth, g_shared.fbHeight, g_shared.fbBpp);
        }

        // Save second frame if different from first
        if (crc != lastCrc && g_timeline.frameSavedFirst && !g_timeline.frameSavedSecond) {
            char path[256];
            snprintf(path, sizeof(path), "%s/boot_frame_0002.bmp", BMP_DIR);
            SaveBmp(path, bmp.bmBits, g_shared.fbWidth, g_shared.fbHeight, g_shared.fbBpp);
            printf("[FRAMEBUFFER] Saved: %s\n", path);
            g_timeline.frameSavedSecond = true;
        }

        // Detect stall
        if (framesSinceChange >= 300 && g_timeline.frameCount > 300) {
            printf("[FRAMEBUFFER] STALLED: CRC=0x%08X unchanged for %u frames\n",
                   crc, framesSinceChange);
            framesSinceChange = 0; // prevent spam
        }

        // ---- DISPLAY ----
        HDC hdc = GetDC(hwnd);
        HDC srcDc = CreateCompatibleDC(hdc);
        HGDIOBJ old = SelectObject(srcDc, hBitmap);
        BitBlt(hdc, 0, 0, g_shared.fbWidth, g_shared.fbHeight, srcDc, 0, 0, SRCCOPY);
        SelectObject(srcDc, old);
        DeleteDC(srcDc);
        ReleaseDC(hwnd, hdc);

        // Check if VM exited
        if (!g_shared.vmRunning.load()) {
            PostQuitMessage(0);
        }
        break;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        if (hBitmap) DeleteObject(hBitmap);
        if (hdcMem) DeleteDC(hdcMem);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ===================================================================
// Boot summary
// ===================================================================
static void PrintSummary() {
    printf("\n");
    printf("================================================================\n");
    printf("                     BOOT SUMMARY\n");
    printf("================================================================\n");
    printf("  VM Start:           %llu ms\n", (unsigned long long)g_timeline.startTime);
    printf("  First serial:       %s\n", g_timeline.firstSerial ? "YES" : "NO");
    printf("  First frame:        %s", g_timeline.firstFrame ? "YES" : "NO");
    if (g_timeline.firstFrame) {
        printf(" @ %llu ms", (unsigned long long)g_timeline.firstFrame);
    }
    printf("\n");
    printf("  Framebuffer active: %s\n", g_timeline.frameCount > 0 ? "YES" : "NO");
    printf("  Total frames:       %u\n", g_timeline.frameCount);
    printf("  SurfaceFlinger:     %s\n", g_timeline.surfaceFlingerActive ? "DETECTED" : "NOT DETECTED");
    printf("  Boot completed:     %s", g_shared.vmRunning.load() ? "RUNNING" : "STOPPED");
    if (g_timeline.firstFrame) {
        printf(" (visual output confirmed)");
    }
    printf("\n");
    printf("================================================================\n");

    if (!g_timeline.firstFrame && g_timeline.frameCount > 100) {
        printf("[DIAG] Framebuffer active but all frames black.\n");
        printf("[DIAG] Possible causes:\n");
        printf("[DIAG] 1. simplefb driver not loaded in kernel\n");
        printf("[DIAG] 2. screen_info not read correctly\n");
        printf("[DIAG] 3. SurfaceFlinger not started\n");
    }
    if (!g_timeline.firstSerial && g_timeline.frameCount > 0) {
        printf("[DIAG] No serial output detected.\n");
        printf("[DIAG] Check: console=ttyS0 in cmdline, UART handler active\n");
    }
}

// ===================================================================
// Entry point
// ===================================================================
int main() {
    printf("APPEXPlayer v0.1.0 - BOOTFAST VISUAL (DIAG MODE)\n");
    printf("========================================\n\n");

    if (!fs::exists(BLISSOS_KERNEL)) {
        printf("[SETUP] Run extract_blissos.ps1 first.\n");
        return 1;
    }

    appex::Engine engine;
    if (!engine.Initialize()) {
        printf("[FAIL] Engine::Initialize()\n");
        return 1;
    }
    printf("[OK] Engine initialized\n\n");

    printf("[MAIN] Starting VM thread...\n");
    std::thread vmThread(VmThread, &engine);

    // Wait for framebuffer
    for (int i = 0; i < 200 && !g_shared.framebufferVa.load(); i++) {
        Sleep(100);
    }

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"APPEXPlayer";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    RECT rect = {0, 0, (LONG)g_shared.fbWidth, (LONG)g_shared.fbHeight};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExW(0, L"APPEXPlayer",
        L"APPEXPlayer - Android Boot (DIAG)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!hwnd) {
        printf("[FAIL] Window creation failed\n");
        g_shared.exitRequested.store(true);
        vmThread.join();
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    printf("[OK] Window opened: %dx%d\n\n", g_shared.fbWidth, g_shared.fbHeight);

    // Message loop
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    PrintSummary();

    // Dump boot trace
    {
        appex::BootTracer::Instance().DumpAll(stdout);
        FILE* tf = fopen("boot_trace.log", "w");
        if (tf) { appex::BootTracer::Instance().DumpAll(tf); fclose(tf); }
    }

    g_shared.exitRequested.store(true);
    vmThread.join();
    return 0;
}
