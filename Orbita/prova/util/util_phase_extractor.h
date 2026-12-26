#pragma once
// Sostituto semplice: un giro per clock, periodo dell'ultimo clock
template<int A=0> struct PhaseExtractor{uint32_t ph=0,inc=0,t=0;void Init(){ph=0;}
uint32_t Advance(bool c,bool r,int k){if(r)ph=0;if(c){ph=0;inc=t?0xffffffffu/t*(k>=0?k+1:1)/(k<0?1-k:1):0;t=0;}t++;return ph+=inc;}};
