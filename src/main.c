#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <string.h>

PSP_MODULE_INFO("VK Video PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define COLOR_BG     0xFF17243A
#define COLOR_WHITE  0xFFFFFFFF
#define COLOR_CYAN   0xFFFFD36B
#define COLOR_MUTED  0xFFB7C4D8

static volatile int running = 1;

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    if (cbid >= 0) sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("Callback Thread", callback_thread,
                                     0x11, 0xFA0, THREAD_ATTR_USER, NULL);
    if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
}

static void draw_screen(int selected) {
    pspDebugScreenClear();
    pspDebugScreenSetTextColor(COLOR_CYAN);
    pspDebugScreenPrintf("\n  VK VIDEO  /  PSP\n");
    pspDebugScreenSetTextColor(COLOR_MUTED);
    pspDebugScreenPrintf("  Public videos - no account login\n\n");

    pspDebugScreenSetTextColor(COLOR_WHITE);
    pspDebugScreenPrintf("  %s  Open public VK link\n", selected == 0 ? ">" : " ");
    pspDebugScreenPrintf("  %s  About this build\n", selected == 1 ? ">" : " ");
    pspDebugScreenPrintf("\n");
    pspDebugScreenSetTextColor(COLOR_MUTED);
    pspDebugScreenPrintf("  UP/DOWN  Select    CROSS  Open\n");
    pspDebugScreenPrintf("  START    Exit\n\n");
    pspDebugScreenSetTextColor(COLOR_CYAN);
    pspDebugScreenPrintf("  STATUS: interface prototype\n");
    pspDebugScreenSetTextColor(COLOR_MUTED);
    pspDebugScreenPrintf("  VK link resolving and playback are\n");
    pspDebugScreenPrintf("  not implemented in this build.\n");
}

int main(void) {
    SceCtrlData pad;
    int selected = 0;
    int previous = 0;

    setup_callbacks();
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    draw_screen(selected);
    while (running) {
        sceCtrlReadBufferPositive(&pad, 1);
        if ((pad.Buttons & PSP_CTRL_UP) && !(previous & PSP_CTRL_UP)) {
            selected = (selected + 1) % 2;
            draw_screen(selected);
        }
        if ((pad.Buttons & PSP_CTRL_DOWN) && !(previous & PSP_CTRL_DOWN)) {
            selected = (selected + 1) % 2;
            draw_screen(selected);
        }
        if ((pad.Buttons & PSP_CTRL_CROSS) && !(previous & PSP_CTRL_CROSS)) {
            pspDebugScreenClear();
            pspDebugScreenSetTextColor(COLOR_CYAN);
            pspDebugScreenPrintf("\n  VK VIDEO  /  PSP\n\n");
            pspDebugScreenSetTextColor(COLOR_WHITE);
            if (selected == 0) {
                pspDebugScreenPrintf("  Public VK link support is planned.\n");
                pspDebugScreenPrintf("  A relay is required for modern VK\n");
                pspDebugScreenPrintf("  HTTPS and media stream compatibility.\n");
            } else {
                pspDebugScreenPrintf("  VK Video PSP - prototype 0.1\n");
                pspDebugScreenPrintf("  No VK credentials are requested.\n");
            }
            pspDebugScreenSetTextColor(COLOR_MUTED);
            pspDebugScreenPrintf("\n  Press CIRCLE to return.\n");
            while (running) {
                sceCtrlReadBufferPositive(&pad, 1);
                if (pad.Buttons & PSP_CTRL_CIRCLE) break;
                if (pad.Buttons & PSP_CTRL_START) { running = 0; break; }
                sceDisplayWaitVblankStart();
            }
            draw_screen(selected);
        }
        if (pad.Buttons & PSP_CTRL_START) running = 0;
        previous = pad.Buttons;
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
