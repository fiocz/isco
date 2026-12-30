#define ENABLE_APP_GRANI
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_GRANI.h"
#undef private
// Uso: prova suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using App=Grani;const int N=GRANI_CELLS;
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void wipe(){memset(grani_sound,0,N);}
void set(App&a,int p,int g,int n){int v[3]={p,g,n};for(int i=0;i<3;i++){a.value[i]=v[i];a.now[i]=((v[i]*32768+50)/100)<<8;}}
void in(double volt){OC::ADC::Fake()=lround(volt*6553.6);} // 10 V in 65536 passi, come il modulo
int busy(App&a){int t=0;for(auto&r:a.grain)for(auto&g:r)t+=g.left>0;return t;}
double hz(std::vector<double>&y){double best=0,f0=0;for(double f=60;f<1300;f+=2){double c=0,s=0;for(size_t i=0;i<y.size();i++){c+=y[i]*cos(2*M_PI*f*i/16667);s+=y[i]*sin(2*M_PI*f*i/16667);}if(c*c+s*s>best){best=c*c+s*s;f0=f;}}return f0;}
int main(int c,char**v){
 if(c>2){auto R=rd<int16_t>(v[1]);size_t f=0;const int C[6][5]={{20,60,50,2083,0},{0,0,0,500,0},{100,100,100,4000,0},{50,40,100,700,10000},{35,80,75,3000,8000},{10,20,30,900,12000}};bool g=true;
  for(auto&q:C){static App a;a=App();wipe();set(a,q[0],q[1],q[2]);a.cable=true;double e=0,p=0;
   for(int i=0;i<20000;i++){if(q[4]&&i==q[4])a.frozen=true;int x=floor((.45*sin(2*M_PI*146.83*i/16667)+.35*sin(2*M_PI*(300+i/200.)*i/16667))*(.6+.4*sin(i/3000.))*32768+.5);a.Tick(x,i%q[3]==7);for(int o=0;o<4;o++){double r=R[f++]/32767.,d=a.out[o]/4608.-r;p+=r*r;e+=d*d;}}
   double db=10*log10(e/(p+1e-9));printf("  punto %3d grana %3d nuvola %3d: scarto %.0f dB\n",q[0],q[1],q[2],db);g&=db<-30;}
  ok(g&&f==R.size(),"il suono e' quello del prototipo, grano per grano");
  FILE*F=fopen(v[2],"rb");int d=0,k=0,h[7+160];static uint8_t Y[8192];static App a;while(fread(h,sizeof h,1,F)==1){a=App();if(fread(grani_sound,N,1,F)!=1||fread(Y,8192,1,F)!=1)break;a.recorded=h[0];a.head=h[0]%N;a.ticks=100000;
    if(h[1]){a.text=h[1]-1;a.text_ticks=99;}a.value[0]=h[2];a.value[1]=h[3];a.value[2]=h[4];a.cloud_selected=h[5];a.by_hand=h[6];
    for(int i=0;i<40;i++){int*q=h+7+4*i;a.dots[i]={uint32_t(100000-q[3]),uint16_t(q[1]),uint16_t(q[2]),uint8_t(q[0]),true};}
    memset(scr,0,sizeof scr);a.View();for(int i=0;i<8192;i++)d+=(Y[i]!=0)!=scr[i/128][i%128];k++;}fclose(F);
  printf("  pixel diversi: %d su %d\n",d,k*8192);ok(k==40&&d<80&&!oob,"lo schermo e' quello del prototipo");}
 else ok(false,"mancano i dati del prototipo");
 static App a;
 for(int z=0;z<2;z++){a=App();wipe();set(a,20,90,50);std::vector<double> y[4];for(int i=0;i<66668;i++){in(2*sin(2*M_PI*300*i/16667));if(z&&i==33334)a.Freeze();a.Controller();if(i>=50000)for(int o=0;o<4;o++)y[o].push_back(a.out[o]);}
  double f[4];for(int o=0;o<4;o++)f[o]=hz(y[o]);printf("  300 Hz in CV1: %.0f %.0f %.0f %.0f\n",f[0],f[1],f[2],f[3]);ok(fabs(f[0]-300)<8&&fabs(f[1]-600)<8&&fabs(f[2]-150)<8&&fabs(f[3]-300)<8,z?"congelato: le stesse altezze":"A uguale, B ottava sopra, C ottava sotto, D uguale");}
 {double e[2];for(int z=0;z<2;z++){a=App();wipe();set(a,20,60,50);e[z]=0;for(int i=0;i<80000;i++){in(z?4:0);a.Controller();if(i>60000)for(int o:a.out)e[z]=std::max(e[z],fabs(o/1536.));}}printf("  volt in uscita con 4 V fermi: %.4f\n",e[1]);ok(e[0]==0&&e[1]<.05,"silenzio in entrata, silenzio in uscita; una tensione ferma non fa tonfi");}
 {bool g=true;for(int s=-65534;s<=65534;s+=7){int k=App::Encode(s);double t=tanh(s/32768.),r=App::Decode(k)/32767.;g&=fabs(r-t)<=.025*fabs(t)+.0002;}ok(g,"ogni livello torna com'era, entro il 2,5 per cento");}
 {bool g=true;for(int p=0;p<=100;p++){double s=.01*pow(50,p/100.)*16667;g&=fabs(App::LengthAt((p*32768+50)/100)/256.-s)<s*.0005+.02;}ok(g,"Grana va da 10 a 500 millesimi");}
 {a=App();wipe();set(a,30,50,50);bool g=true;std::vector<int8_t> m;for(int i=0;i<60000;i++){in(rand()%4-1.5);a.gt[1]=i>=30000&&i<50000;a.Controller();if(i==30000)m.assign(grani_sound,grani_sound+N);if(i==49999)g&=!memcmp(m.data(),grani_sound,N);}ok(g&&memcmp(m.data(),grani_sound,N),"TR2 alto congela, basso scioglie");
  a.gt[1]=1;a.Freeze();a.Controller();ok(!a.frozen,"encoder e TR2 insieme si annullano, come due interruttori");}
 {a=App();wipe();set(a,20,20,0);auto go=[&](int n){int s=0;for(int i=0;i<n;i++){int b=a.grain[0][0].left;a.Controller();s+=a.grain[0][0].left>b;}return s;};int w=go(16667);a.ck[0]=1;a.Controller();a.ck[0]=0;int x=go(16667);int y=0;for(int i=0;i<8;i++){a.ck[0]=1;int b=a.grain[0][0].left;a.Controller();y+=a.grain[0][0].left>b;a.ck[0]=0;y+=go(8332);}int z=go(16667*3.5)+0,q=go(16667*2);ok(w>20&&x<=1&&y==8&&z==0&&q>20,"TR1: un grano a ogni colpo; quando i colpi si fermano ripartono da soli");}
 {bool g=true;for(int k=0;k<3;k++){a=App();set(a,50,50,50);a.in[k+1]=4608;for(int i=0;i<3000;i++)a.Controller();g&=abs((a.now[k]>>8)-32768)<20;for(int j=0;j<3;j++)if(j!=k)g&=abs((a.now[j]>>8)-16384)<20;a.in[k+1]=-9000;for(int i=0;i<3000;i++)a.Controller();g&=(a.now[k]>>8)<20;}ok(g,"CV2 Punto, CV3 Grana, CV4 Nuvola: ognuno muove solo il suo");}
 {a=App();wipe();bool g=true;int mb=0,mo=0;for(int i=0;i<3000000;i++){if(rand()%600==0){for(int k=1;k<4;k++)a.in[k]=rand()%14000-5000;}if(rand()%3000==0)a.Freeze();if(rand()%900==0)a.TurnLeft(rand()%9-4);if(rand()%900==0)a.TurnRight(rand()%9-4);if(rand()%5000==0)a.Switch();a.gt[1]=rand()%4000?a.gt[1]:!a.gt[1];int burst=i/200000%2;a.ck[0]=burst&&rand()%300==0;in((rand()%9001)/1000.-3);a.Controller();mb=std::max(mb,busy(a));
   for(int j=0;j<4;j++){mo=std::max(mo,abs(a.out[j]));for(auto&q:a.grain[j])if(q.left){int d=a.head-q.at/2;if(d<=0)d+=N;g&=q.at>=0&&q.at<2*N&&d>=1&&d<N-1;}}if(i%5000==0){memset(scr,0,sizeof scr);a.View();}}
  printf("  grani insieme: %d, uscita massima %.2f V\n",mb,mo/1536.);ok(g&&mb<=12&&mo<=4608&&!oob,"3 minuti di mosse a caso: mai fuori dalla memoria, dai 3 volt o dallo schermo");}
 {a=App();wipe();a.recorded=App::LAP-3;a.head=(App::LAP-3)%N;for(int i=0;i<9;i++)a.Controller();ok(a.recorded%N==a.head,"dopo ore di registrazione il disegno resta agganciato");}
 {GRANI_init();auto e=[](int c,int n){GRANI_handleEncoderEvent({UI::EVENT_ENCODER,c,n});};auto b=[](int c){GRANI_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&q=grani_instance;e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_R,-1);b(OC::CONTROL_BUTTON_R);e(OC::CONTROL_ENCODER_R,2);b(OC::CONTROL_BUTTON_L);auto s=q.Save();ok(s.value[0]==22&&s.value[1]==56&&s.value[2]==60&&s.cloud==1&&q.by_hand,"encoder e pulsanti");
  char x[8],y[8];size_t n=GRANI_save(x);uint8_t w[8];memset(w,255,8);GRANI_restore(w);ok(q.value[0]==100&&q.value[1]==100&&q.value[2]==100,"dati rovinati nei limiti");GRANI_restore(x);GRANI_save(y);printf("  byte salvati: %zu\n",n);ok(!memcmp(x,y,n)&&n==GRANI_storageSize(),"salva e ricarica");
  int k=OC::ADC::Calls();GRANI_isr();ok(OC::ADC::Calls()==k+1,"chiede la lettura veloce a ogni campione");}
 printf("memoria: %zu byte + %d di suono\n%s\n",sizeof(App)-sizeof(HSApplication),N,bad?"CI SONO ERRORI":"tutto a posto");return bad;}
