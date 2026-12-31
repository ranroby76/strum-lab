#pragma once
#include <atomic>
#include <algorithm>
namespace live {
// Each pick bank owns one hand. Recipes initialise the controls, then every
// coefficient can be edited. Gestures also change the contact shape and spacing.
enum HandParam {HImpact,HWood,HSlap,HNail,HFlesh,HDamp,HLength,HVelocity,HVariation,HFeed,HKind,HTap,handCount};
inline constexpr const char* gestures[]={"Nail","Flesh","String slap","Palm","Knuckle","Body tap","Rake","Snap"};
inline constexpr const char* handNames[]={"Impact","Wood","Slap","Nail","Flesh","Damping","Length","Velocity","Variation","Body feed"};
inline constexpr int handMin(int i){return i==HLength?8:0;}
inline constexpr int handMax(int i){return i==HKind?7:i==HTap?1:100;}
inline constexpr int handDefaults[]={0,64,32,60,25,0,42,72,24,54,0,0};
inline constexpr int recipes[][10]={
 {58,52,25,90,18, 0,29,74,26,43},
 {60,43, 9,11,94, 0,43,67,31,58},
 {65,40,95,38,20,60,36,72,24,52},
 {70,64,19, 5,92,76,55,66,22,69},
 {68,92,12,27,31, 0,65,63,27,78},
 {64,95, 5, 8,65, 0,85,59,24,85},
 {62,29,60,70,15,34,61,68,43,36},
 {61,36,84,86,13,15,33,85,22,48}
};
struct Hand {
 std::atomic<int> value[handCount]{};
 int operator[](int i)const noexcept{return value[i].load(std::memory_order_relaxed);}
 void reset(){for(int i=0;i<handCount;i++)value[i]=handDefaults[i];}
 bool custom()const{for(int i=0;i<handCount;i++)if((*this)[i]!=handDefaults[i])return true;return false;}
 void copy(const Hand& other){for(int i=0;i<handCount;i++)value[i]=other[i];}
 void choose(int kind){
  for(int i=0;i<10;i++)value[i]=recipes[kind][i];
  value[HKind]=kind;
 }
};
}
