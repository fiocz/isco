#define ENABLE_APP_SPIGOLO
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_SPIGOLO.h"
#undef private
#include "casi.h"
// Uso: prova suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using V=Spigolo;
void run(V&a,int n){while(n-->0)a.Controller();}
void put4(V&a,int s,int t,int r,int f,int cyc=0,int oct=2,int par=0){a.Restore({(uint8_t)s,(uint8_t)t,(int8_t)r,(int8_t)f,(uint8_t)oct,(uint8_t)(par<<1|cyc)});}
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void view(V&a){memset(scr,0,sizeof scr);a.View();}
double hz(V&a,int ch,double sec){int z=0,p=a.out[ch];for(int i=0;i<16667*sec;i++){a.Controller();if(a.out[ch]>=0&&p<0)z++;p=a.out[ch];}return z/sec;}
int main(int c,char**v){
 if(c>2){auto R=rd<float>(v[1]);auto Y=rd<uint8_t>(v[2]);size_t f=0,s=0;bool g=true,gs=true;int k=0;
  for(auto&q:CASI){V a;put4(a,q[0],q[1],q[2],q[3],q[4]);double e=0,p=0;int far=0;for(int i=0;i<4000;i++){a.Tick(q[5]);for(int o=0;o<4;o++){double r=R[f++],d=a.out[o]/4608.-r;p+=r*r;if(fabs(d)>.02)far++;else e+=d*d;}}
   double db=10*log10(e/(p+1e-9));a.turned=a.drift=uint32_t(.06*4294967296.);view(a);int miss=0,on=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool w=Y[s++];on+=w;if(w!=scr[y][x]){bool near=false;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){int X=x+i,Z=y+j;if(X<0||Z<0||X>127||Z>63)continue;near|=w?scr[Z][X]:(bool)Y[(s-1)-(y*128+x)+Z*128+X];}miss+=!near;}}
   printf("  caso %2d: scarto %4.0f dB, campioni spostati %3d su 16000, pixel lontani %d su %d\n",k++,db,far,miss,on);g&=db<(abs((int)q[2])>50?-45:-60)&&far<160; /* col Giro veloce i salti possono cadere un campione prima o dopo */gs&=miss<=on/50&&on>0;}
  ok(g&&f==R.size(),"il suono e' quello del prototipo");ok(gs&&s==Y.size(),"lo schermo e' quello del prototipo");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;for(int o=0;o<=5;o++){V a;put4(a,0,0,0,0,0,o);run(a,200);double w=16.3516*pow(2,o)*1.00006,m=hz(a,1,20),cc=1200*log2(m/w);printf("  C%d: %.2f Hz (%.1f cent)\n",o,m,cc);g&=fabs(cc)<(o<2?6:3);}ok(g,"ottave intonate");
  V b;b.in[0]=1536;run(b,300);double m=hz(b,1,20);ok(fabs(1200*log2(m/130.81))<3,"CV1: un volt, un'ottava");
  V d;put4(d,16,50,100,30,0,3);run(d,200);double f=hz(d,3,10),l=hz(d,2,10);ok(fabs(f/l-2)<.01,"C sta un'ottava sotto D");}
 {V a;put4(a,16,0,0,-100);int m=0;run(a,10);for(int i=0;i<5000;i++){a.Controller();m=max(m,max(abs(a.out[0]),abs(a.out[1])));}V b;put4(b,16,0,0,-100);b.in[3]=4608;int n=0;for(int i=0;i<5000;i++){b.Controller();n=max(n,abs(b.out[0]));}printf("  Piega -100: %d mV; con 3 V in CV4: %.2f V\n",m*1000/1536,n/1536.);ok(m<=1&&n>4500&&n<=4608,"VCA: chiuso e' silenzio, 3 V in CV4 lo aprono");}
 {bool g=true;const int to[4]={-1,V::ANGOLI,V::GIRO,V::PIEGA};for(int c=1;c<4;c++)for(int p=0;p<4;p++)for(int s:{-1,1}){V a,b;put4(a,10,30,10,10,0,2,p);put4(b,10,30,10,10,0,2,p);a.in[c]=s*2000;a.Controller();b.Controller();for(int i=0;i<4;i++){int d=a.now[i]-b.now[i];g&=i==to[c]?abs(d-s*7111)<3:d==0;}}ok(g,"CV2 Angoli, CV3 Giro, CV4 Piega: ognuno solo il suo, su e giu'");
  V a;a.in[1]=9216;a.in[2]=4608;a.in[3]=4608;a.Controller();ok(a.now[0]==32768&&a.now[1]==0&&a.now[2]==32768&&a.now[3]==32768,"tre CV insieme, fino in fondo alla corsa");}
 {V a;put4(a,16,20,30,30);run(a,777);a.ck[0]=1;a.Controller();a.ck[0]=0;ok(a.phase<uint32_t(2e7)&&abs(a.out[3])<200,"TR1 riporta l'onda all'inizio");}
 {V a;put4(a,16,0,0,0,1);V b;put4(b,16,0,0,0,0);int d=0;for(int i=0;i<16667*60;i++){a.Controller();b.Controller();d=max(d,abs(a.out[0]-b.out[0]));}printf("  dopo un minuto: %d unita' di differenza\n",d);ok(d<8,"angoli interi: continuo e spezzato restano uguali");}
 {SPIGOLO_init();auto e=[](int c,int v){SPIGOLO_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){SPIGOLO_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=spigolo_instance;auto s=a.Save();run(a,5);ok(!s.sides&&!s.teeth&&!s.roll&&!s.fold,"parte dalla sinusoide");view(a);int t0=0;for(int y=0;y<8;y++)for(int x=0;x<30;x++)t0+=scr[y][x];
  for(int i=0;i<40;i++)e(OC::CONTROL_ENCODER_R,3);e(OC::CONTROL_ENCODER_L,-1);for(int i=0;i<5;i++)e(OC::CONTROL_ENCODER_R,-1);b(OC::CONTROL_BUTTON_R);b(OC::CONTROL_BUTTON_UP);b(OC::CONTROL_BUTTON_UP);b(OC::CONTROL_BUTTON_DOWN);s=a.Save();ok(s.sides==22&&s.fold==-25&&s.octave==3&&s.mode==7,"encoder e pulsanti");
  view(a);int t1=0,t2=0;for(int y=0;y<8;y++)for(int x=0;x<30;x++)t1+=scr[y][x];run(a,41700);view(a);for(int y=0;y<8;y++)for(int x=0;x<30;x++)t2+=scr[y][x];ok(!t0&&t1&&!t2,"scritte solo quando tocchi, poi spariscono");
  char x[8],y[8];size_t n=SPIGOLO_save(x);a.Restore({255,255,-128,127,255,255});s=a.Save();ok(s.sides==22&&s.teeth==100&&s.roll==-100&&s.fold==100&&s.octave==5,"dati rovinati nei limiti");SPIGOLO_restore(x);SPIGOLO_save(y);printf("  byte salvati: %zu\n",n);ok(!memcmp(x,y,n),"salva e ricarica");}
 {V a;int m=0;for(int i=0;i<40000;i++){for(int k=0;k<4;k++)a.ck[k]=rand()%5==0;a.in[0]=rand()%16000-6000;for(int k=1;k<4;k++)a.in[k]=rand()%20000-9000;a.Controller();run(a,rand()%30);if(rand()%3==0){a.TurnValue(rand()%2?1:-1);if(rand()%4==0)a.TurnParameter(1);if(rand()%9==0)a.ToggleCycle();if(rand()%9==0)a.ShiftOctave(rand()%2?1:-1);}if(i%40==0)view(a);for(int k=0;k<4;k++)m=max(m,abs(a.out[k]));}printf("  uscite al massimo %.3f V\n",m/1536.);ok(!oob&&m<=4608,"40000 mosse a caso: uscite entro 3 V, schermo nei bordi");}
 printf("memoria: %zu byte\n",sizeof(V)-sizeof(HSApplication));
 FILE*F=fopen("schermi.pgm","wb");const int K=3;fprintf(F,"P5 %d %d 255\n",392*K,132*K);static bool all[132][392];int P[6][5]={{0,0,0,0,0},{22,0,0,0,1},{14,40,0,0,1},{16,0,75,0,0},{16,0,0,20,0},{20,50,-80,-30,0}};
 for(int k=0;k<6;k++){V a;put4(a,P[k][0],P[k][1],P[k][2],P[k][3],P[k][4],2,k==5?3:0);run(a,1);a.turned=a.drift=uint32_t(.05*4294967296.);if(k==0||k==5)a.Show(V::TEXT_VALUE);if(k==1)a.Show(V::TEXT_CYCLE);view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/3)][x+132*(k%3)]=scr[y][x];}
 for(int y=0;y<132*K;y++)for(int x=0;x<392*K;x++){int Y=y/K,X=x/K;fputc((Y>=64&&Y<68)||X%132>=128?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
