#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <jpeglib.h>
#include <png.h>

PSP_MODULE_INFO("PSPStore", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int coverTex[512*512] __attribute__((aligned(16)));
static int coverOk = 0;

int exitCallback(int a1, int a2, void *common) {
    sceKernelExitGame();
    return 0;
}
int callbackThread(SceSize args, void *argp) {
    int cb = sceKernelCreateCallback("Exit", exitCallback, NULL);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}
void setupCallbacks(void) {
    int th = sceKernelCreateThread("cb", callbackThread, 0x11, 0xFA0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
}

static void putScaled(unsigned char *rgb, int w, int h, int bgr) {
    int x, y;
    for (y = 0; y < 288; y++) {
        int sy = y * h / 288;
        for (x = 0; x < 512; x++) {
            int sx = x * w / 512;
            unsigned char *p = rgb + (sy * w + sx) * 3;
            if (bgr) coverTex[y*512+x] = 0xFF000000 | (p[0]<<16) | (p[1]<<8) | p[2];
            else     coverTex[y*512+x] = 0xFF000000 | (p[2]<<16) | (p[1]<<8) | p[0];
        }
    }
    sceKernelDcacheWritebackInvalidateAll();
    coverOk = 1;
}

static void loadCover(void) {
    FILE *f = fopen("ms0:/PSP/GAME/PSPStore/Covers/godofwar.png", "rb");
    if (!f) f = fopen("Covers/godofwar.png", "rb");
    if (!f) return;
    unsigned char magic[4];
    fread(magic, 1, 4, f);
    rewind(f);
    if (magic[0] == 0x89 && magic[1] == 'P') {
        png_structp pp = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
        png_infop ip = png_create_info_struct(pp);
        if (setjmp(png_jmpbuf(pp))) { fclose(f); return; }
        png_init_io(pp, f);
        png_set_expand(pp);
        png_set_strip_alpha(pp);
        png_read_update_info(pp, ip);
        int w = png_get_image_width(pp, ip);
        int h = png_get_image_height(pp, ip);
        unsigned char *rgb = malloc(w*h*3);
        int y;
        for (y = 0; y < h; y++) png_read_row(pp, rgb + y*w*3, NULL);
        putScaled(rgb, w, h, 0);
        free(rgb);
    } else {
        struct jpeg_decompress_struct c;
        struct jpeg_error_mgr err;
        c.err = jpeg_std_error(&err);
        jpeg_create_decompress(&c);
        jpeg_stdio_src(&c, f);
        jpeg_read_header(&c, TRUE);
        c.out_color_space = JCS_RGB;
        jpeg_start_decompress(&c);
        int w = c.output_width, h = c.output_height;
        unsigned char *rgb = malloc(w*h*3);
        while (c.output_scanline < c.output_height) {
            unsigned char *row = rgb + c.output_scanline*w*3;
            jpeg_read_scanlines(&c, &row, 1);
        }
        jpeg_finish_decompress(&c);
        jpeg_destroy_decompress(&c);
        putScaled(rgb, w, h, 0);
        free(rgb);
    }
    fclose(f);
}

typedef struct { float u, v, x, y, z; } Vertex;

int main(void) {
    setupCallbacks();
    loadCover();

    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)0x88000, 512);
    sceGuDepthBuffer((void*)0x110000, 512);
    sceGuOffset(2048 - 240, 2048 - 136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    while (1) {
        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        if (coverOk) {
            sceGuEnable(GU_TEXTURE_2D);
            sceGuTexMode(GU_PSM_8888, 0, 0, 0);
            sceGuTexImage(0, 512, 512, 512, coverTex);
            sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
            sceGuTexFilter(GU_LINEAR, GU_LINEAR);
            Vertex *v = (Vertex*)sceGuGetMemory(2*sizeof(Vertex));
            v[0].u=0;   v[0].v=0;   v[0].x=0;   v[0].y=0;   v[0].z=0;
            v[1].u=512; v[1].v=288; v[1].x=480; v[1].y=272; v[1].z=0;
            sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D, 2, 0, v);
            sceGuDisable(GU_TEXTURE_2D);
        }
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }
    return 0;
}
