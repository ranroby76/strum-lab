#pragma once
#include "Models.h"
#include "StyleSounds.h"
// Built-in Parts that pick single strings all the way through are melodies, so they stand
// in the picking roll. Styles.h and the banks keep them as strokes on numbered strings.
// Pattern::restore turns them into notes, and presets.cjs does the same for the files.
namespace live {
inline constexpr int pickedZones=8;
// The note a single string has in the picking roll: what it plays over a C chord. For each
// instrument the bass note, the alternating bass and strings 1 to 6, first in the usual
// grip and then in that of a power chord. Sequence.exe compares it with fingering().
inline constexpr signed char stringTones[2][modelCount][pickedZones]={
 {
  {48,43,67,64,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},
  {48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},
  {48,43,64,60,55,52,48,48},{48,52,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,43,64,60,55,52,48,48},{48,55,67,64,60,55,52,48},
  {48,55,64,60,55,48,48,48},{48,52,55,52,48,48,48,48},{48,55,72,67,64,60,55,48},{48,43,64,60,55,48,48,48},{48,55,64,60,55,48,48,48},
  {40,55,60,55,48,40,40,40},{48,52,55,52,48,48,48,48},{48,52,55,60,52,48,48,48},{40,43,48,43,40,40,40,40},{43,48,52,48,43,43,43,43},
  {40,48,55,52,48,40,40,40},{48,55,60,55,52,48,55,55},{48,55,60,52,48,55,55,55},{48,55,52,55,48,55,52,52},{48,55,48,55,52,48,48,48}},
 {
  {48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},
  {48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},
  {48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,60,60,60,55,48,48},{48,55,55,55,55,55,55,48},
  {48,55,55,55,55,48,48,48},{48,55,60,55,48,48,48,48},{48,55,55,55,55,55,55,48},{48,43,55,55,55,48,48,48},{48,55,60,60,55,48,48,48},
  {43,55,55,55,48,43,43,43},{48,55,55,55,48,48,48,48},{43,55,48,55,48,43,43,43},{43,43,48,43,43,43,43,43},{43,48,48,48,43,43,43,43},
  {43,48,48,48,48,43,43,43},{48,55,48,48,48,48,55,55},{48,55,48,48,48,55,55,55},{48,55,55,55,55,55,48,48},{48,55,55,55,55,48,48,48}}};
// A stroke that can be such a note: down, up, brush or accent, on one string alone.
inline constexpr int firstPicked=3;
inline constexpr bool pickedStroke(int row,int zone){return (row<3||row==4)&&zone>=firstPicked&&zone<firstPicked+pickedZones;}
// Whether the scene of a style has the metal amplifier, which plays power chords.
inline bool powerScene(int scene){
 bool on=cabDefault(CbOn)!=0,two=cabDefault(CbPower)!=0;
 for(const auto& x:scenes::sets(scene))if(x.unit==OnCab){if(x.control==CbOn)on=x.value!=0;else if(x.control==CbPower)two=x.value!=0;}
 return on&&two;
}
inline int stringTone(int style,int zone){const auto x=styleGuitar(style);return stringTones[powerScene(x.scene)][x.guitar][zone-firstPicked];}
// How long a stroke of so many milliseconds is in steps, at the tempo of its style.
inline constexpr int stepsFor(int ms,int bpm){const int n=(ms*bpm+3750)/7500;return n<1?1:n>256?256:n;}
}
