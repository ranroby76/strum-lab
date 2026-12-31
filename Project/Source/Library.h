#pragma once
#include "Styles.h"
#include "MoreStyles.h"
#include "Meter.h"
#include <juce_core/juce_core.h>
#include <vector>
#include <algorithm>
namespace live {
// Stable order on disk: original 0..29, bundled 30..54, local imports 55..155, and from
// 156 on those of MoreStyles.h.
// These IDs are also the unmodified preset references used by the DAW state. The
// genres below put them on the screen in any order.
struct Library {
 static constexpr int embedded=25,local=101,moreFirst=styleCount+embedded+local,capacity=moreFirst+int(std::size(moreStyles));
 // The user's own styles follow. Their numbers only count while the plugin runs,
 // projects know them by name.
 static constexpr int ownFirst=capacity,ownMost=64,idCount=ownFirst+ownMost;
 static_assert(moreFirst==156&&idCount<32768);
 struct Hit{int at,row,zone,velocity,ms;};
 // "at" is a place as given by spot(), "feel" how the beats are divided, see below.
 struct Clip{int bars=1;std::vector<Hit> hits;int feel=0;};
 // The same from a preset file: every value of a hit as it is played, and the drawn
 // lines if there are any.
 struct Note{short at,row,val[11];};
 struct Sheet{int bars=1,feel=0;std::vector<Note> notes;std::vector<short> lines[2];std::vector<int> strengths;std::vector<unsigned> tones;};
 struct Entry{
  juce::String name,meter;
  int bpm=100,swing=0,sixteenths=0;
  Meter time;
  Clip parts[7][2];
  // Written as text, like the first ones. The clips are not played then.
  const Style* text=nullptr;
  // How it sounded in 0.9.6, always in 4/4, for projects made with that version.
  std::vector<Clip> before;
  // The rhythm from its preset file, which goes before the one in the program. A
  // "missing" style only keeps its number, for the ones behind it.
  bool filed=false,missing=false;
  Sheet sheets[7][2];
 };
 struct Genre{juce::String name;std::vector<int> styles;};
 std::vector<Entry> entries;
 std::vector<Genre> genres;
 int bundled=0;
 int size()const{return int(entries.size());}
 // Whether there is a style with this number that can be played.
 bool has(int id)const{return id>=0&&id<size()&&!entries[size_t(id)].missing;}
 // The genre of a style and its row there. "Pop Two Step Half-Speed" is on no list,
 // since it is Pop Two Step at another tempo. Projects that use it still have it.
 std::pair<int,int> find(int id)const{
  for(int g=0;g<int(genres.size());g++)for(int i=0;i<int(genres[size_t(g)].styles.size());i++)if(genres[size_t(g)].styles[size_t(i)]==id)return {g,i};
  return id>0?find(id-1):std::pair<int,int>{0,0};
 }
 const Entry& operator[](int i)const{return entries[size_t(i)];}
 Library(){
  for(int i=0;i<styleCount;i++){
   auto& s=styles[i];Entry e;e.name=juce::String::fromUTF8(s.name);e.meter=s.meter;e.time=Meter::read(s.meter);
   e.bpm=s.bpm;e.swing=s.swing;e.sixteenths=s.sixteenths;entries.push_back(std::move(e));
  }
  bundled=size();sort();
 }
 // Adds the styles of a file, or nothing if anything in it is wrong.
 bool read(const void* data,size_t bytes,int expected){
  std::vector<Entry> bank;if(size()+expected>capacity||!parse(data,bytes,expected,bank))return false;
  for(int i=0;i<expected;i++){
   auto& e=bank[size_t(i)];
   if(expected==embedded){
    keep(e,e);
    if(i<int(std::size(georgian)))rewrite(e,georgian[i]);
    // This one was recorded a sixteenth too late.
    else tidy(e,e.name=="Aegean Tide"?-2:0);
   }
   entries.push_back(std::move(e));
  }
  sort();return true;
 }
 // Remembers how the last styles sounded in an older file with the same ones.
 bool remember(const void* data,size_t bytes,int expected){
  std::vector<Entry> bank;if(size()<expected||!parse(data,bytes,expected,bank))return false;
  for(int i=0;i<expected;i++)keep(entries[size_t(size()-expected+i)],bank[size_t(i)]);
  return true;
 }
 // Adds the styles of MoreStyles.h under their numbers. Those of the MIDI library stand
 // before them, and where there are none their places stay empty.
 void extend(){
  if(size()>moreFirst)return;
  while(size()<moreFirst){Entry e;e.missing=true;e.name="Style "+juce::String(size());e.meter="4/4";entries.push_back(std::move(e));}
  for(const auto& s:moreStyles){Entry e;e.name=juce::String::fromUTF8(s.name);rewrite(e,s);entries.push_back(std::move(e));}
  sort();
 }
 // Takes the styles found in preset files, each under its number. Those that are not in
 // the program come from there alone.
 void adopt(std::vector<Entry>& found){
  found.resize(size_t(capacity));
  for(int id=0;id<size();id++)if(auto& x=found[size_t(id)];x.filed){
   auto& e=entries[size_t(id)];if(e.missing){e=std::move(x);continue;}
   e.filed=true;e.meter=x.meter;e.time=x.time;e.bpm=x.bpm;e.swing=x.swing;e.sixteenths=x.sixteenths;
   for(int p=0;p<7;p++)for(int f=0;f<2;f++)e.sheets[p][f]=std::move(x.sheets[p][f]);
  }
  sort();
 }
 // The genre of a style as the name of a folder.
 juce::String shelf(int id)const{return juce::File::createLegalFileName(genres[size_t(find(id).first)].name).trim();}
 private:
 static void keep(Entry& e,const Entry& old){std::vector<Clip> clips;for(auto& part:old.parts)for(auto& c:part)clips.push_back(c);e.before=std::move(clips);}
 // Two kinds of file. "Fanan096" knows bars of 4/4 only and up to four of them.
 // "Fanan097" has the time signature, up to eight bars and the feel of every clip.
 static bool parse(const void* data,size_t bytes,int expected,std::vector<Entry>& bank){
  if(!data||bytes<11||bytes>4*1024*1024||expected<1)return false;
  juce::MemoryInputStream in(data,bytes,false);
  auto byte=[&](){return int(uint8_t(in.readByte()));};
  auto label=[&](){
   char buf[81]{};
   for(int n=0;n<=80&&in.getNumBytesRemaining()>0;n++){
    char c=in.readByte();
    if(!c)return juce::CharPointer_UTF8::isValidString(buf,n)?juce::String::fromUTF8(buf,n):juce::String();
    if(uint8_t(c)<32)break;
    buf[n]=c;
   }
   return juce::String();
  };
  const auto kind=label();const bool now=kind=="Fanan097";
  if((!now&&kind!="Fanan096")||in.readShort()!=expected)return false;
  for(int i=0;i<expected;i++){
   Entry e;e.name=label();const auto genre=label(),sign=label();e.bpm=in.readShort();
   if(e.name.isEmpty()||genre.isEmpty()||sign.isEmpty()||e.bpm<40||e.bpm>240)return false;
   if(now){e.time=Meter::read(sign.toRawUTF8());if(text(e.time)!=sign)return false;}
   e.meter=text(e.time);const int size=e.time.steps(),longest=!now?maxBars:size>steps?maxBars:mostBars;
   for(auto& part:e.parts)for(int f=0;f<2;f++){
    auto& c=part[f];c.bars=byte();c.feel=now?byte():0;const int count=in.readShort();
    if((c.bars!=1&&c.bars!=2&&c.bars!=4&&c.bars!=8)||c.bars>(f?1:longest)||!validFeel(c.feel))return false;
    if(count<1||count>c.bars*size*7||in.getNumBytesRemaining()<(now?7:6)*count)return false;
    bool used[cellCount][7]{};
    for(int j=0;j<count;j++){
     Hit h;h.at=now?int(in.readShort()):byte();h.row=byte();h.zone=byte();h.velocity=byte();h.ms=in.readShort();
     if(h.at<0||h.at>=cellCount||h.row>=7||h.zone>10||h.velocity<1||h.velocity>127||h.ms<1||h.ms>5000||used[h.at][h.row])return false;
     if(barOf(h.at,c.bars)>=c.bars||stepOf(h.at,c.bars)>=size)return false;
     used[h.at][h.row]=true;c.hits.push_back(h);
    }
   }
   bank.push_back(std::move(e));
  }
  return in.getNumBytesRemaining()==0;
 }
 static juce::String text(const Meter& m){return juce::String(m.top)+"/"+juce::String(m.bottom);}
 static void rewrite(Entry& e,const Style& s){
  e.text=&s;e.meter=s.meter;e.time=Meter::read(s.meter);e.bpm=s.bpm;e.swing=s.swing;e.sixteenths=s.sixteenths;
  for(int p=0;p<7;p++)for(int f=0;f<2;f++){auto& c=e.parts[p][f];c.hits.clear();c.bars=1;if(!f)for(const char* t=s.part[p];*t&&*t!='/';++t)c.bars+=*t=='|';}
 }
 // The performances were measured to the nearest 32nd. Their strums are sixteenths,
 // so a hit in between belongs to a neighbour: the one on the eighth, or the other
 // if that is taken. One hand plays them: down on eighths, up between.
 static void tidy(Entry& e,int shift){
  for(auto& part:e.parts)for(auto& c:part){
   const int size=steps*c.bars;std::vector<Hit> hits;
   auto taken=[&](int at){return std::find_if(hits.begin(),hits.end(),[&](const Hit& h){return h.at==at;});};
   auto put=[&](Hit h,int at){
    h.at=at;const bool up=at%4==2;if(up&&(h.row==0||h.row==4))h.row=1;else if(!up&&h.row==1)h.row=0;
    auto same=taken(at);if(same==hits.end())hits.push_back(h);else if(h.velocity>same->velocity)*same=h;
   };
   for(auto& h:c.hits)h.at=(h.at+shift+size)%size;
   for(auto& h:c.hits)if(h.at%2==0)put(h,h.at);
   std::stable_sort(c.hits.begin(),c.hits.end(),[](const Hit& a,const Hit& b){return a.velocity>b.velocity;});
   for(auto& h:c.hits)if(h.at%2){
    const int step=h.at%4==1?-1:1;
    for(int at:{(h.at+step)%size,(h.at-step)%size})if(taken(at)==hits.end()){put(h,at);break;}
   }
   std::sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b){return a.at<b.at;});
   c.hits=std::move(hits);
  }
 }
 // What belongs together stands together, whatever version it came with. Genres
 // without a style, when there are no local ones, are left out.
 void sort(){
  static const std::vector<std::pair<const char*,std::vector<int>>> order={
   {"Blues",{0,1,2,3,4,118,120,119,121,
     156,157,158,159,160,161,162,163,164,165,166,167,168,169,170,171,172,173,174,175,176}},
   {"Country & Bluegrass",{55,56,58,59,57,
     177,178,179,180,181,182,183,184,185,186,187,188,189,190,191,192,193,194,195,196,197,198,199,200,201}},
   {"Folk",{15,16,17,18,19,62,61,60,63,95,
     202,203,204,205,206,207,208,209,210,211,212,213,214,215,216,217,218,219,220,221}},
   {"Pop",{5,6,7,8,9,83,84,85,86,87,96,89,88,90,82,110,108,109,112,
     222,223,224,225,226,227,228,229,230,231,232}},
   {"Pop Swing",{103,104,111,94,105,106,107,
     233,234,235,236,237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,252,253,254,255}},
   {"Pop Arpeggios",{73,74,75,76,77,93,97,
     256,257,258,259,260,261,262,263,264,265,266,267,268,269,270,271,272,273,274,275,276,277,278}},
   {"Indie & Alternative",{78,79,80,81,98,99,100,101,102,92,
     279,280,281,282,283,284,285,286,287,288,289,290,291,292,293,294,295,296,297,298}},
   {"Soul, R&B & Hip Hop",{46,48,49,113,114,115,116,117,64,65,66,67,
     299,300,301,302,303,304,305,306,307,308,309,310,311,312,313,314,315,316,
     442,443,444}},
   {"Funk",{10,11,12,13,14,122,123,124,125,
     317,318,319,320,321,322,323,324,325,326,327,328,329,330,331,332,333,334,335,336,337}},
   {"Jazz & Bossa",{45,47,70,72,68,69,
     338,339,340,341,342,343,344,345,346,347,348,349,350,351,352,353,354,355,356,357,358,359,360,361}},
   {"Latin & Flamenco",{20,21,22,23,24,50,51,52,53,54,71,
     362,363,364,365,366,367,368,369,370,371,372,373,374,375,376,377,378,379,380}},
   {"Caribbean & West Africa",{40,41,42,43,44,
     381,382,383,384,385,386,387,388,389,390,391,392,393,394,395,396,397,398,399,400,401,402,403,404,405,
     445,446,447}},
   {"Aegean & Anatolia",{35,36,37,38,39,
     406,407,408,409,410,411,412,413,414,415,416,417,418,419,420,421,422,423,424,425,426,427,428,429,430}},
   {"Georgian",{30,31,32,33,34}},
   {"Rock",{25,26,27,28,29,133,134,135,136,137,132,138,139,140,141,142}},
   {"Soft Rock & Ballads",{129,130,131,126,127,128,
     437,438,439,440,441}},
   {"Metal",{143,144,145,146,147,148,149,150,151,152,153,154,155,
     431,432,433,434,435,436}},
   {"Electronic",{448,449,450,451,452}}};
  genres.clear();
  for(auto& [name,ids]:order){Genre g{name,{}};for(int id:ids)if(id<size()&&!entries[size_t(id)].missing)g.styles.push_back(id);if(!g.styles.empty())genres.push_back(std::move(g));}
 }
};
const Library& library();
}
