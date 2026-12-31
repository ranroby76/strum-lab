#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include "WaveTables.h"
namespace live {
enum Material {Wood,Gut,Mag,Cone,Skin,Bowl};
using Grip=std::array<int,6>;
struct Model {
 const char* name; Material type; Grip tuning;
 double air,top,bridge,bright,sustain,pluck,noise;
 const char* pairs=""; double drive=0;
 int count()const{int n=6;while(n>0&&tuning[n-1]==0)--n;return n;}
 char pair(int j)const{return pairs[0]?pairs[j]:'0';}
 int wires(int j)const{char x=pair(j);return x=='0'?1:x=='x'||x=='t'?3:2;}
};
inline constexpr Grip std6={40,45,50,55,59,64};
inline constexpr Model instruments[]={
 {"Metal Resonator",Cone,{38,43,50,55,59,62},163,389,1020,5490,1.20,.102,1.21},
 {"Steel Acoustic",Wood,std6,99,184,386,4150,1.02,.165,.85},
 {"Semi Hollow 335",Mag,std6,112,241,2130,2840,1.27,.146,.49,"",.83},
 {"Classical Nylon",Gut,std6,95,199,342,1990,.90,.218,.52},
 {"Twelve String Acoustic",Wood,std6,108,202,428,4620,1.05,.15,.69,"oooouu"},
 {"Flamenco",Gut,std6,118,226,459,3270,.67,.137,1.24},
 {"Manouche",Wood,std6,138,264,541,3630,.75,.10,1.18},
 {"Clean Electric",Mag,std6,130,347,2560,3350,1.36,.172,.36},
 {"Hollow Body Jazz",Mag,std6,103,228,1290,1510,1.18,.247,.29},
 {"Funk Electric",Mag,std6,148,494,3570,4670,.78,.087,.86},
 {"Rock Crunch",Mag,std6,126,388,2750,3660,1.35,.112,.51,"",2.55},
 {"Distorted Electric",Mag,{38,45,50,55,59,64},119,340,2360,3110,1.52,.102,.38,"",6.1},
 {"Electric Twelve String",Mag,std6,146,328,2910,3720,1.26,.125,.43,"oooouu"},
 {"Wood Resonator",Cone,std6,118,289,723,3920,1.11,.135,1.02},
 {"Lap Dobro",Cone,{43,47,50,55,59,62},132,323,814,4380,1.32,.179,.76},
 {"Greek Bouzouki",Bowl,{48,53,57,62},174,348,923,5470,.92,.092,1.14,"oouu"},
 {"Baglama",Bowl,{45,50,55},151,308,599,4550,.89,.123,.87,"xuu"},
 {"Oud",Bowl,{36,41,45,50,55,60},102,196,440,2220,.69,.172,.94,"0uuuuu"},
 {"Cumbus",Skin,{38,43,48,53,57,62},211,492,1208,5030,.83,.099,1.02,"uuuuuu"},
 {"Mandolin",Wood,{55,62,69,76},268,498,1040,5170,.57,.139,.94,"uuuu"},
 {"Tambur",Bowl,{38,45,50,57},97,241,650,3640,1.37,.073,.72,"0uuu"},
 {"Panduri",Wood,{45,49,52},195,401,774,2850,.52,.202,.89},
 {"Chonguri",Gut,{53,57,65,60},165,335,636,2130,.63,.189,.81},
 {"Balalaika",Wood,{52,52,57},208,418,841,4090,.49,.143,1.09},
 {"Domra",Bowl,{52,57,62},222,460,1014,4730,.67,.098,.98},
 {"Tamburica",Wood,{52,57,62,67},235,476,937,4360,.63,.113,.92,"0uuu"},
 {"Banjo",Skin,{67,50,55,59,62},303,577,1190,4400,.48,.087,1.26},
 {"Ukulele",Gut,{67,60,64,69},237,441,903,2080,.53,.239,.6},
 {"Charango",Gut,{67,72,64,69,76},282,535,1168,3510,.61,.149,.86,"uuouu"},
 {"Cuatro",Gut,{57,62,66,59},184,355,715,2440,.61,.168,.88}
};
inline constexpr int modelCount=int(std::size(instruments));
// Loudness trims in dB, measured with the same four chords on every instrument.
inline constexpr double trims[modelCount]={
 0.4,2.3,-0.8,3.8,2.8,3.7,3.2,-1.2,-1.4,-1.1,3.3,-0.3,-0.9,0.0,0.0,
 2.8,3.7,3.4,0.0,4.5,2.4,4.1,3.7,3.7,3.5,4.0,0.5,2.8,2.6,3.5};
inline double levelOf(const Model& m){return std::pow(10.,trims[&m-instruments]/20);}
// Instruments with a colour of their own: how long the strings ring, up to which
// frequency the overtones last, how much sooner each overtone dies than the one
// below, and the colour as frequency, width and dB. The first four belong to the
// body. The last two only lift the overtones of the strings, so the scrape of
// the pick stays soft. The banjo follows measurements of a real one.
struct Voicing{int model;double ring,reach,slope,colour[6][3];
 double lift(double f)const{
  double db=0;for(int i=4;i<6;i++){const double x=std::log2(f/colour[i][0])/colour[i][1];db+=colour[i][2]*std::exp(-x*x);}
  return std::pow(10.,db/20);
 }
};
inline constexpr Voicing voicings[]={
 {0,1,1370,.035,{{200,.8,0},{1000,.7,0},{3400,.6,-2.2},{7000,.5,-4.0},{4800,.8,0},{8200,.8,0}}},
 {26,.60,9500,.012,{{160,.8,-9.5},{330,.8,0.8},{1000,.7,3.4},{2600,.8,-6.6},{4800,.8,7.0},{8200,.8,4.0}}},
 {19,1,2000,.028,{{200,.8,0},{480,.8,-2.0},{1000,.7,0.5},{6500,.6,-2.5},{4300,1,0},{7600,.8,0}}}
};
inline const Voicing* voicingOf(const Model& m){
 for(auto& v:voicings)if(&m==instruments+v.model)return &v;
 return nullptr;
}
inline constexpr const char* types[]={"Wood","Nylon","Electric","Resonator","Membrane","Bowl"};
enum Control {Wave,Stiffness,Brightness,Ring,Drift,Bend,
 Hardness,Position,Noise,Spread,Reach,Palm,
 Size,Depth,Bridge,Resonance,Sympathy,Fret,
 Pickup,Tap,Drive,Highpass,Tone,Width,
 Length,Fade,Filter,Cutoff,Peak,Sweep,globalCount};
// The octave of each string came later and is kept behind all the others, so that
// older sounds are the first part of a current one.
enum Edit {Tune,Fine,Level,Loss,Force,Pan,Mute,editCount,Octave=editCount};
// The wavetable layer comes last.
inline constexpr int octaves=globalCount+6*editCount,layerAt=octaves+6,controls=layerAt+wvCount;
// How strings and layer fade once they are let go: 0 like a bell, 100 in a straight line.
// It is kept behind the "controls" that every file holds, and saved at the very end.
inline constexpr int RingShape=controls,Aggression=controls+1,allControls=controls+2;
// Up to 0.9.2 a sound ended before the octaves and had no wavetable layer.
inline constexpr int plainControls=octaves;
// Up to 0.7 a sound ended with Stereo and had no filter row.
inline constexpr int oldGlobals=Length,oldControls=oldGlobals+6*editCount;
inline constexpr int fromOld(int i){return i<oldGlobals?i:i+globalCount-oldGlobals;}
inline constexpr const char* labels[]={
 "Waveguide","Stiffness","Brilliance","Ring","Drift","Bend",
 "Hardness","Pick point","Scrape","Spread","Reach","Palm",
 "Size","Body mix","Bridge","Resonance","Sympathy","Fret noise",
 "Magnetic","Pickup pos.","Drive","Low cut","Tone","Stereo",
 "Decay","Release","Filter","Cutoff","Filter reso.","Pick sweep"};
// Filter 0 is off, the others are Cayman's types in their own order.
inline constexpr int filterCount=caymanflt::numTypes+1;
inline double cutoffHz(double v){return 20*std::pow(1000.,.01*v);}
inline constexpr int lane(int s,int param){return param==Octave?octaves+s:globalCount+s*editCount+param;}
inline constexpr int minimum(int i){
 if(i==Aggression)return -100;
 if(i==RingShape)return 0;
 if(i>=layerAt)return layerMin(i-layerAt);
 if(i<globalCount)return i==Spread?3:i==Length||i==Fade?10:i==Sweep?-100:0;
 if(i>=octaves)return -2;
 int p=(i-globalCount)%editCount;return p==Tune?-12:p==Fine?-50:p==Pan?-100:0;
}
inline constexpr int maximum(int i){
 if(i==Aggression||i==RingShape)return 100;
 if(i>=layerAt)return layerMax(i-layerAt);
 if(i<globalCount)return i==Spread?115:i==Length||i==Fade?300:i==Filter?filterCount-1:100;
 if(i>=octaves)return 2;
 int p=(i-globalCount)%editCount;return p==Tune?12:p==Fine?50:p==Mute?1:100;
}
inline int factory(int g,int i){
 auto& m=instruments[g];
 if(i==Aggression)return 0;
 if(i==RingShape)return 100;
 if(i>=layerAt)return layerDefault(i-layerAt);
 if(i>=octaves)return 0;
 if(i>=globalCount){
  int n=(i-globalCount)/editCount;
  int defaults[]={0,0,80,30,65,int(44.*n/(m.count()-1))-22,0};
  return defaults[(i-globalCount)%editCount];
 }
 int defaults[]={18,m.type==Gut?17:43,50,52,34,25,
  m.type==Gut?31:58, int(m.pluck*145),32,m.type==Mag?31:43,61,6,
  50,m.type==Mag?92:62,50,45,32,17,
  m.type==Mag?88:3,47,int(std::min(100.,m.drive*15)),16,77,61,
  100,100,0,70,20,0};
 return defaults[i];
}
// Up to 0.6 Body mix had little meaning on electric guitars. It became the
// loudspeaker, so an untouched old value moves to the new default.
inline int modernize(int g,int i,int v){return i==Depth&&instruments[g].type==Mag&&v==24?factory(g,i):v;}
struct Patch{
 std::atomic<int> value[allControls]{};
 int operator[](int i)const{return value[i].load(std::memory_order_relaxed);}
 void reset(int g){for(int i=0;i<allControls;i++)value[i]=factory(g,i);}
};
struct Params{
 int v[allControls];
 void read(const Patch& p){for(int i=0;i<allControls;++i)v[i]=p[i];}
 double operator[](int k)const{return .01*v[k];}
 int course(int s,int p)const{return v[lane(s,p)];}
};
// Where an amplifier goes from crunch, below 40 % Drive, to full distortion.
inline double heavy(const Params& p){return std::clamp((p[Drive]-.4)/.4,0.,1.);}
}

