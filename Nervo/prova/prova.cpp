#define ENABLE_APP_NERVO
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo la corda da dentro
#include "../APP_NERVO.h"
#undef private
// Uso: prova corda_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using V=Nervo;
void run(V&a,int n){while(n-->0)a.Controller();}
void trig(V&a,int c,int w=0){a.ck[c]=1;a.Controller();a.ck[c]=0;run(a,w);}
int level(V&a){int m=0;for(int i=0;i<128;i++)m=max(m,abs(a.At(i)));return m;}
int vmax(V&a){int m=0;for(int k=0;k<4;k++)m=max(m,abs(a.out[k]));return m;}
void set3(V&a,int t,int f,int p){a.Restore({(uint8_t)t,(uint8_t)f,(uint8_t)p});}
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void pluck(V&a,int bit){a.waiting|=bit;a.NextPluck();while(a.job!=V::NONE){a.WorkOnPluck();}}
void view(V&a){memset(scr,0,sizeof scr);a.View();}
int main(int c,char**v){
 if(c>2){auto R=rd<float>(v[1]);auto Y=rd<uint8_t>(v[2]);int C[7][3]={{45,35,20},{0,0,50},{100,0,5},{100,100,95},{70,60,35},{20,20,0},{60,10,100}};size_t f=0,s=0;double w=0;int wy=0;
  for(auto&q:C){V a;set3(a,q[0],q[1],q[2]);double wc=0;for(int n=0;n<3000;n++){auto still=[&](int b){uint32_t p=a.phase;a.phase=0;a.in[0]=0;a.waiting|=b;a.NextPluck();while(a.job!=V::NONE){int t=a.job_step;(void)t;uint32_t z=a.phase;a.WorkOnPluck();if(a.job==V::NONE)a.phase=z;}a.phase=p;};
    if(n==0||n==37)still(1);if(n==100||n==130||n==1000)still(2);
    if(n%10==0)for(int p:V::kPickup)wc=max(wc,fabs(a.At(p)/16384.-R[f++]));
    if(n%250==200){view(a);for(int x=0;x<128;x++){int A=64,B=0;for(int y=0;y<64;y++)if(scr[y][x]){A=min(A,y);B=y;}wy=max(wy,max(abs(A-Y[s]),abs(B-Y[s+1])));s+=2;}}
    a.Step(a.Bounce(q[0]*10,q[1]*10));}
   w=max(w,wc);}
  printf("differenza massima dal prototipo: %.4f (%.0f mV), schermo %d pixel\n",w,w*3000,wy);ok(f==R.size()&&s==Y.size()&&w<.01&&wy<=2,"la corda si muove come nel prototipo, 21000 passi");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;for(int p:{0,20,50,90}){V a;set3(a,45,35,p);trig(a,0,16);int pk=constrain((p*1270+500)/1000,4,123);for(int k=0;k<4;k++){int i=V::kPickup[k];double e=3*1536*(i<pk?(double)i/pk:(127.-i)/(127-pk));g&=fabs(a.out[k]-e)<140;}}ok(g,"attacco: in 1 ms le quattro uscite sono al loro posto");}
 {V a,b;set3(a,45,35,20);set3(b,45,35,20);trig(a,0,20);trig(b,1,20);ok(a.At(25)>15000&&b.At(102)<-15000,"TR2 pizzica al contrario, dal lato opposto");}
 {bool g=true;for(int t:{0,45,100})for(int f:{0,35,100}){V a;set3(a,t,f,20);trig(a,0);double want=12*pow(80,-f/100.);double T=0;run(a,300);while(level(a)>160&&T<60){run(a,1667);T+=.1;}printf("  tensione %3d freno %3d: spenta (1%%) dopo %.1f s, scelta %.2f s\n",t,f,T,want);g&=T<want*1.6+3.5;run(a,16667*30);g&=level(a)==0&&vmax(a)==0;}ok(g,"si spegne sempre, fino a zero esatto");}
 {bool g=true;for(int t:{0,45,100}){V a;set3(a,t,0,40);trig(a,0,5000);trig(a,2,16667*4/100);g&=vmax(a)<10;trig(a,0,30);g&=vmax(a)>3000;}ok(g,"TR3 ferma la corda in 40 ms a ogni tensione, poi si ripizzica subito");}
 {V a;set3(a,45,0,40);trig(a,0,5000);a.ck[0]=a.ck[2]=1;a.Controller();a.ck[0]=a.ck[2]=0;run(a,30);ok(vmax(a)>2000,"mano e colpo insieme: il colpo si sente");}
 {V a;for(int k:{0,1,3})a.ck[k]=1;a.Controller();for(int k:{0,1,3})a.ck[k]=0;int n=1;while(a.job!=V::NONE||a.waiting){a.Controller();n++;}printf("tre colpi insieme: pronti in %.1f ms\n",n/16.667);ok(n<60,"tre colpi nello stesso istante");}
 {V a;set3(a,0,0,50);a.in[0]=4608;trig(a,0);int z=0,p=a.out[2];for(int i=0;i<16667*4;i++){a.Controller();if((a.out[2]>0)!=(p>0))z++;p=a.out[2];}double hz=z/8.;printf("CV1 a 3 V: %.2f Hz\n",hz);ok(fabs(hz-2.12)<.3,"CV1 si somma a Tensione");
  V b;set3(b,45,35,0);b.in[1]=4608;trig(b,0,20);ok(b.peak==64,"CV2 si somma a Punto");}
 {V a;set3(a,0,0,20);trig(a,0,20);int j=0;for(int i=0;i<60000;i++){int o=a.out[0];a.Controller();j=max(j,abs(a.out[0]-o));}printf("salto massimo con la corda piu' lenta: %.1f mV\n",j/1.536);ok(j<8,"nessun gradino nelle uscite lente");}
 {NERVO_init();auto e=[](int c,int v){NERVO_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto&a=nervo_instance;e(OC::CONTROL_ENCODER_R,1);e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_R,-1);e(OC::CONTROL_ENCODER_L,1);for(int i=0;i<30;i++)e(OC::CONTROL_ENCODER_R,2);auto s=a.Save();ok(s.tension==50&&s.brake==30&&s.point==100,"encoder: Tensione 50, Freno 30, Punto fino a 100");
  view(a);bool t=scr[1][1];run(a,41700);view(a);int d=0;for(int y=0;y<14;y++)for(int x=0;x<40;x++)d+=scr[y][x];ok(t&&!d,"scritte solo quando giri, poi spariscono");NERVO_handleButtonEvent({UI::EVENT_BUTTON_PRESS,OC::CONTROL_BUTTON_R,0});run(a,30);ok(vmax(a)>2000,"premi: pizzica a mano");
  char x[8],y[8];size_t n=NERVO_save(x);a.Restore({255,255,255});s=a.Save();ok(s.tension==100&&s.brake==100&&s.point==100,"dati rovinati nei limiti");NERVO_restore(x);NERVO_save(y);printf("byte salvati: %zu\n",n);ok(!memcmp(x,y,n),"salva e ricarica");}
 {V a;int m=0,l=0;for(int i=0;i<60000;i++){for(int k=0;k<4;k++)a.ck[k]=rand()%(k==2?40:6)==0;a.in[0]=rand()%14000-5000;a.in[1]=rand()%14000-5000;a.Controller();for(int k=0;k<4;k++)a.ck[k]=0;run(a,rand()%60);if(rand()%9==0){a.TurnParameter(1);a.TurnValue(rand()%2?1:-1);}if(i%7==0)view(a);m=max(m,vmax(a));if(a.job==V::NONE)l=max(l,level(a));}printf("corda al massimo %.3f, uscite %.2f V\n",l/16384.,m/1536.);ok(!oob&&m<=4608&&l<=16384,"60000 colpi a caso: uscite entro 3 V, schermo nei bordi");}
 printf("memoria: %zu byte\n",sizeof(V)-sizeof(HSApplication));
 FILE*F=fopen("schermi.pgm","wb");const int K=4;fprintf(F,"P5 %d %d 255\n",260*K,132*K);static bool all[132][260];
 for(int k=0;k<4;k++){V a;trig(a,0,k==0?16:k==1?3000:k==2?5200:1500);if(k==3){a.TurnParameter(-1);a.TurnValue(1);trig(a,1,700);}view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/2)][x+132*(k%2)]=scr[y][x];}
 for(int y=0;y<132*K;y++)for(int x=0;x<260*K;x++){int Y=y/K,X=x/K;fputc((Y>=64&&Y<68)||(X>=128&&X<132)?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
