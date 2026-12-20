#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>

PSP_MODULE_INFO("PSPStore", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define printf pspDebugScreenPrintf

int exit_callback(int arg1, int arg2, void *common) {
    sceKernelExitGame();
    return 0;
}

int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

int setup_callbacks(void) {
    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
    return thid;
}

int main() {
    setup_callbacks();
    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0xFF4D1A00);
    pspDebugScreenClear();
    pspDebugScreenSetXY(14, 10);
    printf("PlayStation.Store\n");
    pspDebugScreenSetXY(14, 12);
    printf("Nuestra tienda para PSP\n");
    pspDebugScreenSetXY(14, 15);
    printf("Funciona en PPSSPP, amigo!\n");
    pspDebugScreenSetXY(14, 20);
    printf("HOME para salir\n");

    SceCtrlData pad;
    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        sceKernelDelayThread(100000);
    }
    return 0;
}
