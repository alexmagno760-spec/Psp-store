#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <intraFont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jpeglib.h>
PSP_MODULE_INFO("PSPStore", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned int coverTex[512*512] __attribute__((aligned(16)));
static int coverOk=0,selected=2,detail=0,gameSel=0;
static const char*games[6]={"God of War: Chains of Olympus","Assassin's Creed: Bloodlines","Spider-Man 2","NBA Live 10","SOCOM: Tactical Strike","LocoRoco"};
static const char*prices[6]={"$19.99","$19.99","$14.99","$14.99","$19.99","$9.99"};
static unsigned int gcol[6]={0xFF8B0000,0xFFEEEEEE,0xFFB71C1C,0xFFF57C00,0xFF37474F,0xFFFFEB3B};
static intraFont *font=NULL;
static const char *cats[8]={"New Releases","Downloadable Games","UMD Legacy","PS one Classics","Demos","Media","Themes & Wallpapers","View All"};
static const char *news[5]={"12/03  Everyday Shooter","12/03  Super Stardust Portable","12/03  Brain Challenge","12/03  Archer Maclean's Mercury","12/03  Ben 10 Alien Force Trailer"};
static const char *sizes[5]={"47 MB","76 MB","48 MB","216 MB","2.68 MB"};
static const char *topL[5]={"1.  fIOw","2.  echochrome PSP","3.  Beats","4.  PQ Intelligence","5.  Guilty Gear Judgment"};
static const char *topR[5]={"6.  Puzzle Quest","7.  Field Commander","8.  Jeanne d'Arc","9.  WTF: work time fun","10. Cube"};
static unsigned int sq[5]={0xFF3333FF,0xFF33CC33,0xFF00CCFF,0xFFFF33CC,0xFFFFCC33};
int exitCallback(int a,int b,void*c){sceKernelExitGame();return 0;}
int callbackThread(SceSize a,void*b){int cb=sceKernelCreateCallback("Exit",exitCallback,NULL);sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
void setupCallbacks(void){int th=sceKernelCreateThread("cb",callbackThread,0x11,0xFA0,0,NULL);if(th>=0)sceKernelStartThread(th,0,NULL);}
static void loadCover(void){
 FILE *f=fopen("ms0:/PSP/GAME/PSPStore/Covers/godofwar.png","rb");
 if(!f)f=fopen("Covers/godofwar.png","rb");
 if(!f)return;
 struct jpeg_decompress_struct c;struct jpeg_error_mgr err;
 c.err=jpeg_std_error(&err);jpeg_create_decompress(&c);
 jpeg_stdio_src(&c,f);jpeg_read_header(&c,TRUE);
 c.out_color_space=JCS_RGB;jpeg_start_decompress(&c);
 int w=c.output_width,h=c.output_height,x,y;
 unsigned char *rgb=malloc(w*h*3);
 while(c.output_scanline<c.output_height){
  unsigned char *row=rgb+c.output_scanline*w*3;
  jpeg_read_scanlines(&c,&row,1);
 }
 jpeg_finish_decompress(&c);jpeg_destroy_decompress(&c);fclose(f);
 for(y=0;y<288;y++)for(x=0;x<512;x++){
  unsigned char *p=rgb+((y*h/288)*w+(x*w/512))*3;
  coverTex[y*512+x]=0xFF000000|(p[2]<<16)|(p[1]<<8)|p[0];
 }
 free(rgb);sceKernelDcacheWritebackInvalidateAll();coverOk=1;
}
typedef struct{float u,v,x,y,z;}TV;
typedef struct{unsigned int color;float x,y,z;}CV;
static void rect(float x,float y,float w,float h,unsigned int col){
 sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_DEPTH_TEST);
 CV*v=(CV*)sceGuGetMemory(2*sizeof(CV));
 v[0].color=col;v[0].x=x;v[0].y=y;v[0].z=0;
 v[1].color=col;v[1].x=x+w;v[1].y=y+h;v[1].z=0;
 sceGuDrawArray(GU_SPRITES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,v);
}
static void cover(float x,float y,float w,float h){
 if(!coverOk){rect(x,y,w,h,0xFF3333CC);return;}
 sceGuDisable(GU_DEPTH_TEST);sceGuEnable(GU_TEXTURE_2D);
 sceGuTexMode(GU_PSM_8888,0,0,0);
 sceGuTexImage(0,512,512,512,coverTex);
 sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
 sceGuTexFilter(GU_LINEAR,GU_LINEAR);
 TV*v=(TV*)sceGuGetMemory(2*sizeof(TV));
 v[0].u=0;v[0].v=0;v[0].x=x;v[0].y=y;v[0].z=0;
 v[1].u=512;v[1].v=288;v[1].x=x+w;v[1].y=y+h;v[1].z=0;
 sceGuDrawArray(GU_SPRITES,GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,v);
 sceGuDisable(GU_TEXTURE_2D);
}
static void text(float x,float y,float s,unsigned int col,const char*t){
 if(!font)return;
 intraFontSetStyle(font,s,col,0x00000000,0,INTRAFONT_ALIGN_LEFT);
 intraFontPrint(font,x,y,t);
}
static void header(void){
 text(10,24,0.85f,0xFFFFFFFF,"PlayStation.Store");
 rect(278,6,44,22,0xFF753A00);text(284,21,0.45f,0xFFFFFFFF,"Casa");
 rect(326,6,52,22,0xFF753A00);text(332,21,0.45f,0xFFFFFFFF,"Buscar");
 rect(382,6,58,22,0xFF753A00);text(386,21,0.42f,0xFFFFFFFF,"Descargas");
 rect(444,6,34,22,0xFF753A00);text(446,21,0.42f,0xFFFFFFFF,"Carrito");
}
int main(void){
 setupCallbacks();loadCover();
 intraFontInit();font=intraFontLoad("flash0:/font/ltn8.pgf",0);
 sceGuInit();sceGuStart(GU_DIRECT,list);
 sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);
 sceGuDispBuffer(480,272,(void*)0x88000,512);
 sceGuDepthBuffer((void*)0x110000,512);
 sceGuOffset(2048-240,2048-136);
 sceGuViewport(2048,2048,480,272);
 sceGuScissor(0,0,480,272);sceGuEnable(GU_SCISSOR_TEST);
 sceGuDisable(GU_DEPTH_TEST);sceGuEnable(GU_BLEND);
 sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
 sceGuFinish();sceGuSync(0,0);
 sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);
 SceCtrlData pad,old;memset(&old,0,sizeof(old));
 sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
 while(1){
  sceCtrlReadBufferPositive(&pad,1);
  unsigned int pr=pad.Buttons&~old.Buttons;old=pad;
    if(detail==0){
   if((pr&PSP_CTRL_DOWN)&&selected<7)selected++;
   if((pr&PSP_CTRL_UP)&&selected>0)selected--;
   if(pr&PSP_CTRL_CROSS)detail=1;
  }else if(detail==1){
   if((pr&PSP_CTRL_DOWN)&&gameSel<5)gameSel++;
   if((pr&PSP_CTRL_UP)&&gameSel>0)gameSel--;
   if(pr&PSP_CTRL_CROSS)detail=2;
   if(pr&PSP_CTRL_CIRCLE)detail=0;
  }else if(pr&PSP_CTRL_CIRCLE)detail=1;
  sceGuStart(GU_DIRECT,list);
  sceGuDisable(GU_DEPTH_TEST);
  sceGuClearColor(0xFFB85700);
  sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
  header();
  if(!detail){
   int i;
   for(i=0;i<8;i++){
    float y=42+i*26;
    rect(8,y,150,22,i==selected?0xFFFF9B2E:0xFFD16E0A);
    text(16,y+15,0.5f,0xFFFFFFFF,cats[i]);
   }
   cover(166,42,150,54);
   rect(320,42,74,54,0xFF2E7D32);text(326,66,0.5f,0xFFFFFFFF,"PSP");
   text(326,82,0.42f,0xFFFFFFFF,"games");
   rect(398,42,74,54,0xFF111111);text(404,66,0.45f,0xFFFFFFFF,"SOCOM");
   text(404,82,0.38f,0xFFAAAAAA,"Tactical Strike");
   rect(166,102,306,82,0xFF5C2B00);
   text(174,116,0.55f,0xFFFFFFFF,"What's New?");
   for(i=0;i<5;i++){
    float y=124+i*12;
    if(i==0)cover(174,y-8,16,9);else rect(176,y-8,9,9,sq[i]);
    text(196,y,0.42f,0xFFFFFFFF,news[i]);
    text(430,y,0.42f,0xFFCCCCCC,sizes[i]);
   }
   rect(166,190,306,62,0xFF5C2B00);
   text(174,204,0.55f,0xFFFFFFFF,"Top 10 Downloaded Games");
   for(i=0;i<5;i++){
    float y=218+i*11;
    text(174,y,0.4f,0xFFFFFFFF,topL[i]);
    text(326,y,0.4f,0xFFFFFFFF,topR[i]);
   }
   text(10,266,0.45f,0xFFFFFFFF,"X  Entrar        O  Salir");
    }else if(detail==1){
   int i;
   for(i=0;i<8;i++){
    float y=42+i*26;
    rect(8,y,150,22,i==selected?0xFFFF9B2E:0xFFD16E0A);
    text(16,y+15,0.5f,0xFFFFFFFF,cats[i]);
   }
   text(174,56,0.65f,0xFFFFFFFF,cats[selected]);
   for(i=0;i<6;i++){
    float y=66+i*31;
    rect(166,y,306,27,i==gameSel?0xFFFF9B2E:0xFF5C2B00);
    if(i==0)cover(170,y+3,36,21);else rect(170,y+3,36,21,gcol[i]);
    text(214,y+18,0.45f,0xFFFFFFFF,games[i]);
    text(428,y+18,0.45f,0xFF57D97E,prices[i]);
   }
   text(10,266,0.45f,0xFFFFFFFF,"X  Ver ficha        O  Volver");
  }else{
   rect(8,42,150,210,0xFF5C2B00);
   cover(18,54,130,73);
   text(18,146,0.55f,0xFFFFFFFF,"God of War:");
   text(18,162,0.55f,0xFFFFFFFF,"Chains of Olympus");
   text(18,186,0.6f,0xFF57D97E,"$19.99");
   rect(18,200,130,26,0xFF2E7D32);
   text(52,217,0.55f,0xFFFFFFFF,"Comprar");
   rect(166,42,306,210,0xFF5C2B00);
   text(178,66,0.75f,0xFFFFFFFF,"God of War: Chains of Olympus");
   text(178,92,0.5f,0xFFCCCCCC,"Fecha de lanzamiento:  04/03/2008");
   text(178,112,0.5f,0xFFCCCCCC,"Editor:  Sony Computer Entertainment");
   text(178,132,0.5f,0xFFCCCCCC,"Genero:  Accion");
   text(178,152,0.5f,0xFFCCCCCC,"Tamano:  1.2 GB");
   text(178,182,0.5f,0xFFFFFFFF,"Kratos, el Fantasma de Esparta,");
   text(178,200,0.5f,0xFFFFFFFF,"debe salvar a los dioses del Olimpo.");
   text(10,266,0.45f,0xFFFFFFFF,"O  Volver");
  }
  sceGuFinish();sceGuSync(0,0);
  sceDisplayWaitVblankStart();sceGuSwapBuffers();
 }
 return 0;
}
