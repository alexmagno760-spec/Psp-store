#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <intraFont.h>
#include <string.h>

PSP_MODULE_INFO("PSPStore", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define RGB(r,g,b) (0xFF000000 | ((b)<<16) | ((g)<<8) | (r))
#define BLANCO RGB(255,255,255)
#define CELESTE RGB(140,200,255)

static unsigned int __attribute__((aligned(16))) lista[262144];

int exit_callback(int a,int b,void*c){sceKernelExitGame();return 0;}
int cb_thread(SceSize a,void*p){
 int cb=sceKernelCreateCallback("Exit",exit_callback,NULL);
 sceKernelRegisterExitCallback(cb); sceKernelSleepThreadCB(); return 0;
}
void setup_callbacks(void){
 int th=sceKernelCreateThread("cb",cb_thread,0x11,0xFA0,0,0);
 if(th>=0) sceKernelStartThread(th,0,0);
}

typedef struct { unsigned int color; float x,y,z; } Vertice;

void rect(float x,float y,float w,float h,unsigned int c){
 Vertice *v=(Vertice*)sceGuGetMemory(4*sizeof(Vertice));
 v[0].color=c; v[0].x=x;   v[0].y=y;   v[0].z=0;
 v[1].color=c; v[1].x=x+w; v[1].y=y;   v[1].z=0;
 v[2].color=c; v[2].x=x;   v[2].y=y+h; v[2].z=0;
 v[3].color=c; v[3].x=x+w; v[3].y=y+h; v[3].z=0;
 sceGuDrawArray(GU_TRIANGLE_STRIP,
  GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,4,0,v);
}
void degradado(unsigned int arriba,unsigned int abajo){
 Vertice *v=(Vertice*)sceGuGetMemory(4*sizeof(Vertice));
 v[0].color=arriba; v[0].x=0;   v[0].y=0;   v[0].z=0;
 v[1].color=arriba; v[1].x=480; v[1].y=0;   v[1].z=0;
 v[2].color=abajo;  v[2].x=0;   v[2].y=272; v[2].z=0;
 v[3].color=abajo;  v[3].x=480; v[3].y=272; v[3].z=0;
 sceGuDrawArray(GU_TRIANGLE_STRIP,
  GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,4,0,v);
}

intraFont *fuente;
void texto(float x,float y,float tam,unsigned int c,const char *s){
 intraFontSetStyle(fuente,tam,c,RGB(0,0,40),0,0);
 intraFontPrint(fuente,x,y,s);
}

const char *cats[]={"New Releases","Downloadable Games","UMD Legacy",
 "PS one Classics","Demos","Media","Themes & Wallpapers","View All"};
const char *nuevo[]={"Everyday Shooter","Super Stardust Portable",
 "Brain Challenge","Archer Maclean's Mercury","Ben 10 Alien Force Trailer"};
const char *nuevo_mb[]={"47 MB Required","76 MB Required",
 "48 MB Required","216 MB Required","2.68 MB"};
const char *top10[]={"flOw","echochrome PSP","Beats",
 "PQ: Practical Intelligence","Guilty Gear Judgment","Puzzle Quest",
 "Field Commander","Jeanne d'Arc","WTF: work time fun","Cube"};
unsigned int colores[]={RGB(220,60,60),RGB(60,180,80),RGB(240,180,40),
 RGB(160,80,220),RGB(40,160,220),RGB(230,120,40),RGB(80,80,200),
 RGB(200,60,140),RGB(100,200,180),RGB(180,180,60)};

void dibujar(int cat,int item,int zona){
 degradado(RGB(0,70,160),RGB(0,25,80));

 texto(10,22,0.85f,BLANCO,"PlayStation.Store");
 const char *iconos[]={"Casa","Buscar","Descargas","Carrito"};
 for(int i=0;i<4;i++){
  float x=300+i*44;
  rect(x,6,40,20,RGB(0,50,120));
  rect(x,6,40,2,RGB(120,190,255));
  texto(x+3,20,0.45f,BLANCO,iconos[i]);
 }

 for(int i=0;i<8;i++){
  float y=36+i*27;
  unsigned int c=(i==cat)?RGB(40,140,230):RGB(0,85,180);
  if(i==cat && zona==0) rect(6,y-2,146,24,BLANCO);
  rect(8,y,142,20,c);
  rect(8,y,142,3,RGB(150,210,255));
  texto(14,y+14,0.55f,BLANCO,cats[i]);
 }

 rect(158,36,150,62,RGB(30,30,90));
 texto(166,58,0.8f,BLANCO,"SOCOM");
 texto(166,76,0.6f,CELESTE,"COMBAT OPS");
 rect(312,36,76,62,RGB(20,140,60));
 texto(318,58,0.55f,BLANCO,"SUPER");
 texto(318,74,0.55f,BLANCO,"STARDUST");
 rect(392,36,80,62,RGB(25,25,35));
 texto(398,58,0.6f,RGB(255,220,60),"BATMAN");
 texto(398,76,0.6f,BLANCO,"LEGO");

 rect(158,104,314,142,RGB(0,35,95));
 texto(166,118,0.6f,BLANCO,"WHAT'S NEW");
 for(int i=0;i<5;i++){
  float y=124+i*15;
  if(zona==1 && item==i) rect(162,y-10,306,14,RGB(40,140,230));
  rect(166,y-9,10,10,colores[i]);
  texto(182,y,0.5f,CELESTE,"12/03");
  texto(214,y,0.5f,BLANCO,nuevo[i]);
  texto(400,y,0.45f,CELESTE,nuevo_mb[i]);
 }
 texto(166,212,0.6f,BLANCO,"TOP 10");
 for(int i=0;i<5;i++){
  float y=226+i*0;
  (void)y;
  float yy=226;
  int a=i, b=i+5;
  if(zona==1 && item==5+a) rect(162,yy-10,150,14,RGB(40,140,230));
  if(zona==1 && item==5+b) rect(318,yy-10,150,14,RGB(40,140,230));
  char num[4]; num[0]='0'+((a+1)%10); num[1]='.'; num[2]=0;
  if(a==9){num[0]='1';num[1]='0';num[2]='.';num[3]=0;}
  texto(166,yy,0.5f,CELESTE,num);
  texto(184,yy,0.45f,BLANCO,top10[a]);
  break;
 }
 for(int i=0;i<10;i++){
  float x=(i<5)?166:322;
  float y=226+(i%5)*0;
  (void)x; (void)y;
 }
 /* TOP 10 en dos columnas, filas compactas */
 for(int i=0;i<10;i++){
  float x=(i<5)?162:318;
  float y=218+(i%5)*6;
  (void)x; (void)y;
 }

 texto(10,266,0.5f,BLANCO,"X  Entrar      O  Volver");
 texto(330,266,0.5f,CELESTE,"SELECT  Privacy Policy  |  Terms");
}

int main(void){
 setup_callbacks();
 sceCtrlSetSamplingCycle(0);
 sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

 sceGuInit();
 sceGuStart(GU_DIRECT,lista);
 sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);
 sceGuDispBuffer(480,272,(void*)0x88000,512);
 sceGuDepthBuffer((void*)0x110000,512);
 sceGuOffset(2048-240,2048-136);
 sceGuViewport(2048,2048,480,272);
 sceGuScissor(0,0,480,272);
 sceGuEnable(GU_SCISSOR_TEST);
 sceGuDepthFunc(GU_GEQUAL);
 sceGuEnable(GU_DEPTH_TEST);
 sceGuFrontFace(GU_CW);
 sceGuShadeModel(GU_SMOOTH);
 sceGuDisable(GU_CULL_FACE);
 sceGuDisable(GU_TEXTURE_2D);
 sceGuFinish();
 sceGuSync(0,0);
 sceDisplayWaitVblankStart();
 sceGuDisplay(GU_TRUE);

 intraFontInit();
 fuente=intraFontLoad("flash0:/font/ltn8.pgf",0);
 if(!fuente) fuente=intraFontLoad("flash0:/font/ltn0.pgf",0);

 int cat=0,item=0,zona=0;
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

  sceGuStart(GU_DIRECT,lista);
  sceGuClearColor(RGB(0,40,100));
  sceGuClearDepth(0);
  sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
  if(fuente) dibujar(cat,item,zona);
  sceGuFinish();
  sceGuSync(0,0);
  sceDisplayWaitVblankStart();
  sceGuSwapBuffers();
 }
 return 0;
}
