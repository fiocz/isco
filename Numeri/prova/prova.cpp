#define ENABLE_APP_NUMERI
#include "HSApplication.h"
#include "../APP_NUMERI.h"
#include <string>
#include <vector>
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
using Q=Numeri;
void run(Q&a,int n){for(int i=0;i<n;i++)a.Controller();}
void tick(Q&a,int c,int w=999){a.ck[c]=1;a.Controller();a.ck[c]=0;run(a,w);}
void rst(Q&a,int w=999){a.in[0]=5*1536;run(a,20);a.in[0]=0;run(a,w);}
int fired(Q&a,int c,int w=999){int o[4];for(int i=0;i<4;i++)o[i]=a.trg[i];tick(a,c,w);int m=0;for(int i=0;i<4;i++)m|=(a.trg[i]-o[i])<<(i*4);return m;}
int main(){
 {Q a;int L[]={16,12,7,5};std::vector<int> P[]={{1,5,9,13},{5,11},{1,3,5},{1,4}};bool g=true;
  for(int s=0;s<3360;s++){int w=0;for(int t=0;t<4;t++)for(int p:P[t])if(s%L[t]+1==p)w|=1<<(t*4);g&=fired(a,0,300)==w;}
  ok(g,"TR1 per tutti: trigger giusti per 3360 passi, lunghezze 16 12 7 5");}
 {Q a;a.TurnTrack(1);a.TurnTrack(1);a.ToggleClock();int f=0,n=0;for(int i=0;i<35;i++){f|=fired(a,0);}ok(!(f&0xf00)&&(f&0xf0ff),"C su TR3: TR1 non lo muove piu', gli altri si");
  for(int i=0;i<7;i++){int x=fired(a,2);n+=(x>>8)&1;f=x&~0xf00;if(f)n=99;}ok(n==3,"TR3 muove solo C, 3 trigger in 7 passi");
  a.ToggleClock();ok(fired(a,2)==0,"tornato su TR1, TR3 non fa niente");}
 {Q a;a.ToggleClock();ok(a.Save().own_clock==0,"A resta sempre su TR1");for(int i=0;i<3;i++){a.TurnTrack(1);a.ToggleClock();}int c[4]={};for(int t=1;t<4;t++)for(int i=0;i<16;i++){int x=fired(a,t);for(int k=0;k<4;k++)c[k]+=(x>>(4*k))&15;}
  ok(!c[0]&&c[1]&&c[2]&&c[3],"B, C e D ognuno sul suo ingresso");}
 {Q a;for(int i=0;i<10;i++)tick(a,0);rst(a);ok(fired(a,0)==0x1101,"reset su CV1: il clock dopo suona il passo 1 di tutti");
  for(int i=0;i<6;i++)tick(a,0);a.in[0]=7680;ok(fired(a,0)==0x1101,"clock e reset insieme: passo 1, una volta sola");a.in[0]=0;run(a,99);
  for(int i=0;i<6;i++)tick(a,0);tick(a,0,40);int o=a.trg[0];rst(a);ok(a.trg[0]==o+1,"reset 2 ms dopo il clock: passo 1 subito");ok(fired(a,0)==0,"e poi prosegue dal passo 2");}
 {NUMERI_init();auto&a=numeri_instance;auto e=[](int c,int v){NUMERI_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};auto b=[](int c){NUMERI_handleButtonEvent({UI::EVENT_BUTTON_PRESS,c,0});};
  auto s0=a.Save();b(OC::CONTROL_BUTTON_R);auto s1=a.Save();ok(!memcmp(&s0,&s1,sizeof s0),"prima pressione: mostra solo la cornice");
  b(OC::CONTROL_BUTTON_R);e(OC::CONTROL_ENCODER_R,1);b(OC::CONTROL_BUTTON_R);e(OC::CONTROL_ENCODER_R,1);b(OC::CONTROL_BUTTON_L);auto s=a.Save();ok(s.pattern[0]==0x1112&&s.length[0]==3,"togli 1, metti 2, finisci a 3");
  e(OC::CONTROL_ENCODER_L,-1);b(OC::CONTROL_BUTTON_UP);ok(a.Save().own_clock==8,"pulsante su: D sul suo ingresso");
  char x[32],y[32];size_t n=NUMERI_save(x);Q::Saved z;memset(&z,255,sizeof z);a.Restore(z);ok(a.Save().length[0]==16&&a.Save().own_clock==14,"dati rovinati nei limiti");NUMERI_restore(x);NUMERI_save(y);printf("byte salvati: %zu\n",n);ok(!memcmp(x,y,n),"salva e ricarica");}
 {Q a;for(int t=0;t<4;t++){for(int i=0;i<16;i++){a.TurnStep(1);a.View();a.ToggleTrigger();a.View();}a.ToggleClock();a.TurnTrack(1);}for(int i=0;i<40;i++){tick(a,i%4);a.View();}ok(!oob,"schermo sempre nei bordi");}
 FILE*F=fopen("schermi.pgm","wb");const int S=5;fprintf(F,"P5 %d %d 255\n",260*S,132*S);static bool all[132][260];
 for(int k=0;k<4;k++){Q a;if(k)for(int i=0;i<(k==1?13:19);i++)tick(a,0);if(k==2){a.TurnTrack(1);for(int i=0;i<10;i++)a.TurnStep(1);}if(k==3){a.TurnTrack(-1);a.ToggleClock();a.TurnTrack(-1);a.ToggleClock();tick(a,2);for(int i=0;i<8;i++)a.TurnStep(1);}
  memset(scr,0,sizeof scr);a.View();for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/2)][x+132*(k%2)]=scr[y][x];}
 for(int y=0;y<132*S;y++)for(int x=0;x<260*S;x++){int Y=y/S,X=x/S;fputc((Y>=64&&Y<68)||(X>=128&&X<132)?90:all[Y][X]?255:0,F);}fclose(F);
 return bad;}
