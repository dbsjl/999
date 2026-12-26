#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <psphttp.h>
#include <psputility.h>
#include <psputility_netconf.h>
#include <psputility_osk.h>
#include <psputility_netmodules.h>
#include <pspsdk.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "config.h"

PSP_MODULE_INFO("VK Video PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define OUT_FILE "ms0:/VIDEO/VKVIDEO.MP4"
#define TEMP_FILE "ms0:/VIDEO/VKVIDEO.TMP"
#define MAX_URL 512
#define MAX_DOWNLOAD (512ULL * 1024ULL * 1024ULL)
#define HTTP_BUFFER 16384

static volatile int running = 1;
static char status_line[96] = "Ready";
static char vk_url[MAX_URL] = "";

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
    SceUID thid = sceKernelCreateThread("Callback Thread", callback_thread,
                                        0x11, 0xFA0, THREAD_ATTR_USER, NULL);
    if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
}

static void draw_screen(int selected) {
    pspDebugScreenClear();
    pspDebugScreenSetTextColor(0xFFFFD36B);
    pspDebugScreenPrintf("\n  VK VIDEO  /  PSP\n");
    pspDebugScreenSetTextColor(0xFFB7C4D8);
    pspDebugScreenPrintf("  Public videos only - no VK login\n\n");
    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenPrintf("  %s  Enter public VK video link\n", selected == 0 ? ">" : " ");
    pspDebugScreenPrintf("  %s  Download saved video again\n", selected == 1 ? ">" : " ");
    pspDebugScreenPrintf("\n  Last link: %.38s\n", vk_url[0] ? vk_url : "(not set)");
    pspDebugScreenSetTextColor(0xFFB7C4D8);
    pspDebugScreenPrintf("\n  UP/DOWN Select  X Confirm  START Exit\n");
    pspDebugScreenPrintf("  Video destination: ms0:/VIDEO/VKVIDEO.MP4\n\n");
    pspDebugScreenSetTextColor(0xFFFFD36B);
    pspDebugScreenPrintf("  %s\n", status_line);
}

static void set_status(const char *s) {
    strncpy(status_line, s, sizeof(status_line) - 1);
    status_line[sizeof(status_line) - 1] = 0;
}

static int run_netconf(void) {
    pspUtilityNetconfData data;
    struct pspUtilityNetconfAdhoc adhoc;
    int finished = 0;
    memset(&data, 0, sizeof(data));
    memset(&adhoc, 0, sizeof(adhoc));
    data.base.size = sizeof(data);
    data.base.language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
    data.base.buttonSwap = PSP_UTILITY_ACCEPT_CROSS;
    data.base.graphicsThread = 17;
    data.base.accessThread = 19;
    data.base.fontThread = 18;
    data.base.soundThread = 16;
    data.action = PSP_NETCONF_ACTION_CONNECTAP;
    data.adhocparam = &adhoc;

    if (sceUtilityNetconfInitStart(&data) < 0) return -1;
    while (running && !finished) {
        int state = sceUtilityNetconfGetStatus();
        if (state == PSP_UTILITY_DIALOG_VISIBLE) sceUtilityNetconfUpdate(1);
        else if (state == PSP_UTILITY_DIALOG_QUIT) sceUtilityNetconfShutdownStart();
        else if (state == PSP_UTILITY_DIALOG_FINISHED) finished = 1;
        sceDisplayWaitVblankStart();
    }
    return finished ? 0 : -1;
}

static int open_url_keyboard(char *out, int out_size) {
    unsigned short initial[MAX_URL];
    unsigned short output[MAX_URL];
    unsigned short description[] = {'P','a','s','t','e',' ','p','u','b','l','i','c',' ','V','K',' ','v','i','d','e','o',' ','l','i','n','k',0};
    SceUtilityOskData field;
    SceUtilityOskParams params;
    int done = 0;
    int cancelled = 0;
    int i;

    memset(initial, 0, sizeof(initial));
    memset(output, 0, sizeof(output));
    memset(&field, 0, sizeof(field));
    memset(&params, 0, sizeof(params));

    for (i = 0; i < out_size - 1 && out[i]; i++) initial[i] = (unsigned char)out[i];
    field.language = PSP_UTILITY_OSK_LANGUAGE_ENGLISH;
    field.lines = 1;
    field.unk_24 = 1;
    field.inputtype = PSP_UTILITY_OSK_INPUTTYPE_URL;
    field.desc = description;
    field.intext = initial;
    field.outtextlength = MAX_URL;
    field.outtextlimit = MAX_URL - 1;
    field.outtext = output;

    params.base.size = sizeof(params);
    params.base.language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
    params.base.buttonSwap = PSP_UTILITY_ACCEPT_CROSS;
    params.base.graphicsThread = 17;
    params.base.accessThread = 19;
    params.base.fontThread = 18;
    params.base.soundThread = 16;
    params.datacount = 1;
    params.data = &field;

    if (sceUtilityOskInitStart(&params) < 0) return -1;
    while (running && !done) {
        int state = sceUtilityOskGetStatus();
        if (state == PSP_UTILITY_DIALOG_VISIBLE) sceUtilityOskUpdate(1);
        else if (state == PSP_UTILITY_DIALOG_QUIT) {
            cancelled = 1;
            sceUtilityOskShutdownStart();
        } else if (state == PSP_UTILITY_DIALOG_NONE) done = 1;
        sceDisplayWaitVblankStart();
    }
    if (cancelled || field.result == PSP_UTILITY_OSK_RESULT_CANCELLED) return -1;

    memset(out, 0, out_size);
    for (i = 0; i < out_size - 1 && output[i]; i++) {
        if (output[i] > 0x7f) return -1;
        out[i] = (char)output[i];
    }
    return out[0] ? 0 : -1;
}

static int encode_query(const char *src, char *dst, size_t cap) {
    static const char hex[] = "0123456789ABCDEF";
    size_t used = 0;
    while (*src) {
        unsigned char c = (unsigned char)*src++;
        int safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
        if (safe) {
            if (used + 1 >= cap) return -1;
            dst[used++] = (char)c;
        } else {
            if (used + 3 >= cap) return -1;
            dst[used++] = '%';
            dst[used++] = hex[c >> 4];
            dst[used++] = hex[c & 15];
        }
    }
    dst[used] = 0;
    return 0;
}

static int download_video(void) {
    char encoded[MAX_URL * 3];
    char request_url[2048];
    unsigned char buffer[HTTP_BUFFER] __attribute__((aligned(64)));
    SceUID file = -1;
    int tmpl = -1, conn = -1, req = -1;
    int result = -1, status = 0;
    unsigned long long total = 0;

    if (!vk_url[0]) {
        set_status("Enter a VK link first.");
        return -1;
    }
    if (encode_query(vk_url, encoded, sizeof(encoded)) < 0) {
        set_status("VK link is too long.");
        return -1;
    }
    if (snprintf(request_url, sizeof(request_url), "%s/api/download?url=%s",
                 VKVIDEO_RELAY_BASE, encoded) >= (int)sizeof(request_url)) {
        set_status("Relay request URL is too long.");
        return -1;
    }

    set_status("Connecting to relay...");
    if (sceHttpInit(20000) < 0) {
        set_status("HTTP init failed.");
        return -1;
    }
    tmpl = sceHttpCreateTemplate("VKVideoPSP/0.2", PSP_HTTP_VERSION_1_1, 1);
    if (tmpl < 0) goto cleanup;
    sceHttpSetConnectTimeOut(tmpl, 30000000);
    sceHttpSetRecvTimeOut(tmpl, 120000000);
    sceHttpSetSendTimeOut(tmpl, 30000000);
    conn = sceHttpCreateConnectionWithURL(tmpl, request_url, 0);
    if (conn < 0) goto cleanup;
    req = sceHttpCreateRequestWithURL(conn, PSP_HTTP_METHOD_GET, request_url, 0);
    if (req < 0) goto cleanup;
    if (sceHttpSendRequest(req, NULL, 0) < 0) goto cleanup;
    if (sceHttpGetStatusCode(req, &status) < 0 || status != 200) goto cleanup;

    sceIoMkdir("ms0:/VIDEO", 0777);
    file = sceIoOpen(TEMP_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (file < 0) {
        set_status("Cannot open Memory Stick video folder.");
        goto cleanup;
    }

    while (running) {
        int got = sceHttpReadData(req, buffer, sizeof(buffer));
        if (got < 0) goto cleanup;
        if (got == 0) break;
        total += (unsigned int)got;
        if (total > MAX_DOWNLOAD) {
            set_status("Video exceeds 512 MB safety limit.");
            goto cleanup;
        }
        if (sceIoWrite(file, buffer, got) != got) {
            set_status("Memory Stick write failed.");
            goto cleanup;
        }
        snprintf(status_line, sizeof(status_line), "Downloading: %llu KB", total / 1024ULL);
    }
    if (total < 1024) {
        set_status("Relay returned an empty or invalid file.");
        goto cleanup;
    }
    if (file >= 0) {
        sceIoClose(file);
        file = -1;
    }
    /* Keep the previous good download until the new file is complete. */
    sceIoRemove(OUT_FILE);
    if (sceIoRename(TEMP_FILE, OUT_FILE) < 0) {
        set_status("Could not finalize video file.");
        goto cleanup;
    }
    result = 0;
    set_status("Saved! Open the PSP Video menu.");
cleanup:
    if (file >= 0) sceIoClose(file);
    if (result < 0) sceIoRemove(TEMP_FILE);
    if (req >= 0) sceHttpDeleteRequest(req);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    sceHttpEnd();
    if (result < 0 && strcmp(status_line, "Memory Stick write failed.") != 0 &&
        strcmp(status_line, "Video exceeds 512 MB safety limit.") != 0)
        set_status("Download failed. Check relay address and public link.");
    return result;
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
        if ((pad.Buttons & PSP_CTRL_UP) && !(previous & PSP_CTRL_UP)) selected = 0;
        if ((pad.Buttons & PSP_CTRL_DOWN) && !(previous & PSP_CTRL_DOWN)) selected = 1;
        if ((pad.Buttons & PSP_CTRL_CROSS) && !(previous & PSP_CTRL_CROSS)) {
            if (selected == 0) {
                if (open_url_keyboard(vk_url, sizeof(vk_url)) == 0) {
                    set_status("Link entered. Press X on Download to fetch.");
                    selected = 1;
                } else set_status("Link entry cancelled.");
            } else {
                int net_ok = 0;
                int inet_initialized = 0;
                set_status("Opening PSP network settings...");
                draw_screen(selected);
                sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON);
                sceUtilityLoadNetModule(PSP_NET_MODULE_INET);
                sceUtilityLoadNetModule(PSP_NET_MODULE_PARSEURI);
                sceUtilityLoadNetModule(PSP_NET_MODULE_PARSEHTTP);
                sceUtilityLoadNetModule(PSP_NET_MODULE_HTTP);
                if (pspSdkInetInit() == 0) {
                    inet_initialized = 1;
                    if (run_netconf() == 0) net_ok = 1;
                }
                if (net_ok) download_video();
                else set_status("Network setup failed or cancelled.");
                if (inet_initialized) pspSdkInetTerm();
                sceUtilityUnloadNetModule(PSP_NET_MODULE_HTTP);
                sceUtilityUnloadNetModule(PSP_NET_MODULE_PARSEHTTP);
                sceUtilityUnloadNetModule(PSP_NET_MODULE_PARSEURI);
                sceUtilityUnloadNetModule(PSP_NET_MODULE_INET);
                sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
            }
            draw_screen(selected);
        }
        if (pad.Buttons & PSP_CTRL_START) running = 0;
        previous = pad.Buttons;
        draw_screen(selected);
        sceDisplayWaitVblankStart();
    }
    sceKernelExitGame();
    return 0;
}
