#define ENABLE_APP_PENTACOLO
#include <string>
#include <vector>
#include <set>
#include "HSApplication.h"
#include "../APP_PENTACOLO.h"
// Uso: prova ref.bin qz.bin (schermi e scale presi dal prototipo)
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using P=Pentacolo;
void run(P&a,int n){for(int i=0;i<n;i++)a.Controller();}
void trig(P&a,int c,int w=99){a.ck[c]=1;a.Controller();a.ck[c]=0;run(a,w);}
std::vector<unsigned char> rd(const char*f){std::vector<unsigned char> v;FILE*F=fopen(f,"rb");int c;while(F&&(c=fgetc(F))!=EOF)v.push_back(c);if(F)fclose(F);return v;}
P::Saved S(int ch,int bl,int sh){P p;auto s=p.Save();s.chaos=ch;s.blood=bl;s.shape=sh;return s;}
void view(P&a){memset(scr,0,sizeof scr);a.View();}
int diff(const unsigned char*r){int d=0;for(int i=0;i<8192;i++)d+=scr[i/128][i%128]!=(r[i>>3]>>(i&7)&1);return d;}
int main(int c,char**v){
 int cnt[]={5,12,12,12};
 if(c>2){auto R=rd(v[1]),Q=rd(v[2]);const int AGE[]={1,700,1500,2166,3000,3700,5000,6500,7166,7200};size_t f=0;int worst=0,tot=0;
  for(int s=0;s<4;s++)for(int i=0;i<cnt[s];i++)for(int g:AGE){P a;a.Restore(S(0,0,s));for(int k=0;k<i;k++)trig(a,0,0);run(a,8000);trig(a,0,g);view(a);int d=diff(&R[1024*f++]);worst=max(worst,d);tot+=d;}
  printf("rette: %zu schermi, al massimo %d pixel diversi, %d in tutto\n",f,worst,tot);ok(worst<=4,"figure e rette come nel prototipo (al massimo 2 pixel spostati di uno)");
  int w=0;for(int s=0;s<4;s++)for(int b=0;b<8;b++)for(int q=0;q<3;q++){P a;a.Restore(S((const int[]){0,45,100}[(s+b)%3],b,s));for(int k=0;k<(q?q:3);k++)a.TurnParameter(1);view(a);w=max(w,diff(&R[1024*f++]));}
  ok(w==0&&f*1024==R.size(),"scritte identiche al prototipo, 96 schermi");
  bool g=Q.size()==384;for(int b=0;b<8;b++)for(int n=0;n<48;n++){P a;auto s=S(0,b,0);s.note[0]=n;a.Restore(s);trig(a,0);g&=a.out[0]==Q[b*48+n]*128;}ok(g,"scale: 384 note agganciate come nel prototipo");}
 else ok(false,"mancano i dati del prototipo");
 {bool g=true;for(int s=0;s<4;s++){P a;auto z=S(0,7,s);a.Restore(z);int pos[4],o[4]={};for(int k=0;k<4;k++)pos[k]=s?k*3:k;for(int i=0;i<4000;i++){int k=rand()%4;trig(a,k,3);o[k]=z.note[pos[k]]*128;pos[k]=(pos[k]+1)%cnt[s];for(int j=0;j<4;j++)g&=a.out[j]==o[j];}auto y=a.Save();g&=!memcmp(&y,&z,sizeof y);}ok(g,"ogni trigger muove solo la sua voce; con Chaos 0 le note restano fisse");}
 {P a;auto z=S(0,7,0);a.Restore(z);for(int k=0;k<4;k++)a.ck[k]=1;a.Controller();ok(a.out[0]==12*128&&a.out[1]==31*128&&a.out[2]==24*128&&a.out[3]==3*128,"quattro trigger insieme: quattro note insieme");}
 for(int ch:{25,100}){P a;auto z=S(ch,0,1);a.Restore(z);int n=20000,k=0;for(int i=0;i<n;i++){auto p=a.Save();trig(a,0,0);auto q=a.Save();k+=!!memcmp(&p,&q,sizeof p);}printf("Chaos %d%%: cambiate %.1f%%\n",ch,100.*k/n);ok(fabs(100.*k/n-ch)<1.5,"percentuale di Chaos giusta");}
 {bool g=true;std::set<int> all;for(int b=0;b<8;b++){P a;a.Restore(S(100,b,1));std::set<int> pc;int last=-1;for(int i=0;i<12*400;i++){auto p=a.Save();trig(a,1,0);int n=a.out[1]/128;g&=n>=0&&n<48&&a.out[1]%128==0;pc.insert(n%12);all.insert(n);(void)last;(void)p;}const int size[]={7,7,7,7,7,7,8,12};g&=(int)pc.size()==size[b];}ok(g&&all.size()==48,"Chaos resta nella scala e copre tutto da C1 a B4");}
 {P a;a.Restore(S(0,7,1));auto p=a.Save();a.TurnParameter(1);a.TurnValue(1);a.TurnValue(-1);auto q=a.Save();ok(!memcmp(&p,&q,sizeof p),"cambi scala e torni: stesse note");a.NewNotes();q=a.Save();bool g=true;for(int i=0;i<12;i++)g&=p.note[i]!=q.note[i];ok(g,"note nuove: cambiano tutte e dodici");}
 {P a;a.TurnValue(1);view(a);bool t=scr[1][2];run(a,41600);view(a);bool u=scr[1][2];run(a,100);view(a);int d=0;for(int y=0;y<7;y++)for(int x=0;x<20;x++)d+=scr[y][x];ok(t&&u&&!d,"scritte solo quando giri, poi spariscono dopo 2,5 s");a.NewNotes();view(a);d=0;for(int y=0;y<7;y++)for(int x=0;x<20;x++)d+=scr[y][x];ok(!d,"premere per note nuove non mostra scritte");}
 {PENTACOLO_init();auto e=[](int c,int v){PENTACOLO_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};for(int i=0;i<9;i++)e(OC::CONTROL_ENCODER_R,1);e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_R,-1);e(OC::CONTROL_ENCODER_L,1);e(OC::CONTROL_ENCODER_R,3);PENTACOLO_handleButtonEvent({UI::EVENT_BUTTON_PRESS,OC::CONTROL_BUTTON_R,0});auto s=pentacolo_instance.Save();ok(s.chaos==45&&s.blood==7&&s.shape==1,"encoder: Chaos 45, Cromatica, Dodici");
  char x[32],y[32];size_t n=PENTACOLO_save(x);P::Saved z;memset(&z,255,sizeof z);pentacolo_instance.Restore(z);for(int i=0;i<50;i++)trig(pentacolo_instance,i%4);view(pentacolo_instance);auto q=pentacolo_instance.Save();ok(q.chaos==100&&q.blood<8&&q.shape<4&&!oob,"dati rovinati nei limiti");PENTACOLO_restore(x);PENTACOLO_save(y);printf("byte salvati: %zu\n",n);ok(!memcmp(x,y,n)&&n==PENTACOLO_storageSize(),"salva e ricarica");}
 {P a;for(int i=0;i<60000;i++){if(rand()%5==0)a.TurnParameter(rand()%2?1:-1);if(rand()%5==0)a.TurnValue(rand()%2?1:-1);if(rand()%50==0)a.NewNotes();trig(a,rand()%4,rand()%300);if(i%5==0)view(a);}ok(!oob,"60000 trigger a caso cambiando forma: schermo sempre nei bordi");}
 // --- CV1 reset, CV2 Chaos ---
 {auto z=S(0,7,1);auto first=[&](P&a){bool g=true;for(int k=0;k<4;k++){trig(a,k,999);g&=a.out[k]==z.note[k*3]*128;}return g;};auto rst=[](P&a){a.in[0]=5*1536;run(a,20);a.in[0]=0;run(a,300);};
  P a;a.Restore(z);for(int i=0;i<17;i++)trig(a,i%3,999);int o[4];memcpy(o,a.out,sizeof o);rst(a);ok(!memcmp(o,a.out,sizeof o),"reset da solo: nessuna nota nuova");ok(first(a),"poi ogni voce riparte dalla sua prima punta");
  for(int i=0;i<5;i++)trig(a,0,999);a.in[0]=5*1536;trig(a,0,50);bool g=a.out[0]==z.note[0]*128;a.in[0]=0;run(a,300);trig(a,0,999);ok(g&&a.out[0]==z.note[1]*128,"reset e trigger insieme: prima punta, poi la seconda");
  for(int i=0;i<5;i++)trig(a,0,999);trig(a,0,40);rst(a);g=a.out[0]==z.note[0]*128;trig(a,0,999);ok(g&&a.out[0]==z.note[1]*128,"reset 2 ms dopo il trigger: prima punta subito, poi la seconda");
  rst(a);trig(a,0,40);rst(a);g=a.out[0]==z.note[0]*128;trig(a,0,999);ok(g&&a.out[0]==z.note[1]*128,"reset 2 ms dopo la prima punta: non la ripete");
  rst(a);a.in[0]=5*1536;run(a,99);g=true;for(int i=0;i<24;i++){trig(a,1,999);g&=a.out[1]==z.note[(3+i)%12]*128;a.in[0]=i%2?1600:3500;}ok(g,"gate tenuto alto o che balla sopra 1 V: un solo reset");}
 {auto pct=[](int ch,int volt){P a;a.Restore(S(ch,0,1));a.in[1]=volt*1536;int k=0;for(int i=0;i<20000;i++){auto p=a.Save();trig(a,0,0);auto q=a.Save();k+=!!memcmp(p.note,q.note,12);}ok(a.Save().chaos==ch,"  il valore scelto non cambia");return k/200.;};
  double A=pct(0,3),B=pct(0,6),C=pct(50,-3),D=pct(80,5),E=pct(20,3);printf("Chaos: 0+3V %.1f%%, 0+6V %.1f%%, 50-3V %.1f%%, 80+5V %.1f%%, 20+3V %.1f%%\n",A,B,C,D,E);ok(fabs(A-50)<1.5&&B==100&&C==0&&D==100&&fabs(E-70)<1.5,"CV2 si somma a Chaos e resta tra 0 e 100");}
 {P a;for(int i=0;i<40000;i++){a.in[0]=rand()%12000-4000;a.in[1]=rand()%14000-5000;if(rand()%9==0){a.TurnParameter(1);a.TurnValue(1);}trig(a,rand()%4,rand()%200);if(i%5==0)view(a);for(int k=0;k<4;k++)if(a.out[k]<0||a.out[k]>47*128)oob=true;}ok(!oob,"CV a caso: note e schermo sempre nei limiti");}
 FILE*F=fopen("schermi.pgm","wb");const int K=4;fprintf(F,"P5 %d %d 255\n",260*K,132*K);static bool all[132][260];
 for(int k=0;k<4;k++){P a;a.Restore(S(45,6,k==3?0:k));if(k==3){a.TurnParameter(-1);trig(a,2,1200);}for(int j=0;j<4&&k<3;j++)trig(a,j,k?700:900);view(a);for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/2)][x+132*(k%2)]=scr[y][x];}
 for(int y=0;y<132*K;y++)for(int x=0;x<260*K;x++){int Y=y/K,X=x/K;fputc((Y>=64&&Y<68)||(X>=128&&X<132)?90:all[Y][X]?255:0,F);}fclose(F);
 printf("%s\n",bad?"CI SONO ERRORI":"tutto a posto");return bad;}
