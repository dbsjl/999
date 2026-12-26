#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>

PSP_MODULE_INFO("VK Video PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("Callback Thread", callback_thread,
                                     0x11, 0xFA0, THREAD_ATTR_USER, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

int main(void) {
    SceCtrlData pad;
    setup_callbacks();
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("       VK VIDEO PSP\n");
    pspDebugScreenPrintf("  Public video prototype\n\n");
    pspDebugScreenPrintf("  No VK login required.\n\n");
    pspDebugScreenPrintf("  STATUS: starter build\n");
    pspDebugScreenPrintf("  Online VK playback is not\n");
    pspDebugScreenPrintf("  implemented yet.\n\n");
    pspDebugScreenPrintf("  Next: public-link resolver +\n");
    pspDebugScreenPrintf("  PSP-compatible MP4 playback.\n\n");
    pspDebugScreenPrintf("  START - Exit\n");

    for (;;) {
        sceCtrlReadBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
