#define ENABLE_APP_OPERATORI
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_OPERATORI.h"
#undef private
#include "casi.h"
// Uso: prova suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using V=Operatori;
void run(V&a,int n){while(n-->0)a.Controller();}
void set4(V&a,int v,int r,int b,int h,int loop=0,int oct=2,int par=0){a.Restore({(uint8_t)v,(uint8_t)r,(uint8_t)b,(uint8_t)h,(uint8_t)oct,(uint8_t)(par<<1|loop)});}
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void view(V&a){memset(scr,0,sizeof scr);a.View();}
double hz(V&a,int ch,double sec){int z=0,p=a.out[ch];for(int i=0;i<16667*sec;i++){a.Controller();if(a.out[ch]>=0&&p<0)z++;p=a.out[ch];}return z/sec;}
int corner(){int t=0;for(int y=0;y<5;y++)for(int x=0;x<30;x++)t+=scr[y][x];return t;}
int main(int c,char**v){
 if(c>2){auto R=rd<float>(v[1]);auto Y=rd<uint8_t>(v[2]);size_t f=0,s=0;bool g=true,gs=true;int k=0;
  for(auto&q:CASI){V a;set4(a,q[0],q[1],q[2],q[3],q[4]);if(q[3])a.Strike(a.Position(V::COLPO));double e=0,p=0;for(int i=0;i<3000;i++){a.Tick(q[5]);for(int o=0;o<4;o++){double r=R[f++],d=a.out[o]/4608.-r;p+=r*r;e+=d*d;}}
   double db=10*log10(e/(p+1e-9));a.roll=uint32_t(.06*16777216.);view(a);int miss=0,on=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool w=Y[s++];on+=w;if(w!=scr[y][x]){bool near=false;for(int i=-1;i<2;i++){int X=x+i;if(X<0||X>127)continue;near|=w?scr[y][X]:(bool)Y[(s-1)-x+X];}miss+=!near;}}
   printf("  caso %2d: scarto %4.0f dB, pixel lontani %d su %d\n",k++,db,miss,on);g&=db<-50;gs&=miss<=on/50&&on>0;}
  ok(g&&f==R.size(),"il suono e' quello del prototipo");ok(gs&&s==Y.size(),"lo schermo e' quello del prototipo");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;for(int o=0;o<=5;o++){V a;set4(a,0,7,0,0,0,o);run(a,200);double w=16.3516*pow(2,o)*1.00006,m=hz(a,0,20),cc=1200*log2(m/w);printf("  C%d: %.2f Hz (%.1f cent)\n",o,m,cc);g&=fabs(cc)<(o<2?6:3);}ok(g,"ottave intonate");
  V b;b.in[0]=1536;run(b,300);ok(fabs(1200*log2(hz(b,0,20)/130.81))<3,"CV1: un volt, un'ottava");
  V d;run(d,200);double A=hz(d,0,10),B=hz(d,1,10),L=hz(d,3,10);ok(fabs(B/A-2)<.01&&fabs(A/L-2)<.01,"B segue il rapporto, D sta un'ottava sotto A");
  bool h=true;for(int r=0;r<16;r++){V e;set4(e,0,r,0,0);run(e,200);double x=hz(e,1,10)/hz(e,0,10);h&=fabs(x/atof(V::kLabel[r])-1)<.012;}ok(h,"i 16 rapporti sono quelli scritti");}
 {bool g=true;const int to[4]={-1,V::VICINO,V::RAPPORTO,V::RITORNO};for(int c=1;c<4;c++)for(int p=0;p<4;p++)for(int s:{-1,1}){V a,b;set4(a,50,7,50,50,0,2,p);set4(b,50,7,50,50,0,2,p);a.in[c]=s*2000;a.Controller();b.Controller();for(int i=0;i<4;i++){int d=a.now[i]-b.now[i];g&=i==to[c]?abs(d-s*7111)<3:d==0;}}ok(g,"CV2 Vicino, CV3 Rapporto, CV4 Ritorno: ognuno solo il suo, su e giu'");
  V a;set4(a,0,0,0,0);for(int i=1;i<4;i++)a.in[i]=9216;run(a,2000);ok(a.now[0]==32768&&a.ratio==15&&a.now[2]==32768&&a.closeness>>15>=32766,"tre CV insieme, fino in fondo alla corsa");
  V e;int n=0,p=-1;for(int i=0;i<20000;i++){e.in[2]=307+(rand()%61-30);e.Controller();if(p>=0&&e.ratio!=p)n++;p=e.ratio;}ok(n<=1,"un CV fermo sul confine non fa ballare il rapporto");}
 {V a;set4(a,10,5,0,80);run(a,3000);int k0=a.closeness>>15;a.ck[0]=1;a.Controller();a.ck[0]=0;int top=0,at=0;for(int i=0;i<16667;i++){a.Controller();if((a.closeness>>15)>top){top=a.closeness>>15;at=i;}}printf("  colpo: da %d a %d in %.1f ms, dopo 1 s %d\n",k0*100/32768,top*100/32768,at/16.667,(a.closeness>>15)*100/32768);ok(top>.75*32768&&at<200&&abs((a.closeness>>15)-k0)<400,"TR1: le lettere si scontrano e tornano al loro posto");
  V b;set4(b,10,5,0,0);run(b,3000);int k=b.closeness;b.ck[0]=1;run(b,1);b.ck[0]=0;run(b,300);ok(b.closeness==k,"Colpo a zero: TR1 non fa niente");
  V d;set4(d,60,7,30,0);run(d,777);d.ck[1]=1;d.Controller();ok(d.phase_a<2e7&&d.phase_b<4e7,"TR2 rimette in fase le due lettere");}
 {OPERATORI_init();auto e=[](int c,int v){OPERATORI_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){OPERATORI_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=operatori_instance;auto s=a.Save();run(a,5);ok(!s.near&&s.ratio==7&&!s.back&&!s.hit,"parte da due sinusoidi pulite");view(a);int t0=corner();
  for(int i=0;i<60;i++)e(OC::CONTROL_ENCODER_R,3);e(OC::CONTROL_ENCODER_L,-1);for(int i=0;i<5;i++)e(OC::CONTROL_ENCODER_R,1);b(OC::CONTROL_BUTTON_R);b(OC::CONTROL_BUTTON_UP);b(OC::CONTROL_BUTTON_UP);b(OC::CONTROL_BUTTON_DOWN);s=a.Save();ok(s.near==100&&s.hit==25&&s.octave==3&&s.mode==7,"encoder e pulsanti");
  view(a);int t1=corner();run(a,41700);view(a);int t2=corner();ok(!t0&&t1&&!t2,"scritte solo quando tocchi, poi spariscono");
  V q;run(q,100);b(OC::CONTROL_BUTTON_L);ok(a.rising&&a.strike_force==32768,"encoder sinistro premuto: un colpo a mano");
  char x[8],y[8];size_t n=OPERATORI_save(x);a.Restore({255,255,255,255,255,255});s=a.Save();ok(s.near==100&&s.ratio==15&&s.back==100&&s.hit==100&&s.octave==5,"dati rovinati nei limiti");OPERATORI_restore(x);OPERATORI_save(y);printf("  byte salvati: %zu\n",n);ok(!memcmp(x,y,n),"salva e ricarica");}
 {V a;int m=0;for(int i=0;i<40000;i++){for(int k=0;k<4;k++)a.ck[k]=rand()%5==0;a.in[0]=rand()%16000-6000;for(int k=1;k<4;k++)a.in[k]=rand()%20000-9000;a.Controller();run(a,rand()%30);if(rand()%3==0){a.TurnValue(rand()%2?1:-1);if(rand()%4==0)a.TurnParameter(1);if(rand()%9==0)a.ToggleTangle();if(rand()%9==0)a.ShiftOctave(rand()%2?1:-1);if(rand()%9==0)a.StrikeByHand();}if(i%40==0)view(a);for(int k=0;k<4;k++)m=max(m,abs(a.out[k]));}printf("  uscite al massimo %.3f V\n",m/1536.);ok(!oob&&m<=4608,"40000 mosse a caso: uscite entro 3 V, schermo nei bordi");}
 printf("memoria: %zu byte\n",sizeof(V)-sizeof(HSApplication));
 FILE*F=fopen("schermi.pgm","wb");const int K=3;fprintf(F,"P5 %d %d 255\n",392*K,132*K);static bool all[132][392];int P[6][5]={{0,7,0,0,0},{34,7,0,0,0},{50,7,0,0,0},{66,7,0,0,0},{84,7,0,0,0},{56,3,30,0,0}};
 for(int k=0;k<6;k++){V a;set4(a,P[k][0],P[k][1],P[k][2],P[k][3],P[k][4]);run(a,1500);a.roll=uint32_t(.05*16777216.);if(k==5)a.Show(V::TEXT_VALUE);view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/3)][x+132*(k%3)]=scr[y][x];}
 for(int y=0;y<132*K;y++)for(int x=0;x<392*K;x++){int Y=y/K,X=x/K;fputc((Y>=64&&Y<68)||X%132>=128?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
