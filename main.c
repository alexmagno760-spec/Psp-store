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
 "Ben 10 Alien Force Trailer (2.68 MB)"};
const char *top10[]={
 "flOw (89.3 MB Required)","echochrome PSP (45 MB)",
 "Beats (237 MB)","PQ: Practical Intelligence (84 MB)",
 "Guilty Gear Judgment (466 MB)","Puzzle Quest (65 MB)",
 "Field Commander (896 MB)","Jeanne d'Arc (678 MB)",
 "WTF: work time fun (376 MB)","Cube (231 MB)"};

void caja(int x,int y,int w,int h,unsigned int color){
 pspDebugScreenSetBackColor(color);
 for(int j=0;j<h;j++){
  pspDebugScreenSetXY(x,y+j);
  for(int i=0;i<w;i++) printf(" ");
 }
}
void texto(int x,int y,unsigned int tc,unsigned int bc,const char *s){
 pspDebugScreenSetXY(x,y);
 pspDebugScreenSetTextColor(tc);
 pspDebugScreenSetBackColor(bc);
 printf("%s",s);
}

#define FONDO 0x6B2400
#define AZUL  0xB35A00
#define AZUL2 0xE08A1E
#define PANEL 0x4A1A00

void dibujar(int cat,int item,int zona){
 pspDebugScreenSetBackColor(FONDO);
 pspDebugScreenClear();

 texto(1,0,0xFFFFFF,FONDO,"PlayStation.Store");
 texto(38,0,0xFFFFFF,FONDO,"[Casa] [12] [Desc] [Carro]");

 for(int i=0;i<8;i++){
  int y=2+i*3;
  unsigned int c=(i==cat)?AZUL2:AZUL;
  caja(1,y,18,2,c);
  texto(2,y+0,0xFFFFFF,c,cats[i]);
 }

 caja(21,2,17,4,0x2222AA);
 texto(22,3,0xFFFFFF,0x2222AA,"SOCOM");
 texto(22,4,0xFFFFFF,0x2222AA,"COMBAT OPS");
 caja(39,2,9,4,0x22AA22);
 texto(40,3,0xFFFFFF,0x22AA22,"SUPER");
 texto(40,4,0xFFFFFF,0x22AA22,"STARDUST");
 caja(49,2,9,4,0x333333);
 texto(50,3,0xFFFFFF,0x333333,"BATMAN");
 texto(50,4,0xFFFFFF,0x333333,"LEGO");

 caja(21,7,37,17,PANEL);
 texto(22,7,0xFFFFFF,PANEL,"WHAT'S NEW");
 for(int i=0;i<5;i++){
  int y=8+i;
  unsigned int bc=(zona==1&&item==i)?AZUL2:PANEL;
  if(zona==1&&item==i) caja(21,y,37,1,bc);
  texto(22,y,0x66CCFF,bc,"12/03");
  texto(28,y,0xFFFFFF,bc,nuevo[i]);
 }
 texto(22,14,0xFFFFFF,PANEL,"TOP 10");
 for(int i=0;i<10;i++){
  int y=15+i; if(y>23) break;
  unsigned int bc=(zona==1&&item==5+i)?AZUL2:PANEL;
  if(zona==1&&item==5+i) caja(21,y,37,1,bc);
  pspDebugScreenSetXY(22,y);
  pspDebugScreenSetTextColor(0x66CCFF);
  pspDebugScreenSetBackColor(bc);
  printf("%d.",i+1);
  texto(26,y,0xFFFFFF,bc,top10[i]);
 }

 texto(1,26,0xCCCCCC,FONDO,"X: Entrar   O: Volver");
 texto(34,26,0xCCCCCC,FONDO,"SELECT Privacy | Terms");
}

int main(void){
 setup_callbacks();
 pspDebugScreenInit();
 sceCtrlSetSamplingCycle(0);
 sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

 int cat=0,item=0,zona=0;
 unsigned int antes=0;
 dibujar(cat,item,zona);

 while(1){
  SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
  unsigned int tocado=pad.Buttons & ~antes; antes=pad.Buttons;

  if(tocado){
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
   dibujar(cat,item,zona);
  }
  sceKernelDelayThread(16000);
 }
 return 0;
}
