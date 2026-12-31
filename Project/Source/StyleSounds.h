#pragma once
#include <array>
#include <vector>
#include "Library.h"
#include "Reverb.h"
#include "Delay.h"
#include "Modulation.h"
#include "Cabinet.h"
#include "StyleTrims.h"
namespace live {
// The guitar of every built-in style: an instrument and a scene around it. The
// instrument itself sounds as the user's default for it, or as it is made, so a
// better default improves every style that uses it. A scene only names what
// differs from the usual setting of the Performance knobs and the effects. On top come
// the level and the change of Presence that trims.cjs found for the style.
enum StageUnit {OnKnobs,OnReverb,OnDelay,OnMod,OnCab};
enum StageKnob {KnDynamics,KnTiming,KnSwing,KnSustain,KnPick,KnBody,KnPresence,KnWidth};
struct StageSet{int unit,control,value;};
struct StyleGuitar{int style,guitar,scene;};
// These names are short and common, so they stay among themselves.
namespace scenes {
enum Scene {Plain,Room,Hall,Slap,Dub,Glass,Dream,Surf,Quack,Swirl,Smoky,Stage,Wall,Edge,Doom,sceneCount};
inline const std::vector<StageSet>& sets(int scene){
 static const std::array<std::vector<StageSet>,sceneCount> all={{
  // Plain: the instrument alone.
  {},
  // Room: a small plate behind it.
  {{OnReverb,RvOn,1},{OnReverb,RvMix,12},{OnReverb,RvDecay,34}},
  // Hall: wide and long, for slow and picked styles.
  {{OnReverb,RvOn,1},{OnReverb,RvType,1},{OnReverb,RvMix,20},{OnReverb,RvDecay,56},{OnKnobs,KnSustain,66}},
  // Slap: one short echo of a tape.
  {{OnDelay,DlOn,1},{OnDelay,DlMix,15},{OnDelay,DlTime,1},{OnDelay,DlFeedback,8},{OnReverb,RvOn,1},{OnReverb,RvMix,9},{OnReverb,RvDecay,30}},
  // Dub: echoes on the dotted eighth.
  {{OnDelay,DlOn,1},{OnDelay,DlMix,20},{OnDelay,DlTime,6},{OnDelay,DlFeedback,42},{OnReverb,RvOn,1},{OnReverb,RvMix,14}},
  // Glass: the classic chorus.
  {{OnMod,ChOn,1},{OnMod,ChMix,38},{OnReverb,RvOn,1},{OnReverb,RvMix,13},{OnReverb,RvDecay,42}},
  // Dream: a wide chorus, echoes from side to side and a hall.
  {{OnMod,ChOn,1},{OnMod,ChType,1},{OnMod,ChMix,42},{OnDelay,DlOn,1},{OnDelay,DlStyle,1},{OnDelay,DlMode,1},{OnDelay,DlMix,15},{OnDelay,DlTime,6},{OnDelay,DlFeedback,30},
   {OnReverb,RvOn,1},{OnReverb,RvType,1},{OnReverb,RvMix,21},{OnReverb,RvDecay,54},{OnKnobs,KnSustain,66}},
  // Surf: more plate than anywhere else.
  {{OnReverb,RvOn,1},{OnReverb,RvMix,30},{OnReverb,RvDecay,46},{OnReverb,RvLow,55}},
  // Quack: the wah that follows the playing.
  {{OnMod,WaOn,1},{OnMod,WaMix,75},{OnKnobs,KnTiming,14}},
  // Swirl: a slow phaser.
  {{OnMod,PhOn,1},{OnMod,PhMix,36},{OnMod,PhRate,38},{OnReverb,RvOn,1},{OnReverb,RvMix,12},{OnReverb,RvDecay,36}},
  // Smoky: round and close, for jazz.
  {{OnReverb,RvOn,1},{OnReverb,RvMix,12},{OnReverb,RvDecay,36},{OnKnobs,KnPresence,44},{OnKnobs,KnBody,58}},
  // Stage: a loud guitar in a short room.
  {{OnReverb,RvOn,1},{OnReverb,RvMix,8},{OnReverb,RvDecay,28}},
  // Wall, Edge and Doom: power chords through the metal cabinet.
  {{OnCab,CbOn,1},{OnCab,CbType,0},{OnKnobs,KnTiming,12}},
  {{OnCab,CbOn,1},{OnCab,CbType,1},{OnCab,CbGain,40},{OnKnobs,KnTiming,8}},
  {{OnCab,CbOn,1},{OnCab,CbType,0},{OnCab,CbGain,52},{OnCab,CbLow,57},{OnCab,CbHigh,43},{OnReverb,RvOn,1},{OnReverb,RvMix,10},{OnReverb,RvDecay,44},{OnKnobs,KnSustain,66}}}};
 return all[size_t(scene)];
}
inline constexpr StyleGuitar styleGuitars[]={
 // Blues
 {0,0,Plain},{1,13,Room},{2,0,Room},{3,1,Room},{4,2,Room},{118,2,Room},{119,13,Room},{120,7,Slap},{121,10,Stage},
 {156,2,Room},{157,7,Slap},{158,0,Slap},{159,0,Room},{160,1,Room},{161,8,Smoky},{162,2,Room},{163,8,Slap},{164,2,Room},{165,2,Room},{166,13,Room},{167,1,Room},
 {168,2,Swirl},{169,7,Room},{170,13,Plain},{171,10,Stage},{172,9,Quack},{173,0,Room},{174,1,Slap},{175,2,Smoky},{176,13,Room},
 // Country & Bluegrass
 {55,1,Room},{56,26,Room},{57,7,Slap},{58,26,Plain},{59,7,Slap},
 {177,1,Plain},{178,7,Slap},{179,1,Room},{180,7,Room},{181,1,Hall},{182,1,Room},{183,19,Plain},{184,1,Plain},{185,26,Plain},{186,26,Plain},{187,8,Smoky},{188,8,Slap},
 {189,1,Plain},{190,7,Slap},{191,1,Room},{192,10,Stage},{193,4,Room},{194,7,Slap},{195,1,Hall},{196,1,Room},{197,1,Room},{198,9,Plain},{199,26,Room},{200,14,Hall},
 {201,10,Stage},
 // Folk
 {15,19,Room},{16,3,Room},{17,1,Room},{18,1,Room},{19,3,Hall},{60,3,Room},{61,1,Room},{62,4,Room},{63,1,Room},{95,1,Hall},
 {202,1,Room},{203,1,Room},{204,15,Room},{205,1,Room},{206,1,Room},{207,1,Room},{208,3,Hall},{209,1,Room},{210,18,Room},{211,20,Room},{212,23,Room},{213,24,Plain},
 {214,19,Plain},{215,4,Hall},{216,1,Plain},{217,1,Room},{218,26,Room},{219,4,Hall},{220,19,Room},{221,3,Hall},
 // Pop
 {5,1,Room},{6,4,Room},{7,7,Glass},{8,1,Room},{9,7,Glass},{82,1,Room},{83,1,Room},{84,1,Room},{85,1,Room},{86,4,Room},{87,3,Room},{88,7,Room},
 {89,7,Glass},{90,1,Room},{91,1,Room},{96,1,Room},{108,1,Room},{109,1,Plain},{110,27,Room},{112,1,Room},
 {222,7,Room},{223,9,Plain},{224,9,Glass},{225,7,Dream},{226,1,Room},{227,1,Hall},{228,27,Room},{229,4,Room},{230,7,Glass},{231,1,Room},{232,7,Room},
 // Pop Swing
 {94,27,Room},{103,1,Room},{104,7,Room},{105,1,Room},{106,3,Room},{107,27,Plain},{111,27,Room},
 {233,7,Room},{234,27,Room},{235,27,Plain},{236,27,Room},{237,7,Slap},{238,7,Room},{239,2,Room},{240,9,Room},{241,1,Room},{242,6,Room},{243,1,Room},{244,1,Room},
 {245,1,Room},{246,26,Plain},{247,3,Room},{248,7,Surf},{249,10,Slap},{250,6,Smoky},{251,9,Glass},{252,3,Room},{253,6,Slap},{254,1,Plain},{255,27,Room},
 // Pop Arpeggios
 {73,7,Glass},{74,1,Hall},{75,12,Glass},{76,3,Hall},{77,7,Dream},{93,3,Hall},{97,3,Room},
 {256,7,Glass},{257,3,Hall},{258,1,Hall},{259,3,Hall},{260,1,Hall},{261,7,Glass},{262,12,Glass},{263,7,Dream},{264,3,Room},{265,7,Hall},{266,7,Dream},{267,3,Hall},
 {268,19,Hall},{269,12,Dream},{270,3,Room},{271,1,Room},{272,4,Hall},{273,3,Hall},{274,7,Room},{275,1,Glass},{276,7,Dream},{277,3,Hall},{278,1,Room},
 // Indie & Alternative
 {78,7,Room},{79,12,Room},{80,9,Glass},{81,2,Room},{92,7,Dream},{98,10,Stage},{99,7,Glass},{100,7,Surf},{101,7,Room},{102,9,Room},
 {279,12,Room},{280,10,Stage},{281,10,Dream},{282,7,Glass},{283,7,Dream},{284,7,Room},{285,2,Room},{286,1,Room},{287,10,Room},{288,9,Room},{289,2,Room},{290,7,Glass},
 {291,12,Room},{292,1,Room},{293,12,Swirl},{294,2,Swirl},{295,4,Hall},{296,7,Glass},{297,2,Surf},{298,7,Dub},
 // Soul, R&B & Hip Hop
 {46,8,Smoky},{48,7,Swirl},{49,7,Dream},{64,7,Room},{65,3,Room},{66,9,Room},{67,8,Smoky},{113,7,Glass},{114,9,Room},{115,7,Swirl},{116,2,Room},{117,3,Room},
 {299,9,Room},{300,2,Room},{301,7,Glass},{302,8,Smoky},{303,2,Smoky},{304,7,Dream},{305,7,Swirl},{306,2,Room},{307,7,Room},{308,7,Glass},{309,9,Swirl},{310,9,Slap},
 {311,7,Room},{312,3,Room},{313,2,Room},{314,7,Dub},{315,9,Room},{316,9,Quack},
 {442,9,Quack},{443,7,Room},{444,2,Swirl},
 // Funk
 {10,9,Plain},{11,9,Room},{12,9,Plain},{13,9,Room},{14,9,Quack},{122,9,Plain},{123,9,Swirl},{124,9,Quack},{125,3,Room},
 {317,9,Plain},{318,9,Room},{319,9,Quack},{320,9,Swirl},{321,9,Room},{322,9,Glass},{323,2,Room},{324,9,Room},{325,9,Plain},{326,9,Room},{327,9,Glass},{328,2,Quack},
 {329,9,Dub},{330,9,Room},{331,9,Quack},{332,9,Room},{333,9,Swirl},{334,2,Slap},{335,9,Swirl},{336,7,Quack},{337,9,Glass},
 // Jazz & Bossa
 {45,6,Room},{47,8,Smoky},{68,3,Room},{69,3,Room},{70,8,Smoky},{72,8,Smoky},
 {338,8,Smoky},{339,8,Smoky},{340,2,Smoky},{341,6,Room},{342,6,Room},{343,6,Room},{344,8,Smoky},{345,8,Smoky},{346,8,Smoky},{347,2,Smoky},{348,3,Room},{349,3,Hall},
 {350,3,Room},{351,8,Room},{352,8,Room},{353,8,Smoky},{354,2,Room},{355,2,Hall},{356,8,Smoky},{357,8,Room},{358,7,Glass},{359,2,Swirl},{360,8,Smoky},{361,6,Smoky},
 // Latin & Flamenco
 {20,3,Room},{21,3,Room},{22,5,Room},{23,3,Room},{24,3,Hall},{50,3,Room},{51,28,Room},{52,29,Plain},{53,3,Hall},{54,5,Room},{71,3,Room},
 {362,1,Room},{363,3,Plain},{364,3,Room},{365,29,Room},{366,29,Room},{367,3,Room},{368,3,Hall},{369,5,Room},{370,5,Room},{371,5,Plain},{372,5,Room},{373,3,Room},
 {374,3,Room},{375,3,Plain},{376,3,Room},{377,3,Room},{378,29,Plain},{379,28,Room},{380,3,Room},
 // Caribbean & West Africa
 {40,9,Dub},{41,7,Room},{42,9,Room},{43,7,Glass},{44,1,Room},
 {381,9,Room},{382,9,Dub},{383,7,Glass},{384,9,Slap},{385,9,Dub},{386,9,Room},{387,1,Room},{388,1,Room},{389,9,Room},{390,9,Plain},{391,10,Stage},{392,7,Room},
 {393,10,Stage},{394,3,Room},{395,9,Plain},{396,26,Room},{397,7,Glass},{398,7,Room},{399,7,Room},{400,9,Room},{401,7,Glass},{402,7,Room},{403,4,Hall},{404,3,Hall},
 {405,7,Surf},
 {445,9,Dub},{446,7,Dub},{447,9,Room},
 // Aegean & Anatolia
 {35,15,Room},{36,16,Room},{37,17,Room},{38,18,Room},{39,15,Room},
 {406,15,Room},{407,15,Room},{408,15,Room},{409,16,Room},{410,15,Room},{411,15,Room},{412,15,Room},{413,15,Room},{414,19,Plain},{415,18,Room},{416,15,Room},{417,16,Room},
 {418,15,Hall},{419,15,Room},{420,1,Hall},{421,15,Glass},{422,17,Room},{423,17,Room},{424,18,Room},{425,17,Room},{426,18,Room},{427,17,Hall},{428,17,Plain},{429,20,Plain},
 {430,20,Room},
 // Georgian
 {30,21,Room},{31,22,Room},{32,21,Room},{33,22,Room},{34,21,Hall},
 // Rock
 {25,10,Stage},{26,10,Stage},{27,11,Stage},{28,2,Stage},{29,10,Stage},{132,12,Room},{133,10,Stage},{134,10,Stage},{135,11,Stage},{136,10,Stage},{137,7,Room},
 {138,10,Stage},{139,11,Stage},{140,10,Stage},{141,11,Stage},{142,11,Stage},
 // Soft Rock & Ballads
 {126,7,Glass},{127,2,Room},{128,3,Hall},{129,12,Dream},{130,2,Room},{131,1,Room},
 {437,1,Hall},{438,3,Hall},{439,2,Room},{440,1,Hall},{441,7,Dream},
 // Metal
 {143,11,Edge},{144,11,Edge},{145,11,Wall},{146,11,Wall},{147,11,Wall},{148,11,Edge},{149,11,Edge},{150,11,Wall},{151,11,Wall},{152,11,Doom},{153,11,Doom},{154,11,Edge},{155,11,Edge},
 {431,11,Doom},{432,11,Doom},{433,11,Edge},{434,11,Edge},{435,11,Wall},{436,11,Doom},
 // Electronic
 {448,7,Dub},{449,7,Glass},{450,12,Dream},{451,9,Dub},{452,7,Dub}};
static_assert(std::size(styleGuitars)==size_t(Library::capacity));
}
// The steel guitar alone, for a style that is not in the list.
inline StyleGuitar styleGuitar(int id){for(auto& x:scenes::styleGuitars)if(x.style==id)return x;return {id,1,scenes::Plain};}
}
