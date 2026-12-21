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
static int coverOk=0, selected=0, detail=0;
static intraFont *font=NULL;
static const char *names[6]={"God of War: Chains of Olympus","GTA: Vice City Stories","Monster Hunter Freedom Unite","Patapon 2","Gran Turismo","Tekken 6"};
static const char *prices[6]={"$19.99","$19.99","$14.99","$9.99","$19.99","$14.99"};
static unsigned int colors[6]={0xFF13458B,0xFFB469FF,0xFF228B22,0xFFE16941,0xFF908070,0xFF00008B};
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
 if(!coverOk){rect(x,y,w,h,colors[0]);return;}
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
 intraFontSetStyle(font,s,col,0xFF000000,0,INTRAFONT_ALIGN_LEFT);
 intraFontPrint(font,x,y,t);
}int main(void){
 setupCallbacks();loadCover();
 intraFontInit();font=intraFontLoad("flash0:/font/ltn8.pgf",0);
 sceGuInit();sceGuStart(GU_DIRECT,list);
 sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);
 sceGuDispBuffer(480,272,(void*)0x88000,512);
 sceGuDepthBuffer((void*)0x110000,512);
 sceGuOffset(2048-240,2048-136);
 sceGuViewport(2048,2048,480,272);
 sceGuScissor(0,0,480,272);sceGuEnable(GU_SCISSOR_TEST);
 sceGuDisable(GU_DEPTH_TEST);
 sceGuEnable(GU_BLEND);
 sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
 sceGuFinish();sceGuSync(0,0);
 sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);
 SceCtrlData pad,old;memset(&old,0,sizeof(old));
 sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
 while(1){
  sceCtrlReadBufferPositive(&pad,1);
  unsigned int pr=pad.Buttons&~old.Buttons;old=pad;
  if(!detail){
   if((pr&PSP_CTRL_RIGHT)&&selected%3<2)selected++;
   if((pr&PSP_CTRL_LEFT)&&selected%3>0)selected--;
   if((pr&PSP_CTRL_DOWN)&&selected+3<6)selected+=3;
   if((pr&PSP_CTRL_UP)&&selected-3>=0)selected-=3;
   if(pr&PSP_CTRL_CROSS)detail=1;
  }else if(pr&PSP_CTRL_CIRCLE)detail=0;
  sceGuStart(GU_DIRECT,list);
  sceGuDisable(GU_DEPTH_TEST);
  sceGuClearColor(0xFF2E1A1A);
  sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
  if(!detail){
   rect(0,0,480,36,0xFF60340F);
   text(14,24,0.9f,0xFFFFFFFF,"PlayStation Store");
   int i;
   for(i=0;i<6;i++){
    float x=14+(i%3)*154,y=48+(i/3)*108;
    if(i==selected)rect(x-3,y-3,146,102,0xFFFFFFFF);
    if(i==0)cover(x,y,140,79);else rect(x,y,140,79,colors[i]);
    text(x,y+93,0.45f,0xFFFFFFFF,prices[i]);
   }
   text(14,266,0.5f,0xFFAAAAAA,names[selected]);
  }else{
   if(selected==0)cover(0,0,480,170);else rect(0,0,480,170,colors[selected]);
   text(14,198,0.8f,0xFFFFFFFF,names[selected]);
   text(14,224,0.7f,0xFF57D97E,prices[selected]);
   text(14,256,0.55f,0xFFAAAAAA,"O  Volver");
  }
  sceGuFinish();sceGuSync(0,0);
  sceDisplayWaitVblankStart();sceGuSwapBuffers();
 }
 return 0;
}
