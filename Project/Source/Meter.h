#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
namespace live {
// A step is a 32nd note. A bar of 4/4 has 32 of them, the longest bar 64.
inline constexpr int steps=32, perBeat=steps/4, maxBars=4, mostBars=8, cycleSteps=steps*maxBars, maxMs=5000;
inline constexpr int mostSteps=2*steps, cellCount=2*cycleSteps;
// Where step i of a bar is stored. The first 32 steps of the four bars come
// first, just as in every version up to 0.9.6, and the rest of longer bars after
// them. So a bar keeps all its hits when the time signature changes and back.
// A Part of eight bars uses that second half for bars five to eight. Its bars can
// have 32 steps at most.
inline constexpr int spot(int bar,int i){return i<steps?bar*steps+i:cycleSteps+bar*steps+i-steps;}
inline constexpr int barOf(int at,int bars=maxBars){return bars>maxBars?at/steps:at/steps%maxBars;}
inline constexpr int stepOf(int at,int bars=maxBars){return at%steps+(bars<=maxBars&&at>=cycleSteps?steps:0);}
// How a pattern divides its beats: 0 as the style does, 1 to 101 eighths with a
// swing of 0 to 100, 128 to 228 the same for sixteenths, and five notes to a beat.
inline constexpr int quintuplets=255;
inline constexpr bool validFeel(int feel){return (feel>=0&&feel<=101)||(feel>=128&&feel<=228)||feel==quintuplets;}
// The time signature: "top" notes of the length 1/"bottom" make a bar.
struct Meter{
 int top=4,bottom=4;
 bool operator==(const Meter&)const=default;
 int steps()const{return top*live::steps/bottom;}
 double quarters()const{return 4.*top/bottom;}
 // From two eighths up to two whole notes, in at most 16 parts.
 static int least(int bottom){return std::max(1,bottom/4);}
 static int most(int bottom){return std::min(16,2*bottom);}
 bool valid()const{return (bottom==2||bottom==4||bottom==8||bottom==16)&&top>=least(bottom)&&top<=most(bottom);}
 // The nearest one there is with this lower number.
 static Meter fit(int top,int bottom){return {std::clamp(top,least(bottom),most(bottom)),bottom};}
 // 6/8, 9/8 and 12/8 are felt in groups of three.
 bool compound()const{return bottom>=8&&top%3==0&&top>=6;}
 // Steps from one written note to the next, and from one felt beat to the next.
 int note()const{return live::steps/bottom;}
 int beat()const{return note()*(compound()?3:1);}
 int beats()const{return top/(compound()?3:1);}
 // The first beat, and the middle of a bar with four, six or eight.
 bool strong(int i)const{return i==0||(beats()>=4&&beats()%2==0&&i*2==steps());}
 // Swing divides quarters and eighths. A bar in eighths already has its triplets.
 bool swings()const{return bottom<=4;}
 static Meter read(const char* text){
  char* end=nullptr;Meter m;m.top=int(std::strtol(text,&end,10));m.bottom=end&&*end=='/'?int(std::strtol(end+1,nullptr,10)):0;
  return m.valid()?m:Meter{};
 }
};
}
