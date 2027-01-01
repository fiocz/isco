#define ENABLE_APP_COLPO
#include <string>
#include <vector>
#include "HSApplication.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_COLPO.h"
#undef private
#include "casi.h"
// Uso: prova suono_prototipo.bin schermi_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using C=Colpo;
void put(C&a,int body,int beat,int note,int decay,int spot,int form,int bounce,int forza=50){C::Saved s{(uint8_t)body,0,{(uint8_t)beat,(uint8_t)note,(uint8_t)decay,(uint8_t)spot,(uint8_t)form,(uint8_t)bounce,(uint8_t)forza},0};a.Restore(s);}
void go(C&a,bool hit=0,bool hand=0){a.ck[0]=hit;a.gt[1]=hand;a.Controller();a.ck[0]=0;}
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void view(C&a){memset(scr,0,sizeof scr);a.View();}
double hz(C&a,int n,double around){std::vector<double> v;for(int i=0;i<n;i++){go(a);v.push_back(a.out[0]);}double best=0,at=0;for(double c=-40;c<=40;c+=1){double f=around*pow(2,c/1200),x=0,y=0;for(int i=0;i<n;i++){double w=1-cos(6.283185307*i/n);x+=w*v[i]*cos(6.283185307*f*i/16667);y+=w*v[i]*sin(6.283185307*f*i/16667);}if(hypot(x,y)>best)best=hypot(x,y),at=c;}return at;}
int main(int c,char**v){
 if(c>2){auto R=rd<int16_t>(v[1]);auto Y=rd<uint8_t>(v[2]);size_t f=0,s=0;int k=0,late=0;bool g=true,gs=true;
  for(auto&q:CASI){C a;put(a,q[0],q[1],q[2],q[3],q[4],q[5],q[6],q[8]);double e[2]={},p[2]={};int w=0;for(int i=0;i<16000+C::MODES;i++){go(a,i==0||(q[7]&&i<16000&&i%q[7]==0));if(i<C::MODES)continue;for(int o=0;o<2;o++){double r=R[f++]/32767.,d=a.out[o]/4608.-r;e[o]+=d*d;p[o]+=r*r;w=max(w,(int)fabs(d*1000));}}
   double A=10*log10(e[0]/p[0]),B=10*log10(e[1]/p[1]);printf("  caso %2d: scarto A %4.0f dB, B %4.0f dB, punta %d millesimi\n",k++,A,B,w);g&=A<-30&&B<-30;}
  ok(g&&f==R.size(),"il suono e' quello del prototipo");
  k=0;for(auto&q:SCHERMI){C a;put(a,q[0],q[1],57,50,q[2],q[3],0);go(a);if(q[4])for(int i=0;i<q[4]*16.667+C::MODES;i++)go(a,i==0);if(q[5]>=0){a.parameter=q[5];a.value[q[5]]=q[6];a.text_ticks=9;}view(a);int miss=0,on=0,diff=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++){bool w=Y[y*128+x+s];on+=w;if(w!=scr[y][x]){diff++;bool near=false;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){int X=x+i,Z=y+j;if(X<0||Z<0||X>127||Z>63)continue;near|=w?scr[Z][X]:(bool)Y[s+Z*128+X];}miss+=!near;}}s+=8192;printf("  schermo %d: %d pixel diversi, %d lontani, su %d\n",k++,diff,miss,on);gs&=miss==0&&diff<on/6;}
  ok(gs&&s==Y.size(),"lo schermo e' quello del prototipo");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;double w=0;for(int f=0;f<3;f++)for(int n:{33,45,57,69})for(int cv:{0,1536,-1536}){C a;put(a,0,1,n,60,100,f,0);a.in[0]=cv;for(int i=0;i<50;i++)go(a);go(a,1);for(int i=0;i<200;i++)go(a);double e=hz(a,12000,440*pow(2,(n-69)/12.+cv/1536.));w=max(w,fabs(e));g&=fabs(e)<=2;}printf("  scarto massimo %.0f centesimi\n",w);ok(g,"intonazione e 1 V/oct su CV1, per tutte le forme");}
 {auto len=[](int body,int decay,int cv){C a;put(a,body,2,57,decay,30,0,0);a.in[2]=cv;for(int i=0;i<3000;i++)go(a);go(a,1);int l=0;for(int i=0;i<60000;i++){go(a);if(abs(a.out[0])>46)l=i;}return l;};int s=len(0,50,0),p=len(1,50,0),w=len(2,50,0),x=len(2,50,1500),y=len(2,30,0);printf("  durata in campioni: steel %d, wood %d, plastic %d; wood con CV3 %d, con Decay 30 %d\n",s,w,p,x,y);ok(s>w*2&&w>p&&x>w*1.3&&y<w,"steel dura piu' di wood, wood piu' di plastic; Decay e CV3");}
 {C a;put(a,0,3,57,50,30,0,80);go(a,1);std::vector<int> t;int n=a.trg[3];for(int i=0;i<30000;i++){go(a);if(a.trg[3]>n){n=a.trg[3];t.push_back(i);}}bool g=t.size()>5;for(size_t i=2;i<t.size();i++)g&=t[i]-t[i-1]<t[i-1]-t[i-2];printf("  %zu trigger da D\n",t.size());ok(g,"Rimbalzo: un trigger da D a ogni colpo, sempre piu' fitti");
  C b;put(b,0,3,57,50,30,0,0);go(b,1);for(int i=0;i<20000;i++)go(b);ok(b.trg[3]==1,"senza Rimbalzo un colpo solo");}
 {C a;put(a,0,2,57,100,30,0,80);go(a,1);for(int i=0;i<2000;i++)go(a);int n=a.trg[3];for(int i=0;i<2500;i++)go(a,0,1);int m=0;for(int i=0;i<9000;i++){go(a);m=max(m,abs(a.out[0]));}printf("  dopo la mano %d mV\n",m*1000/1536);ok(m<8&&a.trg[3]==n,"TR2: la mano ferma il pezzo e i rimbalzi");}
 {bool g=true;std::string s;for(int b=0;b<4;b++)for(int cv:{-9216,-4608,-2000,0,2000,4608,9216}){C a;put(a,b,2,57,50,30,0,0);a.in[3]=cv;for(int i=0;i<3000;i++)go(a);s+=char('0'+a.chosen);int w=b+(cv>2800?1:cv<-2800?-1:0)*(abs(cv)>7000?2:1);g&=a.chosen==constrain(w,0,3);}printf("  materiali scelti: %s\n",s.c_str());ok(g,"CV4 cambia il materiale, 3 V per volta");
  C a;put(a,0,2,57,50,0,0,0);a.in[1]=9216;for(int i=0;i<3000;i++)go(a);ok(a.spot>32700,"CV2: Punto fino al bordo");}
 {int w=0,L=0;for(int body=0;body<4;body++)for(int gap:{17,40,76,301,1500}){C a;put(a,body,3,57,100,100,0,0,body==3?95:100);for(int i=0;i<200000;i++){go(a,i%gap==0);w=max(w,max(abs(a.out[0]),abs(a.out[1])));L=max(L,a.loud>>20);}}printf("  raffiche: %.2f V, vibrazione al massimo %.1f su 16\n",w/1536.,L/128.);ok(w<=4608&&L<128*8,"raffiche a ogni velocita', coda lunghissima: non esplode");}
 {C a;put(a,0,0,57,50,30,0,0);for(int i=0;i<300000;i++)go(a,i==0);bool q=true;for(int i=0;i<9;i++){go(a);q&=abs(a.out[0])<3&&a.out[2]<20;}ok(q,"finita la coda, silenzio");}
 {COLPO_init();auto e=[](int c,int v){COLPO_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){COLPO_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=colpo_instance;auto low=[&]{view(a);int t=0;for(int y=48;y<64;y++)for(int x=0;x<9;x++)t+=scr[y][x];int u=0;for(int x=50;x<78;x++)u+=scr[62][x];return t+u;};
  e(OC::CONTROL_ENCODER_L,3);go(a);bool g=a.body==1&&a.chosen<=1&&!low();e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_L,1);for(int i=0;i<900;i++)go(a);g&=a.body==3&&a.chosen==3;ok(g,"encoder sinistro: il materiale, senza altre scritte");
  e(OC::CONTROL_ENCODER_R,5);g=a.value[0]==3;for(int p=1;p<7;p++){b(OC::CONTROL_BUTTON_R);e(OC::CONTROL_ENCODER_R,1);g&=a.parameter==p&&low();}b(OC::CONTROL_BUTTON_R);g&=a.parameter==0;for(int i=0;i<42000;i++)go(a);g&=!low();ok(g,"encoder destro: i parametri, e le scritte spariscono");
  int n=a.trg[3];b(OC::CONTROL_BUTTON_L);for(int i=0;i<12;i++)go(a);ok(a.trg[3]==n+1,"encoder sinistro premuto: colpo");
  uint8_t x[16],y[16],z[16];memset(z,255,16);size_t k=COLPO_save(x);COLPO_restore(z);g=a.body<4&&a.parameter<7;for(int i=0;i<7;i++)g&=a.value[i]>=C::Lowest(i)&&a.value[i]<=C::Highest(i);COLPO_restore(x);COLPO_save(y);printf("  byte salvati: %zu\n",k);ok(g&&!memcmp(x,y,k),"salva e ricarica, dati rovinati nei limiti");}
 {C a;int m=0;bool d=true;for(int i=0;i<60000;i++){for(int k=0;k<4;k++)a.in[k]=rand()%16000-6000;go(a,rand()%4==0,rand()%60==0);for(int n=rand()%60;n--;)go(a);if(rand()%3==0)a.TurnValue(rand()%2?1:-1);if(rand()%5==0)a.NextParameter();if(rand()%9==0)a.TurnBody(rand()%2?1:-1);if(i%40==0)view(a);for(int k=0;k<2;k++)m=max(m,abs(a.out[k]));d&=a.out[2]>=0&&a.out[2]<=7680;}printf("  uscite al massimo %.3f V\n",m/1536.);ok(!oob&&m<=4608&&d,"60000 mosse a caso: uscite nei limiti, schermo nei bordi");}
 {auto rms=[](C&a,int o,int n){double s=0;for(int i=0;i<n;i++){go(a);s+=a.out[o]*(double)a.out[o];}return sqrt(s/n)/1536;};
  C a;put(a,3,2,57,50,30,0,80,100);go(a,1);printf("  vetro rotto, volt ogni 100 ms:");double e[24],top=0;for(auto&x:e){x=rms(a,0,1667);top=max(top,x);printf(" %.2f",x);}puts("");
  ok(a.scene&&a.trg[3]==1&&e[0]>.35&&e[3]+e[4]+e[5]>e[1]*2&&e[22]==0,"Glass, Forza 100: crac, schegge, poi silenzio, e niente rimbalzi");
  for(int i=0;i<90000;i++)go(a,i%700==0);bool g=a.trg[3]==1&&a.scene;a.Hit();g&=!a.scene;for(int i=0;i<30;i++)go(a);g&=a.trg[3]==1;go(a,1);g&=a.trg[3]==2&&a.scene;ok(g,"i trigger sono ignorati finche' non premi un encoder, che ripara e basta");
  for(int i=0;i<9000;i++)go(a);a.Hit();g=a.scene;int p=a.parameter;for(int i=0;i<9000;i++)go(a);a.NextParameter();g&=!a.scene&&a.parameter==p;ok(g,"prima di OOPS la pressione non conta; vale anche l'encoder destro");
  go(a,1);for(int i=0;i<500;i++)go(a);a.TurnBody(-1);go(a);g=!a.scene&&a.chosen==2;go(a,1);for(int i=0;i<12;i++)go(a);g&=a.trg[3]==4&&!a.broken&&rms(a,0,300)>.1;ok(g,"cambiare materiale ripara, e si suona subito");
  g=true;for(int b=0;b<3;b++){C x;put(x,b,2,57,50,30,0,0,100);go(x,1);g&=!x.scene;}C y;put(y,3,2,57,50,30,0,0,99);go(y,1);ok(g&&!y.scene,"si rompe solo Glass, e solo a 100");
  // i fotogrammi
  FILE*F=fopen("frantumi.bin","wb");int most=0;for(int k=0;k<40;k++){C z;put(z,3,k%4,57,50,k*17%101,k%3,0,100);z.seed=77+k*999;go(z);go(z,1);int t=0;for(int f=0;f<120;f++){for(int i=0;i<277;i++,t++)go(z);view(z);int on=0;for(auto&r:scr)for(auto v:r)on+=v;most=max(most,on);if(k<3&&(f==2||f==9||f==15||f==22||f==29||f==45||f==70||f==119))fwrite(scr,1,8192,F);}}fclose(F);printf("  pixel accesi al massimo %d\n",most);ok(!oob&&most>900&&most<2600,"40 rotture diverse: le schegge restano nello schermo");}
 printf("memoria: %zu byte\n",sizeof(C)-sizeof(HSApplication));
 FILE*F=fopen("schermi.bin","wb");for(auto&q:SCHERMI){C a;put(a,q[0],q[1],57,50,q[2],q[3],0);go(a);if(q[4])for(int i=0;i<q[4]*16.667+10;i++)go(a,i==0);if(q[5]>=0){a.parameter=q[5];a.value[q[5]]=q[6];a.text_ticks=9;}view(a);fwrite(scr,1,8192,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
