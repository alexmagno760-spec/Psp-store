#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <intraFont.h>
#include <string.h>
#include <stdio.h>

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

void estado_solido(void){
 sceGuDisable(GU_TEXTURE_2D);
 sceGuDisable(GU_ALPHA_TEST);
 sceGuDisable(GU_BLEND);
 sceGuDisable(GU_CULL_FACE);
 sceGuDisable(GU_DEPTH_TEST);
 sceGuDisable(GU_STENCIL_TEST);
 sceGuDisable(GU_LIGHTING);
 sceGuDisable(GU_FOG);
 sceGuDisable(GU_CLIP_PLANES);
 sceGuFrontFace(GU_CW);
 sceGuShadeModel(GU_SMOOTH);
}
void rect(float x,float y,float w,float h,unsigned int c){
 Vertice *v=(Vertice*)sceGuGetMemory(6*sizeof(Vertice));
 v[0].color=c; v[0].x=x;   v[0].y=y;   v[0].z=0;
 v[1].color=c; v[1].x=x+w; v[1].y=y;   v[1].z=0;
 v[2].color=c; v[2].x=x;   v[2].y=y+h; v[2].z=0;
 v[3].color=c; v[3].x=x+w; v[3].y=y;   v[3].z=0;
 v[4].color=c; v[4].x=x+w; v[4].y=y+h; v[4].z=0;
 v[5].color=c; v[5].x=x;   v[5].y=y+h; v[5].z=0;
 sceGuDrawArray(GU_TRIANGLES,
  GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,6,0,v);
}
void degradado(unsigned int arriba,unsigned int abajo){
 Vertice *v=(Vertice*)sceGuGetMemory(6*sizeof(Vertice));
 v[0].color=arriba; v[0].x=0;   v[0].y=0;   v[0].z=0;
 v[1].color=arriba; v[1].x=480; v[1].y=0;   v[1].z=0;
 v[2].color=abajo;  v[2].x=0;   v[2].y=272; v[2].z=0;
 v[3].color=arriba; v[3].x=480; v[3].y=0;   v[3].z=0;
 v[4].color=abajo;  v[4].x=480; v[4].y=272; v[4].z=0;
 v[5].color=abajo;  v[5].x=0;   v[5].y=272; v[5].z=0;
 sceGuDrawArray(GU_TRIANGLES,
  GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,6,0,v);
}

typedef struct { float x,y,tam; unsigned int c; char s[64]; } TextoCola;
TextoCola cola[220];
int cola_n=0;
intraFont *fuente;
void texto(float x,float y,float tam,unsigned int c,const char *s){
 if(cola_n>=220) return;
 cola[cola_n].x=x; cola[cola_n].y=y;
 cola[cola_n].tam=tam; cola[cola_n].c=c;
 strncpy(cola[cola_n].s,s,63); cola[cola_n].s[63]=0;
 cola_n++;
}
void dibujar_textos(void){
 sceGuEnable(GU_BLEND);
 sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
 sceGuEnable(GU_ALPHA_TEST);
 sceGuAlphaFunc(GU_GREATER,0,0xff);
 for(int i=0;i<cola_n;i++){
  intraFontSetStyle(fuente,cola[i].tam,cola[i].c,0,0,0);
  intraFontPrint(fuente,cola[i].x,cola[i].y,cola[i].s);
 }
 cola_n=0;
}

const char *cats[]={"New Releases","Downloadable Games","UMD Legacy",
 "PS one Classics","Demos","Media","Themes & Wallpapers","View All"};
const char *nuevo[]={"Everyday Shooter","Super Stardust Portable",
 "Brain Challenge","Archer Maclean's Mercury","Ben 10 Alien Force Trailer"};
const char *nuevo_mb[]={"47 MB","76 MB","48 MB","216 MB","2.68 MB"};
const char *top10[]={"flOw","echochrome PSP","Beats","PQ Intelligence",
 "Guilty Gear Judgment","Puzzle Quest","Field Commander",
 "Jeanne d'Arc","WTF: work time fun","Cube"};
unsigned int colores[]={RGB(220,60,60),RGB(60,180,80),RGB(240,180,40),
 RGB(160,80,220),RGB(40,160,220),RGB(230,120,40),RGB(80,80,200),
 RGB(200,60,140),RGB(100,200,180)};

const char *juegos[8][9]={
 {"Everyday Shooter","Super Stardust","Brain Challenge","Mercury",
  "SOCOM Combat Ops","LEGO Batman","flOw","echochrome","Beats"},
 {"flOw","echochrome","Beats","PQ Intelligence","Puzzle Quest",
  "Cube","Everyday Shooter","Super Stardust","Brain Challenge"},
 {"God of War","GTA Vice City","Patapon 2","LittleBigPlanet",
  "Gran Turismo","Tekken 6","Jeanne d'Arc","Field Commander","WTF"},
 {"2Xtreme","Cool Boarders","Crash Bandicoot","Destruction Derby",
  "Hot Shots Golf 2","Jet Moto","MediEvil","Syphon Filter","Tekken 2"},
 {"Ape Escape Demo","Daxter Demo","God of War Demo","Killzone Demo",
  "LocoRoco Demo","Patapon Demo","Syphon Filter Demo","Wipeout Demo","echochrome Demo"},
 {"Ben 10 Trailer","SOCOM Trailer","LEGO Batman Trailer","E3 2008 Video",
  "PSP Go Video","Patapon Video","God of War Video","flOw Video","Beats Video"},
 {"Tema Azul PSN","Tema Negro","Tema God of War","Tema Patapon",
  "Fondo Olas","Fondo Espacio","Fondo Retro","Tema flOw","Tema echochrome"},
 {"2Xtreme","flOw","God of War","Patapon 2","Tekken 2",
  "LocoRoco Demo","Brain Challenge","Cube","MediEvil"}
};
const char *precios[8]={
 "$9.99","$7.99","$19.99","$5.99","GRATIS","GRATIS","$1.99","$5.99"
};

void portada(float x,float y,float w,float h,int i,const char *nombre){
 rect(x,y,w,h,colores[i%9]);
 rect(x,y,w,10,RGB(255,255,255));
 rect(x,y+h-8,w,8,RGB(20,20,30));
 char inicial[2]; inicial[0]=nombre[0]; inicial[1]=0;
 texto(x+w/2-8,y+h/2+12,1.0f,BLANCO,inicial);
}
void cabecera(void){
 texto(10,22,0.85f,BLANCO,"PlayStation.Store");
 const char *iconos[]={"Casa","Buscar","Descargas","Carrito"};
 for(int i=0;i<4;i++){
  float x=286+i*48;
  rect(x,6,44,20,RGB(0,50,120));
  rect(x,6,44,2,RGB(120,190,255));
  texto(x+3,20,0.38f,BLANCO,iconos[i]);
 }
}
void pie(const char *s){
 texto(10,266,0.5f,BLANCO,s);
 texto(330,266,0.5f,CELESTE,"SELECT  Privacy  |  Terms");
}

void pantalla_inicio(int cat,int item,int zona){
 degradado(RGB(0,90,190),RGB(0,25,80));
 cabecera();
 for(int i=0;i<8;i++){
  float y=34+i*26;
  unsigned int c=(i==cat)?RGB(40,140,230):RGB(0,85,180);
  if(i==cat && zona==0) rect(6,y-2,146,23,BLANCO);
  rect(8,y,142,19,c);
  rect(8,y,142,3,RGB(150,210,255));
  texto(14,y+13,0.52f,BLANCO,cats[i]);
 }
 rect(158,34,150,52,RGB(30,30,90));
 texto(166,55,0.8f,BLANCO,"SOCOM");
 texto(166,73,0.6f,CELESTE,"COMBAT OPS");
 rect(312,34,76,52,RGB(20,140,60));
 texto(318,55,0.55f,BLANCO,"SUPER");
 texto(318,71,0.55f,BLANCO,"STARDUST");
 rect(392,34,80,52,RGB(25,25,35));
 texto(398,55,0.6f,RGB(255,220,60),"BATMAN");
 texto(398,73,0.6f,BLANCO,"LEGO");
 rect(158,92,314,160,RGB(0,35,95));
 texto(166,106,0.6f,BLANCO,"WHAT'S NEW");
 for(int i=0;i<5;i++){
  float y=119+i*13;
  if(zona==1 && item==i) rect(162,y-9,306,12,RGB(40,140,230));
  rect(166,y-8,8,8,colores[i]);
  texto(179,y,0.46f,CELESTE,"12/03");
  texto(214,y,0.46f,BLANCO,nuevo[i]);
  texto(438,y,0.43f,CELESTE,nuevo_mb[i]);
 }
 texto(166,196,0.6f,BLANCO,"TOP 10");
 for(int i=0;i<10;i++){
  float x=(i<5)?162:318;
  float y=209+(i%5)*11;
  if(zona==1 && item==5+i) rect(x,y-8,150,11,RGB(40,140,230));
  char num[8]; snprintf(num,sizeof(num),"%d.",i+1);
  texto(x+4,y,0.46f,CELESTE,num);
  texto(x+24,y,0.44f,BLANCO,top10[i]);
 }
 pie("X  Entrar      O  Volver");
}

void pantalla_grilla(int cat,int sel){
 degradado(RGB(0,90,190),RGB(0,25,80));
 cabecera();
 rect(8,34,140,218,RGB(0,45,110));
 texto(16,52,0.62f,BLANCO,cats[cat]);
 portada(28,64,100,100,sel,juegos[cat][sel]);
 texto(16,186,0.55f,BLANCO,juegos[cat][sel]);
 texto(16,206,0.6f,CELESTE,precios[cat]);
 texto(16,226,0.45f,CELESTE,"12/03/2008");
 texto(16,242,0.45f,CELESTE,"Descarga digital");
 for(int i=0;i<9;i++){
  float x=156+(i%3)*106;
  float y=34+(i/3)*74;
  if(i==sel) rect(x-3,y-3,106,72,BLANCO);
  rect(x,y,100,66,RGB(0,45,110));
  portada(x+6,y+5,88,42,i,juegos[cat][i]);
  texto(x+8,y+60,0.42f,BLANCO,juegos[cat][i]);
 }
 pie("X  Ver juego      O  Volver");
}

void pantalla_ficha(int cat,int sel){
 degradado(RGB(0,90,190),RGB(0,25,80));
 cabecera();
 rect(8,34,170,218,RGB(0,45,110));
 portada(33,48,120,120,sel,juegos[cat][sel]);
 texto(16,190,0.62f,BLANCO,juegos[cat][sel]);
 texto(16,210,0.55f,CELESTE,precios[cat]);
 rect(16,220,70,22,RGB(40,140,230));
 texto(30,235,0.55f,BLANCO,"Comprar");
 rect(186,34,286,218,RGB(0,35,95));
 texto(196,56,0.65f,BLANCO,juegos[cat][sel]);
 texto(196,78,0.5f,CELESTE,"Fecha: 12/03/2008");
 texto(196,96,0.5f,CELESTE,"Tamano: 47 MB Required");
 texto(196,114,0.5f,CELESTE,"Categoria:");
 texto(262,114,0.5f,BLANCO,cats[cat]);
 texto(196,142,0.52f,BLANCO,"Revive este clasico en tu PSP.");
 texto(196,160,0.52f,BLANCO,"Descargalo y juegalo donde quieras,");
 texto(196,178,0.52f,BLANCO,"sin disco y sin esperar.");
 texto(196,206,0.5f,CELESTE,"Jugadores: 1");
 texto(196,224,0.5f,CELESTE,"Idioma: Ingles");
 pie("X  Comprar      O  Volver");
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
 estado_solido();
 sceGuFinish(); sceGuSync(0,0);
 sceDisplayWaitVblankStart();
 sceGuDisplay(GU_TRUE);

 intraFontInit();
 fuente=intraFontLoad("flash0:/font/ltn0.pgf",0);
 if(!fuente) fuente=intraFontLoad("flash0:/font/ltn8.pgf",0);

 int pantalla=0,cat=0,item=0,zona=0,sel=0;
 unsigned int antes=0;
 while(1){
  SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
  unsigned int t=pad.Buttons & ~antes; antes=pad.Buttons;
  if(pantalla==0){
   if(t & PSP_CTRL_UP){
    if(zona==0 && cat>0) cat--;
    if(zona==1 && item>0) item--;
   }
   if(t & PSP_CTRL_DOWN){
    if(zona==0 && cat<7) cat++;
    if(zona==1 && item<14) item++;
   }
   if(t & PSP_CTRL_RIGHT) zona=1;
   if(t & PSP_CTRL_LEFT) zona=0;
   if(t & PSP_CTRL_CROSS){
    if(zona==0){ sel=0; pantalla=1; }
    else { sel=item%9; pantalla=2; }
   }
  } else if(pantalla==1){
   if(t & PSP_CTRL_LEFT  && sel%3>0) sel--;
   if(t & PSP_CTRL_RIGHT && sel%3<2) sel++;
   if(t & PSP_CTRL_UP    && sel>=3) sel-=3;
   if(t & PSP_CTRL_DOWN  && sel<6) sel+=3;
   if(t & PSP_CTRL_CROSS) pantalla=2;
   if(t & PSP_CTRL_CIRCLE) pantalla=0;
  } else {
   if(t & PSP_CTRL_CIRCLE) pantalla=1;
  }
  sceGuStart(GU_DIRECT,lista);
  sceGuClearColor(RGB(0,40,100));
  sceGuClearDepth(0);
  sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
  estado_solido();
  cola_n=0;
  if(fuente){
   if(pantalla==0) pantalla_inicio(cat,item,zona);
   else if(pantalla==1) pantalla_grilla(cat,sel);
   else pantalla_ficha(cat,sel);
   dibujar_textos();
  }
  sceGuFinish(); sceGuSync(0,0);
  sceDisplayWaitVblankStart();
  sceGuSwapBuffers();
 }
 return 0;
}
