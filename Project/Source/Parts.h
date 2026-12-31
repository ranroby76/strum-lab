#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <vector>
#include "Library.h"
#include "Models.h"
#include "Contact.h"
#include "Reverb.h"
#include "Delay.h"
#include "Modulation.h"
#include "Cabinet.h"
#include "Picked.h"
namespace live {
inline constexpr const char* roots[]={"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
inline constexpr const char* role[]={"Down","Up","Brush","Mute","Accent","Release","Transition"};
inline constexpr const char* parts[]={"Main","Drive","Chop","Brush","Pulse","Lift","Break"};
inline constexpr int white[]={0,2,4,5,7,9,11};
inline constexpr int byKey[]={0,-1,1,-1,2,3,-1,4,-1,5,-1,6};
// A Part holds up to eight bars, a fill always one. Meter.h says how long they are.
enum Lane {Attack,Decay,Release,Velocity,Robin,Strings,Chance,PickAmount,Impact,Damp,TapOnly,laneCount};
// Lines drawn over a whole bar rather than per hit: pitch in hundredths of a
// semitone and volume in percent, four points to a step.
enum Line {BendLine,VolumeLine,lineCount};
inline constexpr int fine=4,cyclePoints=cycleSteps*fine,pointCount=cellCount*fine;
// The place of point i of a bar, kept like the steps.
inline constexpr int point(int bar,int i){return spot(bar,i/fine)*fine+i%fine;}
inline constexpr int lineMin[]={-200,0},lineMax[]={200,100},lineRest[]={0,100};
// Which strings a hit reaches. Single strings are numbered the way guitarists
// do, with 1 as the last course in playing order.
enum Zone {AllStrings,LowStrings,HighStrings,BassNote,AltBass,String1,String6=String1+5};
inline constexpr const char* zones[]={"All","Low","High","Bass","Alt","S1","S2","S3","S4","S5","S6"};
inline constexpr int mx[]={80,maxMs,700,127,100,String6,100,100,100,100,1};
// How hard each string is struck, in percent of the velocity, in the order the pick
// meets them. The last value is also for the fifth and sixth string. The first five
// strokes have this, Release and Transition do not. A Part and its fill share it.
// An upstroke leaves the strings early, and an accent goes through all of them.
inline constexpr int strums=5,places=4,evenly=100;
inline constexpr int strumFall[strums][places]={{100,88,78,70},{100,85,72,62},{100,92,85,78},{100,90,81,74},{100,95,90,86}};
inline constexpr bool rings(int k){return k==0||k==1||k==2||k==4;}
inline constexpr int laneMax(int k,int lane){return lane==1&&!rings(k)?100:mx[lane];}
// Older projects stored attenuation rather than duration on open strokes.
// The old factory value of 9 maps to the new nominal 760 ms.
inline int oldDecay(int k,int x){
 if(!rings(k))return x;
 return int(std::round(760.*std::exp((9-x)*.03125)));
}
inline uint32_t scramble(uint32_t a){
 a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;return a^(a>>16);
}
// Delay in steps of the absolute step "at". Swing stretches the first half of
// each beat (or of each eighth) and squeezes the second, so every step inside
// moves along. 0 is straight, 67 is a triplet, 100 a dotted feel. The loose
// timing depends on the absolute step: each bar differs, yet a DAW song
// position always gives the same result. The order of steps never changes.
// "inBar" is the step within a bar of the time signature.
inline double stepDelay(uint32_t at,int inBar,const Meter& meter,int swing,bool sixteenths,int timing,double cellsPerSecond,bool five=false){
 if(inBar==0)return 0;
 const double loosely=.00032*timing*((scramble(at)>>8)/16777216.)*(inBar%meter.beat()?1.:.5)*cellsPerSecond;
 // Five notes to a beat stand on its steps 0, 1, 3, 4 and 6.
 if(five&&meter.swings()){constexpr double to[]={0,1.6,2.4,3.2,4.8,5.6,6.4,7.2,8};const int x=inBar%perBeat;return to[x]-x+std::min(.35*(to[x+1]-to[x]),loosely);}
 const int span=sixteenths?perBeat/2:perBeat,half=span/2,x=inBar%span;
 const double r=meter.swings()?.5+.0025*swing:.5,late=x<=half?x*2*r:span*r+(x-half)*2*(1-r);
 const double gap=x<half?2*r:2*(1-r);
 return late-x+std::min(.35*gap,loosely);
}
inline double stepDelay(uint32_t at,int swing,bool sixteenths,int timing,double cellsPerSecond){return stepDelay(at,int(at%steps),{},swing,sixteenths,timing,cellsPerSecond);}
// Up to 0.4 the off-beat eighth reached 65 % of the beat at full Shuffle.
inline int oldSwing(int x){return int(std::round(.6*x));}
inline constexpr int initKnob[]={58,24,67,60,48,54,52,43};
// "bass" is the pitch class under a slash chord, or -1 for the root. A "power"
// chord is played as its root and fifth only.
struct Chord{int root=-1,q=0,bass=-1;bool power=false;
 int slot() const {
  constexpr int map[]={1,1,3,3,1,3,1,1,2,2,2,2,2,2,2,2,2,2,2,0,4,0,0,0,0,0,0,0,3,0,1,1,4,4};
  return root<0?-1:root*5+map[q];
 }
 int code()const{return root<0?-1:root*34+q;}
};
#include "Shapes.h"
// The tones to play, one bit for each semitone above the root. The power chord of
// a chord whose own fifth is flat or sharp keeps that one. In maj7#11 the added
// tone is not the fifth.
inline constexpr unsigned chordTones(const Chord& c){
 const unsigned all=shapes[c.q];if(!c.power)return all;
 return 1u|1u<<(all&128?7:(all&64)&&!(all&2048)?6:all&256?8:7);
}
// The picking roll is written over a C chord, from the E below its root to the C three
// octaves above. Playing a chord moves the notes to it. The root goes to the lowest
// place the instrument has for it, the third, fifth and seventh to those of the chord,
// and what lies between them goes along as far as it fits.
inline constexpr int lowTone=40,homeTone=48,highTone=84;
inline constexpr int toneStep(int written,const Chord& c){
 const unsigned has=chordTones(c);auto is=[has](int i){return (has>>i&1)!=0;};
 switch((written-homeTone+120)%12){
  case 0:return 0;
  case 2:return is(2)?2:is(1)?1:2;
  case 3:case 4:return is(4)?4:is(3)?3:is(5)?5:is(2)?2:7;
  case 5:return is(5)?5:is(6)&&is(7)?6:5;
  case 7:return is(7)?7:is(6)?6:is(8)?8:7;
  case 9:return is(9)?9:is(8)&&is(7)?8:9;
  // A chord without a seventh has its root there.
  case 10:case 11:return is(11)?11:is(10)?10:is(9)?9:12;
  default:return (written-homeTone+120)%12;
 }
}
// The MIDI note to play. "lowest" is the lowest open string.
inline constexpr int toneFor(int written,const Chord& c,int lowest){
 const int octave=(written-homeTone+120)/12-10,step=toneStep(written,c),root=c.bass>=0&&!step&&octave<=0?c.bass:c.root;
 int note=lowest+(root-lowest%12+12)%12+12*octave+step;while(note<lowest)note+=12;return note;
}
// Same scoring priorities as Grex. A lone pitch is always major. Prefer sus4
// to an equally plausible sus2 if the bass cannot resolve the tie.
inline Chord recognize(unsigned set,int bass,int newest){
 if(!set)return {};
 if(std::popcount(set)==1)return {bass,0};
 int best=-1;Chord winner{newest,0};
 for(int r=0;r<12;r++){
  auto p=((set|(set<<12))>>r)&4095u;
  for(int q=0;q<34;q++){
   if(q==30)continue;
   auto m=shapes[q];int score;
   if((p&m)==m)score=std::popcount(m)*100+(r==bass?30:0)-std::popcount(p&~m)+(q==32);
   else if(p==(m&~128u)&&(q==2||q==5||q==10||q==13||q==14||q==15||q==16||q==19||q==22||q==24||q==25||q==27)&&(m&128))score=295+(r==bass?60:0);
   else continue;
   if(score>best){best=score;winner={r,q};}
  }
 }
 return winner;
}
struct Keys{
 std::array<uint16_t,128> held{};std::array<uint8_t,128> force{};
 int last=-1,down=0,velocity=100;Chord memory{};
 void key(int n,bool on,int channel=1,int vel=100){
  auto& h=held[n];uint16_t bit=uint16_t(1u<<(channel-1));
  if(on){if(!h)down++;h|=bit;last=n;force[n]=uint8_t(std::clamp(vel,1,127));}
  else if(h&bit){h&=~bit;if(!h)--down;}
 }
 void commit(){
  if(last<0)return;
  unsigned mask=0;int bass=-1,sum=0,num=0;
  for(int i=0;i<128;i++)if(held[i]){if(bass<0)bass=i%12;mask|=1u<<(i%12);sum+=force[i];++num;}
  if(mask){
   memory=recognize(mask,bass,last%12);memory.bass=bass==memory.root?-1:bass;
   velocity=sum/num;
  }
  last=-1;
 }
 // Playing strength. A velocity of 100 leaves the pattern as programmed.
 double touch()const{return std::clamp(.25+.0075*velocity,.3,1.2);}
};
struct Cell{
 std::atomic<int16_t> val[laneCount]{};
 int operator[](int i)const{return val[i].load(std::memory_order_relaxed);}
 void reset(int k,int velocity){
  constexpr int tail[]={255,155,300,65,315,110,150};
  val[Attack]=1;val[Decay]=rings(k)?760:9;val[Release]=int16_t(tail[k]);val[Velocity]=int16_t(velocity);
  val[Robin]=100;val[Strings]=AllStrings;val[Chance]=100;val[PickAmount]=100;val[Impact]=100;val[Damp]=0;val[TapOnly]=0;
 }
};
// Generations of built-in patterns: 0 is version 0.2, 1 covers 0.3 to 0.5, 2 is
// Styles.h as written, up to 0.10, 3 the same with no velocity above 95, up to 0.15, and
// 4 has the arpeggios in the picking roll. Saved projects refer to the set they were made with.
inline constexpr int originalSet=0,classicSet=1,loudSet=2,strokeSet=3,currentSet=4;
// The hardest stroke of a style. More than this sounds like shouting.
inline constexpr int hardest=95;
inline int letter(int style,int part,int step,bool fill,int set){
 char l=(set==originalSet&&style==0?"D..U..M.D..U.MU.":classicRhythm[style])[step];int p=part%7;
 if(p==1&&step%4==3)l='U';
 if(p==2&&step%4==0)l=step%8?'M':'A';
 if(p==3&&l!='.'&&l!='U')l='B';
 if(p==4&&step%2==0)l=step%4?'M':'D';
 if(p==5&&step%4==2)l='A';
 if(p==6)l=step==0?'A':step==3?'M':step==14?'T':'.';
 if(fill&&step>=8){constexpr const char* endings[]={"D.BUMAUR","DUMUDUAR","MUMUMAMR","B.UBB.UR","AMUDAMUR","DAUADUTR","M..R..TA"};l=endings[p][step-8];}
 constexpr char letters[]="DUBMART";auto ptr=std::strchr(letters,l);return ptr?int(ptr-letters):-1;
}
// One hit of the current styles, as spelled in Styles.h.
struct Stroke{int row=-1,velocity=0,zone=AllStrings,decay=760,release=255,chance=100,robin=100;};
inline Stroke spell(char c,int layer,const Style& style){
 enum {Down,Up,Brush,Muted,Accent,Let,Slide};
 const int ring=style.ring,pick=std::min(maxMs,ring*6/5),open=std::clamp(ring*8/5,2400,maxMs);
 switch(c){
  case 'D':return {Down,102,AllStrings,ring};
  case 'd':return {Down,74,AllStrings,ring};
  case 'U':return {Up,86,AllStrings,ring};
  case 'u':return {Up,60,AllStrings,ring,255,85};
  case 'A':return {Accent,114,AllStrings,ring};
  case 'B':return {Brush,86,AllStrings,ring,300,100,0};
  case 'b':return {Brush,64,AllStrings,ring,300,100,0};
  case 'O':return {Down,100,AllStrings,open,500};
  case 'o':return {Brush,80,AllStrings,open,500,100,0};
  case 'S':return {Down,114,AllStrings,130,45};
  case 's':return {Up,96,AllStrings,120,45};
  case 'H':return {Down,90,HighStrings,ring};
  case 'h':return {Down,70,HighStrings,ring};
  case 'C':return {Down,114,HighStrings,130,45};
  case 'c':return {Up,96,HighStrings,120,45};
  case 'G':return {Down,104,LowStrings,140,55};
  case 'g':return {Down,80,LowStrings,130,55};
  case 'M':return {Muted,96,AllStrings,9,65};
  case 'm':return {Muted,62,AllStrings,9,65,85};
  case 'X':return {Muted,88,HighStrings,9,65};
  case 'x':return {Muted,62,HighStrings,9,65,85};
  case 'K':return {Accent,86,HighStrings,std::min(ring,420),90};
  case 'k':return {Accent,64,HighStrings,std::min(ring,420),90};
  case 'P':return {Down,104,BassNote,pick};
  case 'p':return {Down,78,BassNote,pick};
  case 'Q':return {Down,98,AltBass,pick};
  case 'q':return {Down,74,AltBass,pick};
  case 'T':return {Slide,87,AllStrings,9,150};
  case 'R':return {Let,68,AllStrings,9,110};
  default:break;
 }
 // The thumb takes the first layer, the fingers the second.
 if(c>='1'&&c<='6')return {layer?Up:Down,86,String1+(c-'1'),pick};
 return {};
}
// Calls hit(layer, bar, sixteenth, character) for every stroke written in a text. A tune for the
// picking roll stands behind them all.
template<class Hit> void readRhythm(const char* text,Hit&& hit){
 int layer=0,bar=0,i=0;
 for(;*text;++text){
  if(*text=='/'){if(text[1]=='~')return;++layer;bar=i=0;}
  else if(*text=='|'){++bar;i=0;}
  else{if(*text!='.')hit(layer,bar,i,*text);++i;}
 }
}
// And note(bar, sixteenth, semitones above C, loud, sixteenths it lasts) for its tunes.
template<class Note> void readTune(const char* text,Note&& note){
 while(*text){
  if(text[0]!='/'||text[1]!='~'){++text;continue;}
  int bar=0,i=0;
  for(text+=2;*text&&*text!='/';++text){
   if(*text=='|'){++bar;i=0;continue;}
   const bool loud=*text>='A'&&*text<='Z';
   if(loud||(*text>='a'&&*text<='z')){int n=1;for(const char* t=text+1;*t=='-'||*t=='|';++t)n+=*t=='-';note(bar,i,*text-(loud?'A':'a'),loud,n);}
   ++i;
  }
 }
}
inline constexpr int tuneForce(bool loud){return loud?102:80;}
inline int barsIn(const char* text){int n=1;for(;*text&&*text!='/';++text)n+=*text=='|';return n;}
// A single note of the picking roll: the cell it starts in, see spot(), its place in the
// written C chord, and its length in steps. Without a velocity there is none.
struct RollNote{
 int at=0,pitch=homeTone,velocity=0,length=2;
 bool operator==(const RollNote&)const=default;
 static constexpr int longest=256;
 bool valid()const{return at>=0&&at<cellCount&&pitch>=lowTone&&pitch<=highTone&&velocity>0&&velocity<128&&length>0&&length<=longest;}
 uint32_t pack()const{return valid()?uint32_t(at)|uint32_t(pitch)<<8|uint32_t(velocity)<<15|uint32_t(length-1)<<22:0u;}
 static RollNote unpack(uint32_t x){return {int(x&255),int(x>>8&127),int(x>>15&127),int(x>>22&255)+1};}
};
struct Pattern{
 std::atomic<int> length{1};
 // The division of the beat, see validFeel().
 std::atomic<int> feel{0};
 // Which bar a cell is in, and how many steps a bar has room for.
 int barAt(int at)const{return barOf(at,length);}
 int slot()const{return length>maxBars?steps:mostSteps;}
 // Bars of any time signature, see spot() and point().
 Cell grid[7][cellCount];
 std::atomic<int16_t> line[lineCount][pointCount]{};
 // See strumFall. The one of a fill is not used.
 std::atomic<int16_t> strength[strums][places];
 // The picking roll, played along with the strokes by a guitar of its own. The notes are
 // in no order, and an empty place is 0.
 static constexpr int mostTones=256;
 std::atomic<uint32_t> tones[mostTones]{};
 Pattern(){for(int n=0;n<lineCount;n++)flatten(n);even();}
 // Puts a note in a free place, or in that of one that starts together with it at the
 // same height. The number of the place, or -1.
 int add(const RollNote& t){
  if(!t.valid())return -1;int free=-1;
  for(int i=0;i<mostTones;i++){const RollNote x=RollNote::unpack(tones[i]);if(!x.velocity){if(free<0)free=i;}else if(x.at==t.at&&x.pitch==t.pitch){free=i;break;}}
  if(free>=0)tones[free]=t.pack();return free;
 }
 bool hasTones()const{for(auto& x:tones)if(x)return true;return false;}
 // All of them, or those that start in a bar.
 void clearTones(int bar=-1){for(auto& x:tones)if(x&&(bar<0||barAt(int(x&255))==bar))x=0;}
 // For files, and to compare: from the first to the last, and from low to high.
 std::vector<unsigned> score()const{
  std::vector<unsigned> all;for(auto& x:tones)if(const uint32_t v=x)all.push_back(v);
  std::sort(all.begin(),all.end(),[](unsigned a,unsigned b){const unsigned x=(a&255)<<7|(a>>8&127),y=(b&255)<<7|(b>>8&127);return x==y?a<b:x<y;});return all;
 }
 void setScore(const std::vector<unsigned>& all){clearTones();for(unsigned x:all)add(RollNote::unpack(x));}
 // All strings alike, as it was before 0.11, or falling as in strumFall.
 void even(){for(auto& row:strength)for(auto& x:row)x=evenly;}
 void fall(){for(int k=0;k<strums;k++)fall(k);}
 void fall(int k){for(int i=0;i<places;i++)strength[k][i]=int16_t(strumFall[k][i]);}
 bool isEven(int k)const{for(auto& x:strength[k])if(x!=evenly)return false;return true;}
 bool isEven()const{for(int k=0;k<strums;k++)if(!isEven(k))return false;return true;}
 bool sameStrengths(const Pattern& p)const{for(int k=0;k<strums;k++)for(int i=0;i<places;i++)if(strength[k][i]!=p.strength[k][i])return false;return true;}
 // Back to rest, in all bars or in a chosen one.
 void flatten(int n,int bar=-1){for(int i=0;i<pointCount;i++)if(bar<0||barAt(i/fine)==bar)line[n][i]=int16_t(lineRest[n]);}
 bool flat(int n,int bar=-1)const{for(int i=0;i<pointCount;i++)if((bar<0||barAt(i/fine)==bar)&&line[n][i]!=lineRest[n])return false;return true;}
 // The line at a position in steps within a bar, straight between points. The
 // last point holds, so a line may jump back where the bar repeats.
 double follow(int n,int bar,double at,int size=steps)const{
  const double x=std::clamp(at*fine,0.,double(size*fine-1));const int i=int(x);
  const double a=line[n][point(bar,i)],b=line[n][point(bar,std::min(i+1,size*fine-1))];return a+(b-a)*(x-i);
 }
 // A number for everything it holds, to see quickly whether anything has changed.
 uint64_t print()const{
  uint64_t h=0x2545f4914f6cdd1dull;auto mix=[&h](uint64_t x){h=(h^x)*0x9e3779b97f4a7c15ull;h^=h>>29;};
  auto all=[&](const std::atomic<int16_t>* x,int n){
   for(int i=0;i<n;i+=4){uint64_t v=0;for(int j=i;j<std::min(n,i+4);j++)v=v<<16|uint16_t(x[j].load(std::memory_order_relaxed));mix(v);}
  };
  mix(uint64_t(length.load()));mix(uint64_t(feel.load()));
  for(auto& row:grid)for(auto& c:row)all(c.val,laneCount);
  for(auto& x:line)all(x,pointCount);
  for(auto& row:strength)all(row,places);
  for(auto& x:tones)mix(x.load(std::memory_order_relaxed));
  return h;
 }
 // The text of a style, or null if it came as clips.
 static const Style* written(int style){return style<styleCount?&styles[style]:library()[style].text;}
 // Its page in a preset file, or null. Older sets are always the program's own, as far as
 // it has the style.
 static const Library::Sheet* sheet(int style,int part,bool fill,int set){
  const auto& e=library()[style];return e.filed&&(set==currentSet||(set==strokeSet&&style>=styleCount+Library::embedded&&!e.text))?&e.sheets[part%7][fill]:nullptr;
 }
 static int factoryLength(int style,int part,bool fill,int set=currentSet){
  if(const auto* page=sheet(style,part,fill,set))return page->bars;
  if(style>=styleCount)return library()[style].parts[part%7][fill].bars;
  return set<loudSet||fill?1:barsIn(styles[style].part[part%7]);
 }
 // Back to a built-in pattern with its own number of bars.
 void restore(int style,int part,bool fill,int set=currentSet){
  if(const auto* page=sheet(style,part,fill,set)){lay(*page);return;}
  clearTones();
  for(int n=0;n<lineCount;n++)flatten(n);
  length=factoryLength(style,part,fill,set);
  if(set<loudSet)for(int k=0;k<7;k++)resetRow(style,part,k,fill,set);
  else{
   for(int k=0;k<7;k++)for(auto& c:grid[k])c.reset(k,0);
   write(style,part,fill,-1,0,factoryLength(style,part,fill,set),0,set);
  }
  feel=style>=styleCount?library()[style].parts[part%7][fill].feel:0;
  if(set==currentSet&&picked(style,part))shorten(library()[style].time.steps());
  if(set>loudSet&&!fill)fall();else even();
 }
 // Whether a built-in Part, or its fill, was written differently for older sets.
 static bool rewritten(int style,int part,bool fill){
  part%=7;return formerText(style,part)||(fill&&formerText(style,7+(part==1||part==2||part==5)));
 }
 // Whether a tune is written behind the strokes of a built-in Part, or in the ending of its fill.
 static bool tuned(int style,int part,bool fill){
  const auto* s=written(style);if(!s)return false;part%=7;auto has=[](const char* t){return std::strstr(t,"/~")!=nullptr;};
  return has(s->part[part])||(fill&&has(s->fill[part==1||part==2||part==5]));
 }
 // Whether a built-in Part picks single strings from start to end, so that it stands in
 // the picking roll. A bass line alone is no arpeggio. Its fill goes the same way, but for
 // the strokes on more strings.
 static bool picked(int style,int part){
  static const auto all=[]{
   std::array<uint8_t,Library::capacity> v{};auto p=std::make_unique<Pattern>();
   for(int id=0;id<library().size();id++)if(!sheet(id,0,false,strokeSet))for(int n=0;n<7;n++){p->restore(id,n,false,strokeSet);if(p->picksOnly())v[size_t(id)]|=uint8_t(1<<n);}
   return v;
  }();
  return (all[size_t(style)]>>(part%7)&1)!=0;
 }
 bool picksOnly()const{
  int strokes=0,single=0;
  for(int k=0;k<7;k++)for(const auto& c:grid[k])if(c[Velocity]){
   if(!pickedStroke(k,c[Strings])||c[Chance]<100)return false;
   ++strokes;single+=c[Strings]>=String1;
  }
  return strokes>0&&single*10>=strokes*3;
 }
 // A note ends where the next one of its pitch starts, also when the Part comes round.
 void shorten(int size){
  const int whole=length*size;auto start=[&](int at){return barAt(at)*size+stepOf(at,length);};
  for(auto& x:tones)if(auto t=RollNote::unpack(x);t.velocity){
   t.length=std::min(t.length,whole);
   for(const auto& y:tones)if(const auto o=RollNote::unpack(y);o.velocity&&o.pitch==t.pitch)if(const int gap=(start(o.at)-start(t.at)+whole)%whole;gap>0)t.length=std::min(t.length,gap);
   x=t.pack();
  }
 }
 // Restore one row, in all bars or in a chosen one. Bars beyond the factory
 // pattern repeat it when chosen and are cleared otherwise.
 void resetRow(int style,int part,int k,bool fill,int set=currentSet,int bar=-1){
  if(set>=loudSet){
   const int bars=factoryLength(style,part,fill,set);
   for(int i=0;i<cellCount;i++)if(bar<0||barAt(i)==bar)grid[k][i].reset(k,0);
   if(bar<0)write(style,part,fill,k,0,std::min(bars,length>maxBars?mostBars:maxBars),0,set);
   else write(style,part,fill,k,bar,1,bar%bars,set);
   return;
  }
  constexpr int base[]={108,82,78,93,116,68,87};
  constexpr int a[]={2,-7,4,-4};
  for(int b=0;b<maxBars;b++)if(bar<0||b==bar)for(int i=0;i<steps;i++){
   bool hit=(bar>=0||b==0)&&i%2==0&&letter(style,part,i/2,fill,set)==k;
   grid[k][b*steps+i].reset(k,hit?base[k]+a[i/perBeat]:0);
  }
 }
 // A bundled style as it was in 0.9.6.
 void recall(int style,int part,bool fill){
  const auto& clip=library()[style].before[size_t(part%7*2+(fill?1:0))];
  for(int n=0;n<lineCount;n++)flatten(n);
  for(int k=0;k<7;k++)for(auto& c:grid[k])c.reset(k,0);
  for(const auto& hit:clip.hits)place(hit,hit.at);
  length=clip.bars;feel=0;even();clearTones();
 }
 // A whole page of a preset file.
 void lay(const Library::Sheet& page){
  blank();length=page.bars;feel=page.feel;for(const auto& n:page.notes)place(n,n.at);
  for(int n=0;n<lineCount;n++)if(page.lines[n].size()==size_t(pointCount))for(int i=0;i<pointCount;i++)line[n][i]=page.lines[n][size_t(i)];
  if(page.strengths.size()==size_t(strums*places))for(int i=0;i<strums*places;i++)strength[i/places][i%places]=int16_t(page.strengths[size_t(i)]);
  setScore(page.tones);
 }
 // And back: what a page of such a file would hold.
 Library::Sheet page()const{
  Library::Sheet all;all.bars=length;all.feel=feel;
  for(int k=0;k<7;k++)for(int i=0;i<cellCount;i++)if(const auto& c=grid[k][i];c[Velocity]){Library::Note n{short(i),short(k),{}};for(int j=0;j<laneCount;j++)n.val[j]=short(c[j]);all.notes.push_back(n);}
  for(int n=0;n<lineCount;n++)if(!flat(n))for(int i=0;i<pointCount;i++)all.lines[n].push_back(line[n][i]);
  for(auto& row:strength)for(auto& x:row)all.strengths.push_back(x.load());
  all.tones=score();
  return all;
 }
 // One bar of nothing.
 void blank(){
  length=1;feel=0;even();clearTones();for(int n=0;n<lineCount;n++)flatten(n);
  for(int k=0;k<7;k++)for(auto& c:grid[k])c.reset(k,0);
 }
 void copy(const Pattern& p){
  length=p.length.load();feel=p.feel.load();
  for(int k=0;k<strums;k++)for(int i=0;i<places;i++)strength[k][i]=p.strength[k][i].load();
  for(int i=0;i<mostTones;i++)tones[i]=p.tones[i].load();
  for(int n=0;n<lineCount;n++)for(int i=0;i<pointCount;i++)line[n][i]=p.line[n][i].load();
  for(int k=0;k<7;k++)for(int i=0;i<cellCount;i++)for(int j=0;j<laneCount;j++)grid[k][i].val[j]=int16_t(p.grid[k][i][j]);
 }
 // One row of one bar. Bars beyond the other pattern repeat it.
 void copyRow(const Pattern& p,int k,int bar){
  for(int i=0;i<slot();i++)for(int j=0;j<laneCount;j++){
   auto& c=grid[k][spot(bar,i)];if(!j)c.reset(k,0);
   if(i<p.slot())c.val[j]=int16_t(p.grid[k][spot(bar%p.length,i)][j]);
  }
 }
 // Strokes above 60 move closer together, so that the hardest one of the style
 // stands at 95. The accents stay accents and the soft strokes as they are.
 static int gentle(int v,int top){return top<=hardest||v<=60?v:60+((v-60)*(hardest-60)+(top-60)/2)/(top-60);}
 // How hard the hardest stroke of a style is as written, over all its Parts.
 static int strongest(int style){
  static const auto all=[]{std::array<uint8_t,Library::capacity> v{};for(int id=0;id<library().size();id++)v[size_t(id)]=uint8_t(measure(id));return v;}();
  return all[size_t(style)];
 }
 private:
 static int measure(int style){
  int top=0;const auto* s=written(style);
  if(!s){for(const auto& part:library()[style].parts)for(const auto& clip:part)for(const auto& hit:clip.hits)top=std::max(top,hit.velocity);return top;}
  const Meter time=Meter::read(s->meter);const int beat=std::max(1,time.beat()/2),turn=(time.beats()+1)/2*beat;
  auto take=[&](int layer,int i,char ch){const Stroke n=spell(ch,layer,*s);if(n.row>=0)top=std::max(top,weigh(n,*s,i,beat));};
  for(const char* text:s->part)readRhythm(text,[&](int layer,int,int i,char ch){take(layer,i,ch);});
  for(const char* text:s->fill)readRhythm(text,[&](int layer,int,int i,char ch){take(layer,i+turn,ch);});
  auto tune=[&](int i,bool loud){Stroke n;n.velocity=tuneForce(loud);top=std::max(top,weigh(n,*s,i,beat));};
  for(const char* text:s->part)readTune(text,[&](int,int i,int,bool loud,int){tune(i,loud);});
  for(const char* text:s->fill)readTune(text,[&](int,int i,int,bool loud,int){tune(i+turn,loud);});
  return top;
 }
 // The velocity of a written stroke at character i, with the accent of its beat.
 static int weigh(const Stroke& n,const Style& s,int i,int beat){
  constexpr int accent[3][4]={{6,-4,2,-4},{-3,6,-4,6},{2,-1,1,-1}};
  return std::clamp(n.velocity+accent[s.feel][i/beat%4],1,127);
 }
 static_assert(std::extent_v<decltype(Library::Note::val)> ==size_t(laneCount)&&std::extent_v<decltype(Library::Sheet::lines)> ==size_t(lineCount));
 void place(const Library::Note& n,int at){for(int j=0;j<laneCount;j++)grid[n.row][at].val[j]=n.val[j];}
 void place(const Library::Hit& hit,int at,int top=0){
  auto& c=grid[hit.row][at];c.reset(hit.row,gentle(hit.velocity,top));c.val[Strings]=int16_t(hit.zone);
  if(rings(hit.row))c.val[Decay]=int16_t(hit.ms);
 }
 // Spell factory bars "from" onwards into "count" bars starting at "bar".
 void write(int style,int part,bool fill,int row,int bar,int count,int from=0,int set=currentSet){
  if(const auto* page=sheet(style,part,fill,set)){
   for(const auto& n:page->notes){
    const int at=barOf(n.at,page->bars),i=stepOf(n.at,page->bars);
    if(i<slot()&&at>=from&&at<from+count&&(row<0||row==n.row))place(n,spot(bar+at-from,i));
   }
   return;
  }
  const int top=set>loudSet?strongest(style):0;
  // The single strings of an arpeggio become notes, and are no strokes of any row.
  const bool melody=set==currentSet&&picked(style,part);
  auto sung=[&](int at,int k,int zone,int velocity,int ms){
   if(!melody||!pickedStroke(k,zone))return false;
   if(row>=0)return true;
   // Two strings can have the same note over C. The harder stroke is the one that counts.
   const RollNote t{at,stringTone(style,zone),velocity,stepsFor(ms,library()[style].bpm)};
   for(const auto& x:tones)if(const auto o=RollNote::unpack(x);o.at==at&&o.pitch==t.pitch&&o.velocity>=velocity)return true;
   add(t);return true;
  };
  if(!written(style)){
   const auto& clip=library()[style].parts[part%7][fill];
   for(const auto& hit:clip.hits){
    const int at=barOf(hit.at,clip.bars),i=stepOf(hit.at,clip.bars);
    if(i>=slot()||at<from||at>=from+count||(row>=0&&row!=hit.row))continue;
    if(!sung(spot(bar+at-from,i),hit.row,hit.zone,gentle(hit.velocity,top),hit.ms))place(hit,spot(bar+at-from,i),top);
   }
   return;
  }
  const auto& s=*written(style);part%=7;
  // Characters in a beat, and where the ending of a fill begins.
  const Meter time=Meter::read(s.meter);const int beat=std::max(1,time.beat()/2),turn=(time.beats()+1)/2*beat;
  auto put=[&](int layer,int at,int i,char ch){
   const Stroke n=spell(ch,layer,s);
   if(i*2>=slot()||at<from||at>=from+count||n.row<0||(row>=0&&n.row!=row))return;
   const int force=gentle(weigh(n,s,i,beat),top);if(sung(spot(bar+at-from,i*2),n.row,n.zone,force,n.decay))return;
   auto& c=grid[n.row][spot(bar+at-from,i*2)];
   const int v[]={1,n.decay,n.release,force,n.robin,n.zone,n.chance,100,100,0,0};
   for(int j=0;j<laneCount;j++)c.val[j]=int16_t(v[j]);
  };
  // A fill opens like its Part and closes with one of the two endings.
  const int close=part==1||part==2||part==5;const char *text=s.part[part],*ending=s.fill[close];
  if(set<currentSet){if(auto* t=formerText(style,part))text=t;if(auto* t=formerText(style,7+close))ending=t;}
  readRhythm(text,[&](int layer,int at,int i,char ch){if(!fill||(at==0&&i<turn))put(layer,at,i,ch);});
  if(fill)readRhythm(ending,[&](int layer,int,int i,char ch){put(layer,0,i+turn,ch);});
  if(row>=0||set<currentSet)return;
  // The tune. What is held in a fill ends where the ending begins.
  auto sing=[&](const char* tune,int shift,int end){readTune(tune,[&](int at,int i,int tone,bool loud,int count16){
   i+=shift;if(i*2>=slot()||at<from||at>=from+count||(fill&&at>0)||i>=end)return;
   Stroke n;n.velocity=tuneForce(loud);
   add({spot(bar+at-from,i*2),homeTone+tone,gentle(weigh(n,s,i,beat),top),std::min({count16*2,(end-i)*2,RollNote::longest})});
  });};
  sing(text,0,fill?turn:RollNote::longest);if(fill)sing(ending,turn,RollNote::longest);
 }
 public:
 // Whether it holds anything that files up to 0.9.6 have no place for.
 bool hasHand()const{
  for(auto& row:grid)for(auto& c:row)if(c[Velocity]&&(c[Impact]!=100||c[Damp]!=0||c[TapOnly]))return true;
  return false;
 }
 bool wide()const{
  if(feel!=0||length>maxBars)return true;
  for(auto& row:grid)for(int i=cycleSteps;i<cellCount;i++)if(row[i][Velocity])return true;
  for(int n=0;n<lineCount;n++)for(int i=cyclePoints;i<pointCount;i++)if(line[n][i]!=lineRest[n])return true;
  return false;
 }
 bool empty(int bar)const{
  for(auto& row:grid)for(int i=0;i<slot();i++)if(row[spot(bar,i)][Velocity])return false;
  for(auto& x:tones)if(x&&barAt(int(x&255))==bar)return false;
  return true;
 }
 // Bars that were never used start as a copy of the ones before.
 void resize(int bars){
  const int old=length;
  // Bars five to eight take the place that steps after the 32nd have otherwise.
  if((bars>maxBars)!=(old>maxBars))clearUpper();
  length=bars;const int points=slot()*fine;
  for(int n=0;n<lineCount;n++)for(int b=old;b<bars;b++)if(flat(n,b))for(int i=0;i<points;i++)line[n][point(b,i)]=line[n][point(b%old,i)].load();
  const auto before=score();
  for(int b=old;b<bars;b++)if(empty(b)){
   for(auto& row:grid)for(int i=0;i<slot();i++)for(int j=0;j<laneCount;j++)row[spot(b,i)].val[j]=int16_t(row[spot(b%old,i)][j]);
   for(unsigned x:before)if(auto t=RollNote::unpack(x);barAt(t.at)==b%old){t.at=spot(b,stepOf(t.at,bars));add(t);}
  }
 }
 void clearUpper(){
  for(auto& row:grid)for(int i=cycleSteps;i<cellCount;i++)row[i].val[Velocity]=0;
  for(int n=0;n<lineCount;n++)for(int i=cyclePoints;i<pointCount;i++)line[n][i]=int16_t(lineRest[n]);
  for(auto& x:tones)if(int(x&255)>=cycleSteps)x=0;
 }
 // Eight bars that came from elsewhere, where the bars are longer than that allows.
 void fit(const Meter& m){if(length>maxBars&&m.steps()>steps){clearUpper();length=maxBars;}}
 // Only audible hits, the notes, the lines and the strengths of the strings count, and those only
 // if asked for. A silent cell gets fresh values when it is used.
 bool sameHits(const Pattern& p,bool strengths=true)const{
  if(length!=p.length||feel!=p.feel||(strengths&&!sameStrengths(p))||score()!=p.score())return false;
  for(int n=0;n<lineCount;n++)for(int i=0;i<pointCount;i++)if(line[n][i]!=p.line[n][i])return false;
  for(int k=0;k<7;k++)for(int i=0;i<cellCount;i++){
   auto &a=grid[k][i],&b=p.grid[k][i];
   if(!a[Velocity]&&!b[Velocity])continue;
   for(int j=0;j<laneCount;j++)if(a[j]!=b[j])return false;
  }
  return true;
 }
};
// v0.2 stored entire patterns. Upgrade a factory part only when all its
// cells still match the old defaults. A single user edit protects that part.
inline bool migrateDelta(Pattern& pat,int part){
 Pattern legacy;
 for(int k=0;k<7;k++){
  legacy.resetRow(0,part,k,false,originalSet);
  for(int i=0;i<steps;i++)for(int j=0;j<5;j++)
   if(pat.grid[k][i][j]!=legacy.grid[k][i][j])return false;
 }
 pat.restore(0,part,false,classicSet);
 return true;
}
// The styles that are part of the program, with the user's changes. Whoever may change one gets
// it from a Settings that is not const, and that opens it. A closed one is as it came, which
// saves looking through all of them each time the DAW asks for the project.
class Bundled{
public:
 using Parts=Pattern[14][2];
 static constexpr int count=30;
 Parts& operator[](int id){opened[id].store(true,std::memory_order_relaxed);return all[id];}
 const Parts& operator[](int id)const{return all[id];}
 bool closed(int id)const{return !opened[id].load(std::memory_order_relaxed);}
 void fill(){for(int id=0;id<count;id++)for(int p=0;p<14;p++)for(int f=0;f<2;f++)all[id][p][f].restore(id,p,f!=0);}
 Parts* begin(){for(auto& x:opened)x=true;return all;}
 Parts* end(){return all+count;}
 const Parts* begin()const{return all;}
 const Parts* end()const{return all+count;}
private:
 Parts all[count];std::atomic<bool> opened[count]{};
};
struct Settings{
 Patch patches[modelCount];PickPatch picks[modelCount];
 mutable std::atomic<int> lastPick{-1};
 std::atomic<int> guitar{1},style{0},base{36},part{0},bpm{104},vol{68},speed{1},profile{1},latch{1},swing16{0},touch{1},slash{0};
 // Follow the tempo of the DAW, and the key layout: 2 is Stop, Parts and chords
 // from left to right. Older projects keep theirs: 1 has the user Parts between
 // Parts and chords, 0, up to 0.8, has them lowest and no Stop.
 std::atomic<int> sync{1},layout{2};
 // The limiter for the velocities of the styles: no stroke is played harder.
 static constexpr int usualLimit=95;
 std::atomic<int> limitOn{0},limit{usualLimit};
 // How far notes that stand out are evened: 0 off, 1 half, 2 full. Projects from before have it off.
 std::atomic<int> balance{1};
 // The level of the sound in dB, on top of the volume. It belongs to the style's guitar.
 static constexpr int mostLevel=12;
 std::atomic<int> level{0};
 int chordKey()const{return base+(layout==1?24:12);}
 // Where the user Parts begin, or -1 if no key plays them.
 int userKey()const{return layout==2?-1:base+(layout?12:-12);}
 ReverbSettings reverb;DelaySettings delay;ModSettings mod;CabSettings cab;
 // Knob 2, once Shuffle, has no control any more. It holds the swing that comes
 // with a style, or that an older project was saved with.
 std::atomic<int> knob[8];Bundled patterns;
 // Every style has a time signature of its own, for all its Parts. Hits beyond the
 // end of a shorter bar are kept, but not played.
 std::atomic<int> meters[Library::idCount];
 Meter meter(int id)const{const int m=meters[id];return {m/64,m%64};}
 // Whether a Part has more bars than fit if they get longer than 32 steps.
 bool full(int id)const{for(int p=0;p<7;p++)if(forStyle(id,p)[0].length>maxBars)return true;return false;}
 void setMeter(int id,Meter m){if(!m.valid())return;if(id>=styleCount&&extras[id-styleCount].load())extras[id-styleCount].load()->fit(m);meters[id]=m.top*64+m.bottom;}
 void resetMeters(){for(int id=0;id<Library::capacity;id++)setMeter(id,id<library().size()?library()[id].time:Meter{});}
 // Expanded factory patterns are materialised on first selection or state load.
 // The audio thread only reads published pointers, valid until processor destruction.
 using Pair=Pattern[2];
 struct Extra {
  Pair part[7];
  explicit Extra(int id){reset(id);}
  void reset(int id,int set=currentSet){for(int p=0;p<7;p++)for(int f=0;f<2;f++)if(isOwn(id))part[p][f].blank();else part[p][f].restore(id,p,f!=0,set>=loudSet?set:currentSet);}
  bool empty()const{for(auto& pair:part)for(auto& pat:pair)for(int b=0;b<pat.length;b++)if(!pat.empty(b))return false;return true;}
  void fit(const Meter& m){for(auto& pair:part)for(auto& pat:pair)pat.fit(m);}
 };
 std::atomic<Extra*> extras[Library::idCount-styleCount]{};
 // The user's own styles. "filed" ones have a file in the folder of StyleFile, and
 // "ownData" is what that file holds. The others live in the project only. "number"
 // is only set while the preset file of a built-in style is read.
 struct Own{juce::String name;int bpm=100,swing=0,sixteenths=0;bool used=false,filed=false;int number=-1;};
 Own owned[Library::ownMost];juce::MemoryBlock ownData[Library::ownMost];juce::CriticalSection ownLock;
 static constexpr bool isOwn(int id){return id>=Library::ownFirst&&id<Library::idCount;}
 Own own(int id)const{const juce::ScopedLock hold(ownLock);return owned[id-Library::ownFirst];}
 juce::MemoryBlock stored(int id)const{const juce::ScopedLock hold(ownLock);return ownData[id-Library::ownFirst];}
 // Those there are, by name.
 std::vector<int> ownList()const{
  const juce::ScopedLock hold(ownLock);std::vector<int> all;
  for(int i=0;i<Library::ownMost;i++)if(owned[i].used)all.push_back(Library::ownFirst+i);
  std::sort(all.begin(),all.end(),[&](int a,int b){const int c=owned[a-Library::ownFirst].name.compareNatural(owned[b-Library::ownFirst].name);return c?c<0:a<b;});return all;
 }
 // Guitars of styles that were changed in this project and not saved, under the
 // number of the style. "start" is the guitar a new instance opened with.
 std::map<int,juce::MemoryBlock> guitars;juce::MemoryBlock start;
 juce::String nameOf(int id)const{return isOwn(id)?own(id).name:library()[id].name;}
 // Built-in styles the user saved over, as their files have them. The program's own
 // version stays the one that projects are compared with, so what an older project
 // plays does not change. "older" are the styles that this project has in that version
 // on purpose. They keep it when the user goes to another style and back. "laid" is
 // what was brought in from a file since the project was opened, so that it can follow
 // when another instance saves the style again.
 struct Saved{Own about;Meter time;juce::MemoryBlock data;};
 std::map<int,Saved> saved;std::set<int> older;std::map<int,juce::MemoryBlock> laid;
 bool isOlder(int id)const{const juce::ScopedLock hold(ownLock);return older.count(id)>0;}
 bool hasGuitar(int id)const{const juce::ScopedLock hold(ownLock);return guitars.count(id)>0;}
 bool findSaved(int id,Saved& x)const{const juce::ScopedLock hold(ownLock);const auto at=saved.find(id);if(at==saved.end())return false;x=at->second;return true;}
 bool hasSaved(int id)const{const juce::ScopedLock hold(ownLock);return saved.count(id)>0;}
 // Whether the seven Parts and the time signature are as the program has them.
 bool untouched(int id)const{
  if(isOwn(id)||!(meter(id)==library()[id].time))return false;
  auto factory=std::make_unique<Pattern>();
  for(int p=0;p<7;p++)for(int f=0;f<2;f++){factory->restore(id,p,f!=0);if(!forStyle(id,p)[f].sameHits(*factory))return false;}
  return true;
 }
 // Whether they are as in the data of a saved style. In Plugin.cpp.
 bool sameAs(int id,const juce::MemoryBlock& data)const;
 // Brings the saved version of a built-in style in, unless the project has one of its own.
 void freshen(int id);
 int bpmOf(int id)const{
  if(isOwn(id))return own(id).bpm;
  const juce::ScopedLock hold(ownLock);const auto at=saved.find(id);return at==saved.end()||older.count(id)?library()[id].bpm:at->second.about.bpm;
 }
 // The time signature for the list, where a style may not have been opened yet.
 Meter timeOf(int id)const{
  const Meter now=meter(id);if(isOwn(id)||id==style||isOlder(id)||!(now==library()[id].time))return now;
  const juce::ScopedLock hold(ownLock);const auto at=saved.find(id);return at==saved.end()?now:at->second.time;
 }
 // Fills the Parts of a style as it was saved. In Plugin.cpp.
 void fillOwn(int id,Extra& to)const;
 // Back to the style as it was saved, or to the built-in pattern.
 void restorePart(int id,int p,int f){
  if(!isOwn(id)&&(p>=7||!hasSaved(id))){forStyle(id,p)[f].restore(id,p,f!=0);return;}
  auto fresh=std::make_unique<Extra>(id);fillOwn(id,*fresh);forStyle(id,p)[f].copy(fresh->part[p%7][f]);
 }
 void restoreRow(int id,int p,int row,int f,int bar){
  if(!isOwn(id)&&(p>=7||!hasSaved(id))){forStyle(id,p)[f].resetRow(id,p,row,f!=0,currentSet,bar);return;}
  auto fresh=std::make_unique<Extra>(id);fillOwn(id,*fresh);forStyle(id,p)[f].copyRow(fresh->part[p%7][f],row,bar);
 }
 ~Settings(){for(auto& x:extras)delete x.load();}
 void ensure(int id){
  if(id<styleCount)return;
  auto& slot=extras[id-styleCount];
  if(slot.load())return;
  Extra* empty=nullptr;auto* e=new Extra(id);if(isOwn(id))fillOwn(id,*e);e->fit(meter(id));
  if(!slot.compare_exchange_strong(empty,e))delete e;
 }
 void select(int id){ensure(id);style=id;}
 // All strings alike in every Part of a style, as older projects have it.
 void even(int id){ensure(id);for(int p=0;p<(id<styleCount?14:7);p++)for(auto& pat:forStyle(id,p))pat.even();}
 // Chosen from the list, a style brings its tempo and swing.
 void choose(int id){
  select(id);
  Saved x;const bool mine=!isOwn(id)&&!isOlder(id)&&findSaved(id,x);if(mine)freshen(id);
  if(isOwn(id)||mine){const Own o=mine?x.about:own(id);bpm=o.bpm;knob[2]=o.swing;swing16=o.sixteenths;}
  else{const auto& e=library()[id];bpm=e.bpm;knob[2]=e.swing;swing16=e.sixteenths;}
 }
 // Projects from 0.9.6 keep a bundled style just as it was.
 void recall(int id){
  ensure(id);setMeter(id,{});
  for(int p=0;p<7;p++)for(int f=0;f<2;f++)forStyle(id,p)[f].recall(id,p,f!=0);
 }
 const Pair& forStyle(int id,int p)const{
  if(id<styleCount)return patterns[id][p];
  auto* e=extras[id-styleCount].load();
  jassert(e!=nullptr);return e?e->part[p%7]:patterns[0][p];
 }
 Pair& forStyle(int id,int p){if(id<styleCount)return patterns[id][p];return const_cast<Pair&>(std::as_const(*this).forStyle(id,p));}
 Settings(){
  resetMeters();for(int id=Library::ownFirst;id<Library::idCount;id++)meters[id]=4*64+4;
  for(int i=0;i<modelCount;i++)patches[i].reset(i);
  for(int i=0;i<8;i++)knob[i]=initKnob[i];
  patterns.fill();
 }
};
}

