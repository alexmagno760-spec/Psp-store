#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <string.h>

PSP_MODULE_INFO("PSPStore", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
#define printf pspDebugScreenPrintf

int exit_callback(int a,int b,void*c){sceKernelExitGame();return 0;}
int cb_thread(SceSize a,void*p){
 int cb=sceKernelCreateCallback("Exit",exit_callback,NULL);
 sceKernelRegisterExitCallback(cb); sceKernelSleepThreadCB(); return 0;
}
void setup_callbacks(void){
 int th=sceKernelCreateThread("cb",cb_thread,0x11,0xFA0,0,0);
 if(th>=0) sceKernelStartThread(th,0,0);
}

const char *cats[]={"New Releases","Downloadable G...","UMD Legacy",
 "PS one Classics","Demos","Media","Themes & Wallp...","View All"};

const char *nuevo[]={
 "Everyday Shooter (47 MB Required)",
 "Super Stardust Portable (76 MB)",
 "Brain Challenge (48 MB Required)",
 "Archer Maclean's Mercury (216 MB)",
 "Ben 10 Alien Force Trailer (2.68 MB)"
};
const char *top10[]={
 "flOw (89.3 MB Required)","echochrome PSP (45 MB)",
 "Beats (237 MB)","PQ: Practical Intelligence (84 MB)",
 "Guilty Gear Judgment (466 MB)","Puzzle Quest (65 MB)",
 "Field Commander (896 MB)","Jeanne d'Arc (678 MB)",
 "WTF: work time fun (376 MB)","Cube (231 MB)"
};

void texto(int x,int y,unsigned int color,const char *s){
 pspDebugScreenSetXY(x,y);
 pspDebugScreenSetTextColor(color);
 printf("%s",s);
}

int main(void){
 setup_callbacks();
 pspDebugScreenInit();
 sceCtrlSetSamplingCycle(0);
 sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

 int cat=0, item=0, zona=0; /* 0=categorias 1=lista */
 unsigned int antes=0;

 while(1){
  SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
  unsigned int tocado=pad.Buttons & ~antes; antes=pad.Buttons;

  if(tocado & PSP_CTRL_UP){
   if(zona==0 && cat>0) cat--;
   if(zona==1 && item>0) item--;
  }
  if(tocado & PSP_CTRL_DOWN){
   if(zona==0 && cat<7) cat++;
   if(zona==1 && item<14) item++;
  }
  if(tocado & (PSP_CTRL_RIGHT|PSP_CTRL_CROSS)) zona=1;
  if(tocado & (PSP_CTRL_LEFT|PSP_CTRL_CIRCLE)) zona=0;

  pspDebugScreenSetBackColor(0x7A2E00);
  pspDebugScreenClear();

  texto(1,1,0xFFFFFF,"PlayStation.Store");
  texto(43,1,0xFFFFFF,"[Casa] [12] [Desc] [Carro]");

  for(int i=0;i<8;i++){
   int y=4+i*3;
   if(i==cat && zona==0) texto(1,y,0x00FFFF,">");
   texto(2,y,(i==cat)?0xFFFFFF:0xBBBBBB,cats[i]);
  }

  texto(21,4,0xFF6666,"[ COMBAT OPS ]");
  texto(38,4,0xFFFFFF,"[JUEGO]");
  texto(47,4,0xFFFFFF,"[BATMAN]");

  texto(21,7,0xFFFFFF,"WHAT'S NEW");
  for(int i=0;i<5;i++){
   int y=8+i;
   if(zona==1 && item==i) texto(20,y,0x00FFFF,">");
   texto(21,y,0x66CCFF,"12/03");
   texto(27,y,0xFFFFFF,nuevo[i]);
  }

  texto(21,14,0xFFFFFF,"TOP 10");
  for(int i=0;i<10;i++){
   int y=15+i;
   if(zona==1 && item==5+i) texto(20,y,0x00FFFF,">");
   char linea[64];
   /* numero + nombre */
   pspDebugScreenSetXY(21,y);
   pspDebugScreenSetTextColor(0x66CCFF);
   printf("%d.",i+1);
   texto(25,y,0xFFFFFF,top10[i]);
   (void)linea;
  }

  texto(1,31,0xCCCCCC,"X: Entrar   O: Volver        SELECT Privacy | Terms");
  sceKernelDelayThread(16000);
 }
 return 0;
}
