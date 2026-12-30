#pragma once
// Finto modulo: stesse funzioni che l'app usa in Phazerville
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <map>
#define constrain(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
#define HSAPPLICATION_3V 4608
namespace OC{struct DAC{static constexpr int kOctaveZero=3;};enum AppEvent{APP_EVENT_SUSPEND,APP_EVENT_RESUME};enum{CONTROL_BUTTON_L,CONTROL_BUTTON_R,CONTROL_BUTTON_UP,CONTROL_ENCODER_L,CONTROL_ENCODER_R,CONTROL_BUTTON_DOWN};}
namespace UI{enum{EVENT_BUTTON_PRESS,EVENT_ENCODER};struct Event{int type,control,value;};}
inline bool scr[64][128],oob;inline int px_,py_;
inline void set(int x,int y,bool v){if(x<0||y<0||x>127||y>63){oob=true;return;}scr[y][x]=v;}
struct G{void clearRect(int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)set(x+i,y+j,0);}};inline G graphics;
inline void gfxPixel(int x,int y){set(x,y,1);}
inline void gfxInvert(int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++){if(x+i<0||y+j<0||x+i>127||y+j>63)oob=true;else scr[y+j][x+i]^=1;}}
inline void gfxBitmap(int x,int y,int w,const uint8_t*d){for(int i=0;i<w;i++)for(int b=0;b<8;b++)if(d[i]>>b&1)set(x+i,y+b,1);}
inline long random(long n){return n>0?rand()%n:0;}
using std::min;using std::max;
inline void gfxRect(int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)set(x+i,y+j,1);}
inline void gfxLine(int x,int y,int X,int Y){int n=std::max({abs(X-x),abs(Y-y),1});for(int i=0;i<=n;i++)set(x+lround((X-x)*(double)i/n),y+lround((Y-y)*(double)i/n),1);}
inline std::map<char,const char*> font={{'A',"0E11111F111111"},{'B',"1E11111E11111E"},{'D',"1C12111111121C"},{'E',"1F10101E10101F"},{'G',"0E11101711110F"},{'M',"111B1515111111"},{'S',"0F10100E01011E"},{'a',"00000E010F110F"},{'g',"000F11110F010E"},{'i',"04000C0404040E"},{'n',"00001619111111"},{'m',"00001A15151111"},{'u',"0000111111130D"},{'#',"0A0A1F0A1F0A0A"},{'0',"0E11131519110E"},{'1',"040C040404040E"},{'2',"0E11010204081F"},{'3',"1F02040201110E"},{'4',"02060A121F0202"},{'5',"1F101E0101110E"},{'6',"0608101E11110E"},{'7',"1F010204080808"},{'8',"0E11110E11110E"},{'9',"0E11110F01020C"},{'.',"00000000000C0C"},{'%',"18190204081303"},{'/',"00010204081000"},{'x',"0000110A040A11"},{'H',"1111111F111111"},{'z',"00001F0204081F"},{'s',"00000E100E011E"},{'e',"00000E111F100E"},{'c',"00000E1010110E"},{'F',"1F10101E101010"},{'o',"00000E1111110E"},{'l',"0C04040404040E"},{'d',"01010D1311110F"},{'C',"0E11101010110E"},{'k',"10101214181412"}};
inline void gfxPrint(const char*s){for(;*s;s++,px_+=6){const char*g=font[*s];if(!g){printf("manca %c\n",*s);continue;}for(int r=0;r<7;r++){int b=strtol(std::string(g+2*r,2).c_str(),0,16);for(int c=0;c<5;c++)if(b>>(4-c)&1)set(px_+c,py_+r,1);}}}
inline void gfxPrint(int n){gfxPrint(std::to_string(n).c_str());}
inline void gfxPrint(int x,int y,const char*s){px_=x;py_=y;gfxPrint(s);}
inline void gfxPrint(int x,int y,int n){px_=x;py_=y;gfxPrint(n);}
namespace OC{struct ADC{static int&Fake(){static int v=0;return v;}static int&Calls(){static int n=0;return n;}static void KeepFast(){Calls()++;}static int fast_value(int){return Fake();}};}
using ADC_CHANNEL=int;
struct HSApplication{int in[4]={},out[4]={},trg[4]={};bool ck[4]={},gt[4]={};bool Gate(int c){return gt[c];}
virtual void Start()=0;virtual void Controller()=0;virtual void View()=0;virtual void Resume()=0;
void BaseController(){Controller();}void BaseStart(){Start();}void BaseView(){View();}
int In(int c){return in[c];}bool Clock(int c){return ck[c];}void Out(int c,int v){out[c]=v;}void ClockOut(int c,int=100){trg[c]++;}
void Modulate(int&p,int c,int a,int b){p=constrain(p+in[c]*b/9216,a,b);}};
