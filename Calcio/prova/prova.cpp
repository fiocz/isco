#define ENABLE_APP_CALCIO
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_CALCIO.h"
#undef private
#include "casi.h"
#include "schermi.h"
// Uso: prova suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using V=Calcio;
void put(V&a,const int*q,int par=0){V::Saved s;for(int i=0;i<8;i++)s.value[i]=q[i];s.across=(q[8]+9)|par<<5;s.up=(q[9]+9)|par>>3<<7;a.Restore(s);}
void go(V&a,bool k=0,bool m=0,bool r=0,bool c=0){a.ck[0]=k;a.ck[1]=m;a.ck[2]=r;a.ck[3]=c;a.Controller();for(bool&x:a.ck)x=0;}
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void view(V&a){memset(scr,0,sizeof scr);a.View();}
void stage(V&a,const int*f){int q[10]={100,1,45,40,35,70,50,30,f[0],f[1]};put(a,q,f[9]);a.moving=f[10];a.text_ticks=f[11];a.ticks=f[12]*16.667;a.kick.loud=26214;a.hit_x=f[2]*3276.8;a.hit_y=f[3]*3276.8;a.hit_age=f[4]*16.667;
 if(f[5]>=0){int x,y;a.Spot(f[5],x,y);a.tap_x=x;a.tap_y=y;a.tap_age=f[6]*16.667;a.tap_level=f[7]*327.68;}a.rumble=f[8]*10737418;a.trail_gain=32768;}
double hz(V&a,int from,int n){int z=0,first=0,l=0,p=0;for(int i=0;i<from;i++)go(a);p=a.out[1];for(int i=0;i<n;i++){go(a);if(a.out[1]>=0&&p<0){if(!z++)first=i;l=i;}p=a.out[1];}return(z-1)*16666./(l-first);}
int main(int c,char**v){
 if(c>2){auto R=rd<float>(v[1]);auto Y=rd<uint8_t>(v[2]);size_t f=0,s=0;int k=0;bool g=true,gs=true;
  for(auto&q:CASI){V a;put(a,q);a.value[V::NOTA_CODE]=12+q[11];double e[4]={},p[4]={},w=0;int st=lround(q[10]*16.667);for(int i=0;i<16667;i++){bool t=i%st==0;go(a,t&&i/st%4==0,i==15000,0,t);for(int o=0;o<4;o++){double r=R[f++],d=a.out[o]/4608.-r;e[o]+=d*d;p[o]+=r*r;w=max(w,fabs(d));}}
   printf("  caso %2d: scarto",k++);for(int o=0;o<4;o++){double d=p[o]<1e-3?-99:10*log10(e[o]/p[o]);printf(" %c %4.0f dB",'A'+o,d);g&=d<-40&&(p[o]>1e-3||e[o]<1e-2);}printf(", punta %.3f\n",w);}
  ok(g&&f==R.size(),"il suono e' quello del prototipo");
  k=0;for(auto&q:SCHERMI){V a;stage(a,q);view(a);int miss=0,on=0,diff=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool w=Y[y*128+x+s];on+=w;if(w!=scr[y][x]){diff++;bool near=false;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){int X=x+i,Z=y+j;if(X<0||Z<0||X>127||Z>63)continue;near|=w?scr[Z][X]:(bool)Y[s+Z*128+X];}miss+=!near;}}s+=8192;printf("  schermo %d: %d pixel diversi, %d lontani, su %d\n",k++,diff,miss,on);gs&=miss==0&&diff<on/8;}
  ok(gs&&s==Y.size(),"lo schermo e' quello del prototipo");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;for(int o=0;o<3;o++){V a;int q[10]={0,o*12,100,0,0,0,0,0,0,0};put(a,q);go(a,1);double w=32.7032*pow(2,o),m=hz(a,9000,7000),cc=1200*log2(m/w);printf("  C%d: %.2f Hz (%.1f cent)\n",o+1,m,cc);g&=fabs(cc)<12;}V b;int q[10]={0,0,100,0,0,0,0,0,0,0};put(b,q);b.in[0]=1536;go(b,1);double m=hz(b,9000,7000);g&=fabs(1200*log2(m/65.406))<12;printf("  C1 + 1 V: %.2f Hz\n",m);ok(g,"intonazione e CV1");}
 {V a;int q[10]={50,7,45,40,100,100,100,0,0,0};put(a,q);std::string s;int n=0;for(int i=0;i<16;i++){bool k=i==0||i==4||i==7||i==12;for(int j=0;j<2084;j++){go(a,k&&j==20,0,0,j==0);}s+=a.tap_age<2084?'o':'.';}printf("  kick a 1 5 8 13, 1 ms dopo il clock: %s\n",s.c_str());ok(s==".ooo.oo.ooo..ooo"||s==".ooo.oo.ooo.\0ooo","colpi fantasma tra un kick e l'altro, mai sopra il kick");}
 {V a;int q[10]={50,7,80,40,100,100,100,100,0,0};put(a,q);for(int i=0;i<2084*4;i++)go(a,i==0,0,0,i%2084==0);int on=a.Rumble();for(int i=0;i<40000;i++)go(a);ok(on>20000&&a.Rumble()<30,"clock fermo: il rombo si spegne");
  V b;put(b,q);for(int i=0;i<2084*3;i++)go(b,i==0,0,0,i%2084==0);go(b,0,1);int m=0;for(int i=0;i<1500;i++){go(b);if(i>1300)m=max(m,max(abs(b.out[0]),abs(b.out[2])));}printf("  dopo la mano: %d mV\n",m*1000/1536);ok(m<8,"TR2: la mano ferma tutto");}
 {V a;int q[10]={50,7,60,40,100,100,100,50,0,0};put(a,q);int A=0,C=0;for(int i=0;i<2084*12;i++){go(a,0,0,0,i%2084==0);A=max(A,abs(a.out[0]));C=max(C,abs(a.out[2]));}printf("  solo groove, senza kick: A %d mV, C %d mV\n",A*1000/1536,C*1000/1536);ok(!A&&C>1000,"A solo il kick, C solo il groove");}
 {double f[3];int k=0;for(int t:{0,12,24}){V a;int q[10]={0,12,60,0,100,100,100,100,0,0};put(a,q);a.value[V::NOTA_CODE]=t;double n=0;uint32_t p=0;int m=0;for(int i=0;i<2084*4;i++){go(a,i==0,0,0,i%2084==0);if(i>5000&&i<7000){n+=a.rumble_phase-p;m++;}p=a.rumble_phase;}f[k++]=n/m*16667/4294967296.;}printf("  kick a C2, code a -12, 0, +12: %.2f %.2f %.2f Hz\n",f[0],f[1],f[2]);ok(fabs(f[0]*2/f[1]-1)<.002&&fabs(f[2]/f[1]/2-1)<.002&&fabs(f[1]/65.41-1)<.003,"Nota code: da un'ottava sotto a un'ottava sopra");
  bool g=true;for(int t=0;t<=24;t++)for(int p=0;p<9;p++)for(int y=-9;y<=9;y+=9){V a,b;a.value[V::NOTA_CODE]=t;a.value[V::NOTA]=t;a.parameter=p;a.ball_y=y;b.Restore(a.Save());for(int i=0;i<9;i++)g&=a.value[i]==b.value[i];g&=b.parameter==p&&b.ball_y==y&&b.ball_x==0;}V::Saved old{{0,7,45,40,35,70,50,30},9|3<<5,9};V c;c.Restore(old);ok(g&&sizeof(V::Saved)==10&&c.value[8]==12&&c.value[1]==7&&c.parameter==3,"i salvataggi di prima restano validi");}
 {bool g=true;for(int p=0;p<9;p++){V a;int q[10]={30,7,45,40,35,30,50,30,0,0};put(a,q,p);int x[9],y[9];a.Read(x);a.in[1]=2000;a.Read(y);for(int i=0;i<9;i++)g&=(y[i]>x[i])==(i==p);}ok(g,"CV2 muove solo il parametro scelto");
  V a;bool far=false,in=true;for(int i=0;i<300;i++){go(a,0,0,1);double r=hypot(a.hit_x,a.hit_y)/32768;in&=r<.91;far|=r>.7;}ok(in&&far,"TR3: punti a caso, sempre dentro la pelle");}
 {CALCIO_init();auto e=[](int c,int v){CALCIO_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){CALCIO_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=calcio_instance;auto box=[&]{view(a);int t=0;for(int y=0;y<24;y++)for(int x=0;x<30;x++)t+=scr[y][x];return t;};
  int t0=box();for(int i=0;i<30;i++)e(OC::CONTROL_ENCODER_R,3);e(OC::CONTROL_ENCODER_L,-1);e(OC::CONTROL_ENCODER_R,3);e(OC::CONTROL_ENCODER_L,-1);e(OC::CONTROL_ENCODER_R,-2);b(OC::CONTROL_BUTTON_L);for(int i=0;i<30;i++){e(OC::CONTROL_ENCODER_L,1);}for(int i=0;i<4;i++)e(OC::CONTROL_ENCODER_R,1);
  ok(a.value[0]==100&&a.value[7]==25&&a.value[8]==13&&a.parameter==7&&a.ball_x==9&&a.ball_y==2,"encoder: parametri e pallino, che non esce dalla pelle");b(OC::CONTROL_BUTTON_L);b(OC::CONTROL_BUTTON_R);go(a);ok(a.hit_age==0,"encoder destro premuto: colpo");
  int t1=box();for(int i=0;i<41700;i++)go(a);ok(!t0&&t1&&!box(),"scritte solo quando tocchi, poi spariscono");
  uint8_t x[16],y[16],z[16];memset(z,255,16);size_t n=CALCIO_save(x);CALCIO_restore(z);bool g=true;for(int i=0;i<9;i++)g&=a.value[i]>=0&&a.value[i]<=V::Highest(i);g&=a.ball_x*a.ball_x+a.ball_y*a.ball_y<=86&&a.parameter<9;ok(g,"dati rovinati nei limiti");CALCIO_restore(x);CALCIO_save(y);printf("  byte salvati: %zu\n",n);ok(!memcmp(x,y,n),"salva e ricarica");}
 {bool g=true;for(int t=0;t<=100;t+=25){V a;int q[10]={t,5,90,30,100,80,60,50,2,3};put(a,q);int l=0,jump=0;for(int i=0;i<60000;i++){bool k=i%1777==0;go(a,k,0,0,i%700==0);if(k&&i)jump=max(jump,abs(a.out[1]-l));l=a.out[1];}g&=jump<700;}ok(g,"nessuno scrocchio quando un kick ne interrompe un altro");}
 {V a;int m=0;bool d=true;for(int i=0;i<60000;i++){a.in[0]=rand()%16000-6000;a.in[1]=rand()%20000-9000;go(a,rand()%5==0,rand()%40==0,rand()%9==0,rand()%4==0);for(int n=rand()%60;n--;)go(a);if(rand()%3==0){a.TurnRight(rand()%2?1:-1);if(rand()%4==0)a.TurnLeft(rand()%2?1:-1);if(rand()%9==0)a.ToggleMoving();}if(i%40==0)view(a);for(int k=0;k<4;k++)m=max(m,abs(a.out[k]));d&=a.out[3]>=0;}printf("  uscite al massimo %.3f V\n",m/1536.);ok(!oob&&m<=4608&&d,"60000 mosse a caso: uscite entro 3 V, schermo nei bordi");}
 printf("memoria: %zu byte\n",sizeof(V)-sizeof(HSApplication));
 FILE*F=fopen("schermi.pgm","wb");const int K=3;static bool all[268][392];fprintf(F,"P5 %d %d 255\n",392*K,268*K);for(int k=0;k<10;k++){V a;stage(a,SCHERMI[k]);view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/3)][x+132*(k%3)]=scr[y][x];}
 for(int y=0;y<268*K;y++)for(int x=0;x<392*K;x++){int Y=y/K,X=x/K;fputc(Y%68>=64||X%132>=128?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
