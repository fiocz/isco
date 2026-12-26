#pragma once
#include <cmath>
#include <cstdint>
inline uint32_t ComputePhaseIncrement(int16_t p){return 4294967296.0/16666*8.1758*pow(2,p/1536.0);}
