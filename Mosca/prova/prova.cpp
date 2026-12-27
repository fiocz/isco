#define ENABLE_APP_MOSCA
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_MOSCA.h"
#undef private
#include "casi.h"
// Uso: prova passi_prototipo.bin suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using V=Mosca;const double Q=16777216.,S20=1048576.,TAU=6.283185307179586,DTs=16/16667.;
void run(V&a,int n){while(n-->0)a.Controller();}
void set4(V&a,int t,int n,int v,int s,int g=0,int par=0){a.Restore({(uint8_t)t,(uint8_t)n,(uint8_t)v,(uint8_t)s,(uint8_t)(par<<1|g)});}
std::vector<float> rd(const char*f){std::vector<float> v;float x;FILE*F=fopen(f,"rb");while(F&&fread(&x,4,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
uint32_t ph(double t){t-=floor(t);return uint32_t(uint64_t(t*4294967296.));}
double apart(uint32_t a,double t){return fabs(int32_t(a-ph(t))/4294967296.);}
int q15(float f){return lround(f*32768);}
void view(V&a){memset(scr,0,sizeof scr);a.View();}
int corner(){int t=0;for(int y=0;y<8;y++)for(int x=0;x<44;x++)t+=scr[y][x];return t;}
double hz(V&a,double sec){int z=0;uint32_t p=a.wing;for(int i=0;i<16667*sec;i++){a.Controller();if(a.wing<p)z++;p=a.wing;}return z/sec;}
int main(int c,char**v){
 if(c<4){ok(false,"mancano i dati del prototipo");return 1;}
 {auto R=rd(v[1]);const int W=4+3+19+20;int n=R.size()/W,state=0,far=0;double top[8]={};for(int i=0;i<n;i++){const float*r=&R[i*W],*b=r+7,*e=b+19;V a;a.seed=uint32_t(r[4])*65536u+uint32_t(r[5]);
   a.x=b[0]*Q;a.y=b[1]*Q;a.z=b[2]*Q;a.heading=ph(b[3]/TAU);a.velocity=b[4]*Q;a.state=b[5];a.left=lround(b[6]*S20);a.turn=lround(b[7]*S20);a.spin=b[8]*DTs/TAU*4294967296.;a.depth=b[9]*Q;a.climb=b[10]*Q;a.boost=b[11]*Q;a.aloft=min(b[12],10.f)*S20;a.rest=b[13]*S20;a.leg=ph(b[14]);a.curve=b[15]*DTs/TAU*4294967296.;a.cruise=b[16]*Q;a.rub=ph(b[17]);a.power=b[18]*Q;
   a.value[0]=50;for(int k=1;k<4;k++)a.value[k]=lround(r[k]*100);if(r[6]==1)a.wants_scare=true;if(r[6]==2)a.wants_sit=true;a.pulse=0;a.Think();
   bool same=a.state==(int)e[5]&&(a.pulse>0)==(e[19]>0);state+=!same;if(!same){if(state<5)printf("   diverso %d: stato %d->%d (%d) evento %d (%d)\n",i,(int)b[5],a.state,(int)e[5],a.pulse>0,(int)e[19]);continue;}
   double d[8]={fabs(a.x/Q-e[0]),fabs(a.y/Q-e[1]),fabs(a.z/Q-e[2]),apart(a.heading,e[3]/TAU),fabs(a.velocity/Q-e[4]),fabs(a.left/S20-e[6])/(1+fabs(e[6])),fabs(a.cruise/Q-e[16]),fabs(a.depth/Q-e[9])};
   bool f=d[0]>.001||d[1]>.001||d[2]>.001||d[3]>.002||d[4]>.005||d[5]>.002||d[6]>.002||d[7]>.001;far+=f;if(f){if(far<5)printf("   lontano %d: %g %g %g %g %g %g %g %g\n",i,d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7]);}else for(int k=0;k<8;k++)top[k]=max(top[k],d[k]);}
  printf("  %d passi: %d con esito diverso, %d lontani; scarto massimo x %.5f, direzione %.4f giri, velocita' %.4f\n",n,state,far,top[0],top[3],top[4]);ok(n>1000&&state+far<=n/200,"ogni passo della mosca e' quello del prototipo");}
 {auto R=rd(v[2]);const int N=1500,W=20+N*3;bool g=true,p=true;int n=R.size()/W;for(int i=0;i<n;i++){const float*r=&R[i*W],*o=r+20;V a;a.seed=1000+i;a.pitch=lround((V::PITCH_440-r[0]*V::PITCH_SPAN+r[1]*1536)*256);
   a.x=r[2]*Q;a.y=r[3]*Q;a.z=r[4]*Q;a.heading=ph(r[5]/TAU);a.velocity=r[6]*Q;a.state=r[7];a.turn=r[8]*S20;a.boost=r[9]*Q;a.climb=r[10]*Q;a.power=r[11]*Q;a.wander=r[12]*Q;a.flutter=r[13]*Q;a.push=r[14]*Q;a.was_up=r[15];a.front=r[16]*Q;a.flank=r[17]*Q;a.draft=r[18]*Q;
   a.Prepare();double f=a.wing_step*16667./4294967296.;double cents=1200*log2(f/r[19]);
   // allineo di pochissimo la nota, per confrontare il timbro e non la deriva
   uint32_t w=lround(r[19]/16667.*4294967296.);a.wing_step=w;a.ring_step=min(5.4*w,670014898.);a.tick_step=min(11.7*w,1108101562.);
   double e=0,s=0,m=0;for(int k=0;k<N;k++){a.Buzz();double d=a.out[3]/4608.-o[k*3+2];e+=d*d;s+=o[k*3+2]*o[k*3+2];m=max(m,max(fabs(a.out[0]/4608.-o[k*3]),fabs(a.out[1]/4608.-o[k*3+1])));}
   double db=10*log10(e/(s+1e-12)+1e-12);printf("  caso %2d: %6.1f Hz (%+.2f cent), scarto %4.0f dB, livello %.2f, A e B entro %.4f\n",i,r[19],cents,db,sqrt(s/N),m);g&=db<-45&&fabs(cents)<4;p&=m<.002;}
  ok(g&&n==16,"il ronzio e' quello del prototipo");ok(p,"A e B seguono la posizione, +-3 V");}
 {FILE*F=fopen(v[3],"rb");float q[8];static uint8_t Y[8192];bool g=true;int n=0,worst=0;while(F&&fread(q,4,8,F)==8&&fread(Y,1,8192,F)==8192){V a;a.x=q[0]*Q;a.y=q[1]*Q;a.z=q[2]*Q;a.heading=ph(q[3]/TAU);a.state=q[4];a.leg=ph(q[5]);a.rub=ph(q[6]);a.shown_size=q15(q[7]);view(a);int miss=0,on=0;
   for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool w=Y[y*128+x];on+=w;miss+=w!=scr[y][x];}worst=max(worst,100*miss/max(on,1));if(miss*100>on*8)printf("   schermo %d: %d pixel diversi su %d (stato %d)\n",n,miss,on,(int)q[4]);g&=miss*100<=on*8&&on>15;n++;}
  printf("  %d schermi, al peggio %d%% dei pixel\n",n,worst);ok(g&&n==32&&!oob,"lo schermo e' quello del prototipo");}
 {bool g=true;for(auto&q:ABITUDINI){V a;set4(a,50,lround(q[0]*100),lround(q[1]*100),lround(q[2]*100));long T=7200/DTs,air=0,land=0,step=0,turn=0;int was=0;for(long i=0;i<T;i++){a.pulse=0;int s0=a.state,t0=a.turn;a.Think();air+=a.state<=1;land+=a.state==2&&was==1;turn+=a.pulse&&a.state==0&&s0==0&&a.turn>max(t0,0);step+=a.pulse&&s0==3&&a.state==3;was=a.state;}
   double m[4]={100.*air/T,turn/(air*DTs),land/120.,step/120.};printf("  Nervi %3.0f Volo %3.0f Sonno %3.0f: in volo %.0f%% (%.0f), virate/s %.2f (%.2f), atterraggi/min %.1f (%.1f), passi/min %.0f (%.0f)\n",q[0]*100,q[1]*100,q[2]*100,m[0],q[3],m[1],q[4],m[2],q[5],m[3],q[6]);
   g&=fabs(m[0]-q[3])<7&&fabs(m[1]/q[4]-1)<.06&&fabs(m[2]-q[5])<.8&&fabs(m[3]-q[6])<max(6.f,q[6]*.25f);}ok(g,"due ore di vita: stesse abitudini del prototipo");}
 {double f[4];int k=0;for(int t:{0,50,100}){V a;set4(a,t,45,40,0);f[k++]=hz(a,60);}printf("  battito medio: %.0f, %.0f, %.0f Hz\n",f[0],f[1],f[2]);ok(f[0]>430&&f[0]<490&&f[1]>180&&f[1]<210&&f[2]>78&&f[2]<90,"Taglia: dal moscerino al moscone");
  auto med=[](int cv){V a;set4(a,50,0,0,0);a.in[0]=cv;std::vector<double> p;for(int i=0;i<16667*120;i++){a.Controller();if(i%160==1)p.push_back(log2(a.wing_step));}double s=0;for(double x:p)s+=x;return s/p.size();};double z=med(0),u=med(1536),d=med(-1536);printf("  CV1: +1 V = %.3f ottave, -1 V = %.3f\n",u-z,d-z);ok(fabs(u-z-1)<.004&&fabs(d-z+1)<.004,"CV1: un volt, un'ottava");
  bool g=true;for(int ch=1;ch<4;ch++)for(int s:{-1,1}){V a,b;set4(a,50,50,50,50);set4(b,50,50,50,50);a.in[ch]=s*2000;a.Think();b.Think();for(int i=0;i<4;i++){int d=a.now[i]-b.now[i];g&=i==ch?abs(d-s*7111)<3:d==0;}g&=a.pitch==b.pitch;}ok(g,"CV2 Nervi, CV3 Volo, CV4 Sonno: ognuno solo il suo, su e giu'");}
 {V a;set4(a,50,0,0,0);run(a,8000);a.ck[1]=1;run(a,1);a.ck[1]=0;run(a,16667*.45);ok(a.state>=V::STOP,"TR2: si posa");run(a,16667/5);long loud=0;for(int i=0;i<300;i++){a.Controller();if(!a.InTheAir())loud=max(loud,(long)abs(a.out[3]));}bool still=!a.InTheAir();ok(!still||loud<25,"posata tace");
  a.rest=100<<20;a.state=V::STOP;a.left=1<<20;run(a,400);ok(!a.out[2],"C basso mentre sta ferma");a.ck[0]=1;run(a,1);a.ck[0]=0;int first=-1,len=0;for(int i=0;i<400;i++){a.Controller();if(a.out[2]){if(first<0)first=i;len++;}}printf("  trigger dopo %.1f ms, lungo %.1f ms\n",first/16.667,len/16.667);ok(a.state==V::FLY&&first>=0&&first<17&&len>=160,"TR1: scappa, e C da' il trigger");
  V b;set4(b,50,45,40,50,1);bool g=true;for(int i=0;i<16667*60;i++){b.Controller();g&=(b.out[2]>0)==b.InTheAir();}ok(g,"C in volo: alto finche' vola");
  V d;set4(d,50,45,40,0);d.ck[1]=1;d.state=V::STOP;for(int i=0;i<2000000;i++)d.Think(),d.wants_sit=true;ok(d.rest<=V::LONGEST&&!d.InTheAir(),"tenuta giu' da TR2 per mezz'ora non esplode");}
 {MOSCA_init();auto e=[](int c,int v){MOSCA_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){MOSCA_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=mosca_instance;run(a,5);a.x=a.y=V::ONE/3;view(a);int t0=corner();
  for(int i=0;i<30;i++)e(OC::CONTROL_ENCODER_R,3);e(OC::CONTROL_ENCODER_L,-1);e(OC::CONTROL_ENCODER_R,-1);b(OC::CONTROL_BUTTON_R);auto s=a.Save();ok(s.size==100&&s.nerves==45&&s.speed==40&&s.sleep==25&&s.mode==7,"encoder e pulsanti");
  view(a);int t1=corner();run(a,41700);a.x=a.y=V::ONE/3;view(a);int t2=corner();ok(!t0&&t1&&!t2,"scritte solo quando tocchi, poi spariscono");b(OC::CONTROL_BUTTON_DOWN);ok(a.wants_sit,"pulsante giu': posati");b(OC::CONTROL_BUTTON_UP);ok(a.wants_scare,"pulsante su: scaccia");
  char x[8],y[8];size_t n=MOSCA_save(x);a.Restore({255,255,255,255,255});s=a.Save();ok(s.size==100&&s.nerves==100&&s.speed==100&&s.sleep==100,"dati rovinati nei limiti");MOSCA_restore(x);MOSCA_save(y);printf("  byte salvati: %zu\n",n);ok(!memcmp(x,y,n)&&n==MOSCA_storageSize(),"salva e ricarica");}
 {V a;int m=0;bool in=true;for(int i=0;i<40000;i++){for(int k=0;k<4;k++)a.ck[k]=rand()%40==0;a.in[0]=rand()%16000-6000;for(int k=1;k<4;k++)a.in[k]=rand()%20000-9000;a.Controller();for(int k=0;k<4;k++)a.ck[k]=0;run(a,rand()%150);if(rand()%3==0){a.TurnValue(rand()%2?1:-1);if(rand()%4==0)a.TurnParameter(1);if(rand()%9==0)a.ToggleGate();}if(i%20==0)view(a);for(int k:{0,1,3})m=max(m,abs(a.out[k]));if(in&&(abs(a.x)>V::WALL_X||abs(a.y)>V::WALL_Y||a.z<-9||a.z>V::ONE))printf("   x %f y %f z %f\n",a.x/Q,a.y/Q,a.z/Q);in&=abs(a.x)<=V::WALL_X&&abs(a.y)<=V::WALL_Y&&a.z>=-9&&a.z<=V::ONE;}
  printf("  uscite al massimo %.3f V, fuori schermo %d, bordi %d\n",m/1536.,oob,in);ok(!oob&&m<=4608&&in,"40000 mosse a caso: uscite entro 3 V, mosca e schermo nei bordi");}
 printf("memoria: %zu byte\n",sizeof(V)-sizeof(HSApplication));
 FILE*F=fopen("schermi.pgm","wb");const int K=3;fprintf(F,"P5 %d %d 255\n",392*K,132*K);static bool all[132][392];double P[6][6]={{0,.1,.3,.5,0,0},{-.2,0,0,5.5,0,0},{.3,0,0,-.7,3,.3},{0,0,0,-1.57,4,0},{.5,-.2,.8,2.4,0,0},{-.1,.1,0,2.6,2,0}};
 for(int k=0;k<6;k++){V a;a.x=P[k][0]*Q;a.y=P[k][1]*Q;a.z=P[k][2]*Q;a.heading=ph(P[k][3]/TAU);a.state=P[k][4];a.leg=ph(P[k][5]);if(k==5)a.Show(V::TEXT_VALUE);view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/3)][x+132*(k%3)]=scr[y][x];}
 for(int y=0;y<132*K;y++)for(int x=0;x<392*K;x++){int Y=y/K,X=x/K;fputc((Y>=64&&Y<68)||X%132>=128?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
