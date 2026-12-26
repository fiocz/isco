#define ENABLE_APP_QUADRIADE
#include "HSApplication.h"
#include "../APP_QUADRIADE.h"
#include <string>
int bad=0;void ok(bool b,const char*s){printf("%s  %s\n",b?"ok ":"NO ",s);bad+=!b;}
void tick(Quadriade&a,int c){a.ck[c]=1;a.Controller();a.ck[c]=0;for(int i=0;i<999;i++)a.Controller();}
std::string nm(int cv){const char*N[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};return cv%128?"stonata":N[cv/128%12]+std::to_string(cv/1536+1);}
std::string out(Quadriade&a){return nm(a.out[0])+" "+nm(a.out[1])+" "+nm(a.out[2])+" "+nm(a.out[3]);}
int main(){
 const char*want[]={"C2 E2 G2 B2","C2 D#2 G2 A#2","C2 E2 G2 A#2","C2 D#2 G2 B2","C2 D#2 F#2 A#2","C2 D#2 F#2 A2","C2 E2 G#2 B2","C2 F2 G2 A#2"};bool g=true;
 for(int t=0;t<8;t++){Quadriade a;Quadriade::Saved s=a.Save();s.note[0]=12;s.chord[0]=t;a.Restore(s);a.Controller();printf("    %s\n",out(a).c_str());g&=out(a)==want[t];}
 ok(g,"gli 8 accordi su C, note controllate a mano");
 {Quadriade a;const char*q[]={"C3 D#3 G3 A#3","G#2 C3 D#3 G3","F2 G#2 C3 D#3","G2 B2 D3 F3"};bool k=true;for(int i=0;i<4;i++){tick(a,0);k&=out(a)==q[i];}ok(k,"TR1 avanza: Cmin7, G#magg7, Fmin7, G7");
  for(int i=0;i<4;i++)tick(a,0);tick(a,0);ok(out(a)==q[0],"dopo 8 passi ricomincia");
  tick(a,0);tick(a,0);tick(a,1);tick(a,0);ok(out(a)==q[0],"TR2: il clock dopo suona il primo passo");
  tick(a,0);a.ck[0]=a.ck[1]=1;a.Controller();a.ck[0]=a.ck[1]=0;ok(out(a)==q[0],"TR1 e TR2 insieme: primo passo");
  tick(a,0);tick(a,0);a.ck[0]=1;a.Controller();a.ck[0]=0;for(int i=0;i<50;i++)a.Controller();a.ck[1]=1;a.Controller();a.ck[1]=0;a.Controller();ok(out(a)==q[0],"TR2 appena dopo il clock: primo passo subito");}
 {Quadriade a;for(int i=0;i<6;i++)tick(a,0);a.TurnStep(1);a.TurnStep(1);a.EndHere();tick(a,0);ok(out(a)=="C3 D#3 G3 A#3","accorciata a 3 mentre suona il 6: riparte dal primo");tick(a,0);tick(a,0);tick(a,0);ok(out(a)=="C3 D#3 G3 A#3","sequenza lunga 3");}
 {auto&a=quadriade_instance;QUADRIADE_init();auto e=[](int c,int v){QUADRIADE_handleEncoderEvent({UI::EVENT_ENCODER,c,v});};
  e(OC::CONTROL_ENCODER_L,-1);e(OC::CONTROL_ENCODER_R,99);QUADRIADE_handleButtonEvent({UI::EVENT_BUTTON_PRESS,OC::CONTROL_BUTTON_R,0});for(int i=0;i<6;i++)e(OC::CONTROL_ENCODER_R,-1);
  auto s=a.Save();ok(s.note[7]==47&&s.chord[7]==4,"encoder: passo, nota con limite, accordo");
  char b[32],c[32];size_t n=QUADRIADE_save(b);Quadriade::Saved z;memset(&z,255,sizeof z);a.Restore(z);auto y=a.Save();ok(y.note[0]==47&&y.chord[0]==7&&y.length==8,"dati rovinati riportati nei limiti");
  QUADRIADE_restore(b);QUADRIADE_save(c);ok(n==17&&!memcmp(b,c,n),"salva e ricarica (17 byte)");}
 {int mx=0;for(int n=0;n<48;n++)for(int t=0;t<8;t++)for(int ed=0;ed<2;ed++){Quadriade a;auto s=a.Save();s.note[n%8]=n;s.chord[n%8]=t;s.note[(n+3)%8]=47-n;a.Restore(s);for(int i=0;i<n%8;i++)a.TurnStep(1);if(ed)a.ToggleValue();a.Controller();a.View();tick(a,0);a.View();mx=std::max(mx,a.out[3]);}
  printf("tensione massima %.2f V\n",mx/1536.);ok(!oob,"schermo sempre nei bordi, tutte le note e gli accordi");}
 FILE*F=fopen("schermi.pgm","wb");const int S=5;fprintf(F,"P5 %d %d 255\n",260*S,132*S);static bool all[132][260];
 for(int k=0;k<4;k++){Quadriade a;for(int i=0;i<k*2;i++){a.TurnStep(1);tick(a,0);}if(k==2)a.ToggleValue();if(k==3){a.TurnStep(-1);a.EndHere();a.TurnValue(-9);}memset(scr,0,sizeof scr);a.View();for(int y=0;y<64;y++)for(int x=0;x<128;x++)all[y+68*(k/2)][x+132*(k%2)]=scr[y][x];}
 for(int y=0;y<132*S;y++)for(int x=0;x<260*S;x++){int Y=y/S,X=x/S;fputc((Y>=64&&Y<68)||(X>=128&&X<132)?90:all[Y][X]?255:0,F);}fclose(F);
 return bad;}
