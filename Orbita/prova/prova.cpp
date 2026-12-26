#define ENABLE_APP_ORBITA
#include "../APP_ORBITA.h"
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
double foldd(double x,double f){double v=fmod(fmod(x*(1+4*f)+1,4)+4,4);return v<2?v-1:3-v;}
Orbita mk(int f,int p=-6976){Orbita a;a.Start();a.Restore({int16_t(p),int8_t(f),0});return a;}
int main(){
 double err=0,inc=ComputePhaseIncrement(-6976)/4294967296.0;int mx=0;
 for(int f=0;f<=100;f++){Orbita a=mk(f);double ph=0;
  for(int i=0;i<50000;i++){a.Controller();ph+=inc;double x=foldd(cos(2*M_PI*ph),f/100.),y=foldd(sin(2*M_PI*ph),f/100.);
   err=std::max({err,fabs(a.out[0]/4608.-x),fabs(a.out[1]/4608.-y)});mx=std::max({mx,abs(a.out[0]),abs(a.out[1])});if(i%700==0)a.View();}}
 printf("errore massimo %.4f, uscita massima %.3f V\n",err,mx/1536.);
 ok(err<0.02,"onde uguali al prototipo, folder 0-100%");ok(mx<=4608,"uscite A e B entro 3 V");
 for(int p=-15360;p<=4608;p+=64){Orbita a=mk(100,p);a.View();}
 ok(!oob,"disegno e scritte sempre dentro lo schermo");
 {double e=0;for(int f:{0,30,100}){Orbita a=mk(f);double ph=0;for(int i=0;i<166670;i++){a.Controller();ph+=inc;
  e=std::max({e,fabs(a.out[2]/4608.-cos(2*M_PI*ph)),fabs(a.out[3]/4608.-sin(2*M_PI*ph))});if(!f&&(abs(a.out[0]-a.out[2])>1||abs(a.out[1]-a.out[3])>1))e=9;}}
  printf("C e D: errore %.4f\n",e);ok(e<0.01,"C e D restano pulite con folder a 0, 30 e 100%");}
 {Orbita a=mk(0);for(int i=0;i<9999;i++)a.Controller();a.ck[0]=1;a.Controller();ok(a.out[0]>4590&&abs(a.out[1])<30&&a.out[2]>4590&&abs(a.out[3])<30,"TR1 riporta la pallina all'inizio");}
 {Orbita a=mk(0);int n=0,pr=0;for(int i=0;i<8000*12;i++){a.ck[1]=i%8000==0;a.Controller();if(i>16000&&pr<0&&a.out[1]>=0)n++;pr=a.out[1];}a.View();
  ok(n==9||n==10,"TR2: un giro per clock");a.ck[1]=0;for(int i=0;i<16667*9;i++)a.Controller();int o=a.out[1];for(int i=0;i<5000;i++)a.Controller();ok(a.out[1]!=o,"senza clock torna libero");}
 {ORBITA_init();for(int i=0;i<42;i++)ORBITA_handleEncoderEvent({UI::EVENT_ENCODER,OC::CONTROL_ENCODER_R,1});for(int i=0;i<9;i++)ORBITA_handleEncoderEvent({UI::EVENT_ENCODER,OC::CONTROL_ENCODER_L,-1});
  char b[8]={},c[8]={};size_t n=ORBITA_save(b);orbita_instance.Restore({0,0,0});ORBITA_restore(b);ORBITA_save(c);ok(n==ORBITA_storageSize()&&!memcmp(b,c,n)&&b[2]==42,"encoder, salvataggio e ricarica");}
 {Orbita a=mk(50);for(int s:{-99999,99999}){a.in[0]=a.in[1]=s;for(int i=0;i<9;i++)a.Controller();a.View();}ok(!oob,"CV estremi senza errori");}
 FILE*F=fopen("schermi.pgm","wb");const int S=5;fprintf(F,"P5 %d %d 255\n",(128*2+4)*S,(64*2+4)*S);static bool all[132][260],gr[132][260];int fs[]={0,25,60,100};
 for(int y=0;y<132;y++)for(int x=0;x<260;x++)gr[y][x]=(y>=64&&y<68)||(x>=128&&x<132);
 for(int k=0;k<4;k++){Orbita a=mk(fs[k],k==3?-13000:-6976);for(int i=0;i<16000;i++)a.Controller();memset(scr,0,sizeof scr);a.View();for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/2)][x+132*(k%2)]=scr[y][x];}
 for(int y=0;y<132*S;y++)for(int x=0;x<260*S;x++)fputc(gr[y/S][x/S]?90:all[y/S][x/S]?255:0,F);fclose(F);
 return bad;}
