#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspintraFont.h>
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
static intraFont *font = NULL;
static int selected = 0;
static int detail = 0;

static const char *names[6] = {
    "God of War: Chains of Olympus", "Grand Theft Auto: Vice City Stories",
    "Monster Hunter Freedom Unite", "Patapon 2",
    "Gran Turismo", "Tekken 6"
};
static const char *prices[6] = {"$19.99","$19.99","$14.99","$9.99","$19.99","$14.99"};
static unsigned int colors[6] = {0xFF8B4513,0xFFFF69B4,0xFF228B22,0xFF4169E1,0xFF708090,0xFF8B0000};

int exitCallback(int a1, int a2, void *common) { sceKernelExitGame(); return 0; }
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

static void putScaled(unsigned char *rgb, int w, int h) {
    int x, y;
    for (y = 0; y < 288; y++) {
        int sy = y * h / 288;
        for (x = 0; x < 512; x++) {
            int sx = x * w / 512;
            unsigned char *p = rgb + (sy*w+sx)*3;
            coverTex[y*512+x] = 0xFF000000 | (p[2]<<16) | (p[1]<<8) | p[0];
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
        putScaled(rgb, w, h);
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
        putScaled(rgb, w, h);
        free(rgb);
    }
    fclose(f);
}

typedef struct { float u, v, x, y, z; } TVertex;
typedef struct { unsigned int color; float x, y, z; } CVertex;

static void drawRect(float x, float y, float w, float h, unsigned int color) {
    CVertex *v = (CVertex*)sceGuGetMemory(2*sizeof(CVertex));
    v[0].color=color; v[0].x=x;   v[0].y=y;   v[0].z=0;
    v[1].color=color; v[1].x=x+w; v[1].y=y+h; v[1].z=0;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D, 2, 0, v);
}

static void drawCover(float x, float y, float w, float h) {
    if (!coverOk) { drawRect(x, y, w, h, colors[0]); return; }
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, 512, 512, 512, coverTex);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    TVertex *v = (TVertex*)sceGuGetMemory(2*sizeof(TVertex));
    v[0].u=0;   v[0].v=0;   v[0].x=x;   v[0].y=y;   v[0].z=0;
    v[1].u=512; v[1].v=288; v[1].x=x+w; v[1].y=y+h; v[1].z=0;
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D, 2, 0, v);
    sceGuDisable(GU_TEXTURE_2D);
}

static void text(float x, float y, float size, unsigned int color, const char *s) {
    if (!font) return;
    intraFontSetStyle(font, size, color, 0xFF000000, 0, INTRAFONT_ALIGN_LEFT);
    intraFontPrint(font, x, y, s);
}

int main(void) {
    setupCallbacks();
    loadCover();
    intraFontInit();
    font = intraFontLoad("flash0:/font/ltn8.pgf", 0);

    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)0x88000, 512);
    sceGuDepthBuffer((void*)0x110000, 512);
    sceGuOffset(2048-240, 2048-136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    SceCtrlData pad, oldPad;
    memset(&oldPad, 0, sizeof(oldPad));
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned int pressed = pad.Buttons & ~oldPad.Buttons;
        oldPad = pad;

        if (!detail) {
            if ((pressed & PSP_CTRL_RIGHT) && selected % 3 < 2) selected++;
            if ((pressed & PSP_CTRL_LEFT) && selected % 3 > 0) selected--;
            if ((pressed & PSP_CTRL_DOWN) && selected + 3 < 6) selected += 3;
            if ((pressed & PSP_CTRL_UP) && selected - 3 >= 0) selected -= 3;
            if (pressed & PSP_CTRL_CROSS) detail = 1;
        } else {
            if (pressed & PSP_CTRL_CIRCLE) detail = 0;
        }

        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF1A1A2E);
        sceGuClear(GU_COLOR_BUFFER_BIT);

        if (!detail) {
            drawRect(0, 0, 480, 36, 0xFF0F3460);
            text(14, 24, 0.9f, 0xFFFFFFFF, "PlayStation Store");
            int i;
            for (i = 0; i < 6; i++) {
                float x = 14 + (i %
