#define ENABLE_APP_DADI
#include <string>
#include <vector>
#include "HSApplication.h"
#include "OC_ADC.h"
#define private public // solo per la prova: guardo dentro l'app
#include "../APP_DADI.h"
#undef private
// Uso: prova suono_prototipo.bin ingresso.bin facce_prototipo.bin
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using C=Dadi;
template<class T>std::vector<T> rd(const char*f){std::vector<T> v;T x;FILE*F=fopen(f,"rb");while(F&&fread(&x,sizeof x,1,F)==1)v.push_back(x);if(F)fclose(F);return v;}
void clean(){memset(suono_cells,0,SUONO_CELLS);}
void put(C&a,int l,int r,int chance=100,int mix=100,int rev=0){C::Saved s{{(uint8_t)chance,(uint8_t)mix,(uint8_t)rev},(uint8_t)((l-1)*6+r-1),3};a.Restore(s);}
void go(C&a,bool roll=0,bool pair=0){a.ck[0]=roll;a.ck[1]=pair;a.Controller();a.ck[0]=a.ck[1]=0;}
void wave(int i,double amp=.5,double f=250){OC::ADC::Fake()=lround(32768*.6*amp*sin(i*f*6.283185/16667));} // .5 = 1,5 V
void view(C&a){memset(scr,0,sizeof scr);a.View();}
int main(int c,char**v){
 if(c>3){auto y=rd<int16_t>(v[1]),x=rd<int16_t>(v[2]);auto f=rd<uint8_t>(v[3]);clean();C a;a.Start();a.value[0]=100;int same=0;double s[7]={},o[7]={},m[7]={};
  for(size_t i=0;i<x.size();i++){++a.ticks;if(i&&i%4167==0)a.Roll(false,0,0,100);int w=a.Tick(x[i]);if(i%4167==4000)same+=i<4167||f[i/4167]==a.left*10+a.right;if(i<4167)continue;s[a.left]+=(double)w*w;o[a.left]+=(double)y[i]*y[i];m[a.left]+=(double)w*y[i];}
  bool g=true;printf("  quanto somiglia, faccia per faccia:");for(int i=1;i<7;i++){double q=m[i]/sqrt(s[i]*o[i]);printf(" %.4f",q);g&=q>.995&&fabs(sqrt(s[i]/o[i])-1)<.04;}puts("");ok(g&&x.size()>99999,"il suono e' quello del prototipo");ok(same==(int)f.size(),"e i tiri sono gli stessi");}
 else ok(false,"mancano i dati del prototipo");
 {int n[2][7]={},hits=0,twin=0;C a;a.value[0]=50;a.value[2]=0;for(int i=0;i<36000;i++){go(a,1);n[0][a.left]++;n[1][a.right]++;hits+=a.hit;twin+=a.left==a.right;}bool g=n[0][0]+n[1][0]==0;for(auto&r:n)for(int i=1;i<7;i++)g&=abs(r[i]-6000)<350;ok(g&&abs(twin-6000)<350,"dadi non truccati");ok(abs(hits-18000)<500,"Chance 50: colpisce una volta su due");}
 {bool g=true;for(int k=1;k<7;k++){clean();C a;a.in[1]=k*1536+200;a.in[2]=(7-k)*1536-200;for(int i=0;i<40;i++){go(a,1);g&=a.left==k&&a.right==7-k;}}ok(g,"CV2 e CV3 scelgono il dado, 1 V per faccia");
  C a;a.value[0]=0;int n=0;for(int i=0;i<900;i++){go(a,1);n+=a.hit;}g=n==0;a.in[3]=9216;for(int i=0;i<900;i++){go(a,1);n+=a.hit;}ok(g&&n==900,"Chance 0 mai; CV4 a 6 V sempre");
  C b;b.gt[2]=1;int l=b.left,r=0;for(int i=0;i<99;i++){go(b,1);g&=b.left==l;r|=1<<b.right;}b.gt[2]=0;b.gt[3]=1;go(b);l=b.right;r=r==126;int q=0;for(int i=0;i<99;i++){go(b,1);g&=b.right==l;q|=1<<b.left;}ok(g&&r&&q==126,"TR3 ferma il sinistro, TR4 il destro; l'altro gira");
  C d;d.value[0]=0;g=true;for(int i=0;i<99;i++){go(d,0,1);g&=d.hit&&d.left==d.right;}ok(g,"TR2: sempre un doppio, anche con Chance 0");
  g=true;for(int n=1;n<7;n++){clean();C e;put(e,2,n);for(int i=0;i<24000;i++)go(e,i&&i%6000==0);int t=e.trg[3];for(int i=0;i<6000;i++)go(e,i==0);g&=e.trg[3]-t==n&&e.out[2]==n*768;}ok(g,"D: un trigger per pezzo; C: la somma dei dadi");}
 {double worst=0,quiet=9;int top=0;for(int l=1;l<7;l++)for(int r=1;r<7;r++){clean();C a;put(a,l,r);double s=0,p=0;int n=0;for(int i=0;i<40000;i++){wave(i,.5,30);go(a,i&&i%5000==0);if(i>10000){double y=a.out[0]/4608.;s+=y*y;n++;if(l<6)worst=max(worst,fabs(y-p));p=y;top=max(top,abs(a.out[0]));}}quiet=min(quiet,sqrt(s/n));}printf("  salto piu' grande %.3f, livello minimo %.2f\n",worst,quiet);ok(worst<.25&&quiet>.12&&top<=4608,"36 combinazioni: niente schiocchi, nessuna muta");}
 {bool g=true;for(int beat:{400,2500,18900})for(int l=1;l<7;l++)for(int r=1;r<7;r++){clean();C a;put(a,l,r);for(int i=0;i<beat*6;i++){go(a,i&&i%beat==0);if(i>beat)g&=a.on;}}ok(g,"con trigger velocissimi e lentissimi nessun effetto si spegne prima");}
 {bool g=true;for(int q=0;q<2;q++){clean();C a;put(a,1,3,q?100:0,q?0:100);for(int i=0;i<30000;i++){wave(i);go(a,i%4000==0);g&=abs(a.out[0]-a.out[1])<2;}}ok(g,"Chance 0 o Mix 0: A passa pulito");
  clean();C a;put(a,5,3);for(int i=0;i<70000;i++){wave(i);go(a,i<20000&&i%4000==0);}int w=0;for(int i=0;i<900;i++){wave(i);go(a);w=max(w,abs(a.out[0]-a.out[1]));}ok(w<3&&!a.on,"fermi i trigger, torna pulito");
  int w2=0;for(int i=0;i<4000;i++){wave(70000+i,.5,250);go(a);if(i>3000)w2=max(w2,abs(a.out[1]-(int)lround(4608*.5*sin((70000+i)*250*6.283185/16667))));}printf("  B si scosta dall'ingresso di %.0f mV\n",w2/1.536);ok(w2<120,"B: il suono pulito");}
 {auto tail=[](int l,int r,int rev,int wait){clean();C a;put(a,l,r,100,100,rev);for(int i=0;i<9000;i++){wave(i);go(a,i==4000);}a.held[0]=a.held[1]=false;a.value[0]=0;OC::ADC::Fake()=0;go(a,1);a.value[2]=rev;double s=0;for(int i=0;i<wait+1667;i++){go(a);if(i>=wait)s+=a.out[0]*(double)a.out[0];}return sqrt(s/1667)/1536;};
  double x=tail(3,2,80,3000),y=tail(3,3,80,3000),z=tail(3,3,20,16000),k=tail(3,3,80,16000),e=tail(3,3,50,150000);printf("  volt di coda: senza doppio %.3f, doppio %.3f; dopo un secondo, Reverb 20 %.3f, 80 %.3f; dopo nove %.4f\n",x,y,z,k,e);ok(x<.002&&y>.05,"riverbero solo ai doppi");ok(k>z*4&&e<.002,"Reverb allunga la coda, e poi tace");
  clean();C a;int m=0;a.value[2]=100;for(int i=0;i<300000;i++){wave(i,1);go(a,0,i%900==0);m=max(m,abs(a.out[0]));}ok(m<=4608,"doppi a raffica, tutto al massimo: non esplode");}
 {DADI_init();auto e=[](int c,int v){DADI_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){DADI_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};auto&a=dadi_instance;auto text=[&]{view(a);int n=0;for(int y=45;y<60;y++)for(int x=62;x<66;x++)n+=scr[y][x];return n>0;};for(int i=0;i<9000;i++)go(a);
  bool g=!text();e(OC::CONTROL_ENCODER_L,-1);g&=a.value[0]==75&&text();e(OC::CONTROL_ENCODER_R,-2);g&=a.value[1]==90;b(OC::CONTROL_BUTTON_R);e(OC::CONTROL_ENCODER_R,1);g&=a.value[2]==55&&text();for(int i=0;i<42000;i++)go(a);g&=!text();ok(g,"encoder: Chance, Mix, Reverb; le scritte spariscono");
  auto t=a.rolled[0];b(OC::CONTROL_BUTTON_L);go(a);g=a.rolled[0]!=t;b(OC::CONTROL_BUTTON_UP);b(OC::CONTROL_BUTTON_DOWN);int l=a.left,r=a.right;for(int i=0;i<50;i++){b(OC::CONTROL_BUTTON_L);go(a);g&=a.left==l&&a.right==r;}for(int i=0;i<9000;i++)go(a);view(a);g&=scr[63][32]&&scr[63][96];b(OC::CONTROL_BUTTON_UP);r=0;for(int i=0;i<99;i++){b(OC::CONTROL_BUTTON_L);go(a);r|=1<<a.left;}ok(g&&r==126,"encoder sinistro tira; i pulsanti fermano i dadi");
  uint8_t x[16],y[16],z[16];memset(z,255,16);size_t k=DADI_save(x);DADI_restore(z);g=a.left==6&&a.right==6&&a.value[0]==100;DADI_restore(x);DADI_save(y);printf("  byte salvati: %zu\n",k);ok(g&&!memcmp(x,y,k),"salva e ricarica, dati rovinati nei limiti");}
 {C a;int m=0;bool g=true;for(int i=0;i<60000;i++){for(int k=0;k<4;k++)a.in[k]=rand()%16000-6000;OC::ADC::Fake()=rand()%65536-32768;if(rand()%20==0)a.gt[2]=!a.gt[2];if(rand()%20==0)a.gt[3]=!a.gt[3];go(a,rand()%3==0,rand()%9==0);for(int n=rand()%90;n--;)go(a);if(i%500==0)for(int n=40000;n--;)go(a);if(rand()%5==0)a.TurnRight(rand()%2?1:-1);if(rand()%9==0)a.NextParameter();if(rand()%15==0)a.Hold(rand()%2);if(i%10==0)view(a);for(int k=0;k<2;k++)m=max(m,abs(a.out[k]));g&=a.out[2]>=0&&a.out[2]<=7680;}ok(!oob&&m<=4608&&g,"60000 mosse a caso: uscite nei limiti, schermo nei bordi");}
 {clean();FILE*F=fopen("schermi.bin","wb");for(int n=1;n<7;n++)for(int t:{5000,6000}){clean();C a;put(a,6,n);for(int i=0;i<9000+t;i++)go(a,i==9000);view(a);fwrite(scr,1,8192,F);}for(int l=1;l<9;l++)for(int t:{60,1700,7000,8600}){C a;put(a,min(l,6),l==7?6:l==6?6:l==8?3:4,l==8?0:100,100,80);if(l<8)a.held[0]=false;a.in[1]=min(l,6)*1536;for(int i=0;i<15000;i++){wave(i);go(a,i==2000||i==12000);}a.in[1]=min(l,6)*1536;for(int i=0;i<8000+t;i++){wave(i);go(a,i==0||i==8000);}if(l==7&&t>5000)a.Show(t>8000?2:0);view(a);fwrite(scr,1,8192,F);}fclose(F);}
 printf("memoria: %zu byte\n%s\n",sizeof(C)-sizeof(HSApplication),bad?"CI SONO ERRORI":"tutto a posto");return bad;}
