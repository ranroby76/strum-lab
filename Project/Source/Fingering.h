#pragma once
#include <climits>
#include "Parts.h"
// Chord grips. Every candidate is a hand position on the neck: a window of
// neighbouring frets, open strings and muted strings. The cheapest one a real
// hand can hold wins. Costs are in arbitrary units, documented where applied.
namespace live::dsp {
struct Tuning{int n=0;Grip open{};};
inline Tuning tuningOf(const Model& m,const Params& p){
 Tuning t;t.n=m.count();t.open.fill(0);
 for(int i=0;i<t.n;i++)t.open[i]=m.tuning[i]+p.course(i,Tune);
 return t;
}
// Fingers needed for a set of frets (-1 muted, 0 open). The index finger may
// lie across the lowest fret if no open string sits underneath it.
inline int fingersFor(const int* fret,int n){
 int low=99,count=0,above=0,first=-1,last=-1;
 for(int i=0;i<n;i++)if(fret[i]>0){++count;low=std::min(low,fret[i]);}
 for(int i=0;i<n;i++){
  if(fret[i]==low){if(first<0)first=i;last=i;}
  if(fret[i]>low)++above;
 }
 if(!count||first==last)return count;
 for(int i=first;i<=last;i++)if(fret[i]==0)return count;
 return 1+above;
}
struct GripSearch{
 const Tuning& t;Chord chord;unsigned mask,essential;int target,span,best=INT_MAX;bool small,power;
 int fret[6]{},found[6]{};
 GripSearch(const Tuning& tune,Chord c):t(tune),chord(c),mask(chordTones(c)),essential(std::popcount(mask)>=4?mask&~128u:mask),
   target(c.bass>=0?c.bass:c.root),span(tune.n<=4?5:4),small(tune.n<=4),power(c.power||shapes[c.q]==129){}
 int pc(int note)const{return (note-chord.root+120)%12;}
 bool fits(int note,bool first)const{return (mask&(1u<<pc(note)))||(first&&chord.bass>=0&&note%12==target);}
 bool splitBarre(int low)const{
  int first=-1,last=-1;for(int i=0;i<t.n;i++)if(fret[i]==low){if(first<0)first=i;last=i;}
  for(int i=first;i<last;i++)if(fret[i]==0)return true;
  return false;
 }
 void leaf(int cost){
  unsigned used=0;int low=99,high=0,lowest=INT_MAX;
  for(int i=0;i<t.n;i++)if(fret[i]>=0){
   int note=t.open[i]+fret[i];used|=1u<<pc(note);lowest=std::min(lowest,note);
   if(fret[i]){low=std::min(low,fret[i]);high=std::max(high,fret[i]);}
  }
  if(!used)return;
  // The fifth is the one tone players drop from chords of four or more.
  unsigned missing=mask&~used;
  if((missing&128)&&std::popcount(mask)>=4){missing&=~128u;cost+=8;}
  cost+=175*std::popcount(missing);
  if(lowest%12!=target)cost+=chord.bass>=0?200:small?20:150;
  if(high){
   int fingers=fingersFor(fret,t.n),fretted=0;
   for(int i=0;i<t.n;i++)fretted+=fret[i]>0;
   // An open string that breaks up what would be a barre is awkward.
   if(fingers==fretted&&splitBarre(low))cost+=8;
   cost+=5*low+4*(high-low)+3*fingers+(fingers<fretted?6:0)+(fingers>4?600:0);
  }
  if(cost<best){best=cost;std::copy(fret,fret+6,found);}
 }
 void search(int s,int base,int active,int previous,int cost){
  // The position, and chord tones the remaining strings cannot supply any
  // more, set a floor under the final cost.
  int floor=cost;unsigned used=0;bool fretted=false;
  for(int i=0;i<s;i++)if(fret[i]>=0){used|=1u<<pc(t.open[i]+fret[i]);fretted|=fret[i]>0;}
  if(fretted)floor+=5*base+3;
  floor+=175*std::max(0,std::popcount(essential&~used)-(t.n-s));
  if(floor>=best)return;
  if(s==t.n){leaf(cost);return;}
  auto use=[&](int f){
   int note=t.open[s]+f;if(!fits(note,active==0))return;
   fret[s]=f;search(s+1,base,active+1,note,cost+(note==previous?20:0));
  };
  use(0);for(int f=base;f<base+span;f++)use(f);
  // Skipping bass strings is routine, resting on the treble less so, and a
  // muted string inside a strum is a last resort.
  fret[s]=-1;
  if(!active)search(s+1,base,0,-1,cost+(small?40:14));
  else{
   int rest=0;for(int i=s;i<t.n;i++){fret[i]=-1;rest+=power?4:30;}
   if(cost+rest<best)leaf(cost+rest);
   fret[s]=-1;search(s+1,base,active,-1,cost+45);
  }
 }
};
inline Grip fingering(const Tuning& t,Chord chord){
 GripSearch g(t,chord);
 for(int base=1;base<=10&&5*base<g.best;base++)g.search(0,base,0,-1,0);
 Grip notes;notes.fill(-1);
 for(int i=0;i<t.n;i++)if(g.best<INT_MAX&&g.found[i]>=0)notes[i]=t.open[i]+g.found[i];
 return notes;
}
inline Grip fingering(const Model& m,const Params& p,Chord chord){return fingering(tuningOf(m,p),chord);}
struct Bass{int string=-1,note=-1;};
inline Bass rootBass(const Tuning& t,const Grip& grip){
 Bass b;for(int i=0;i<t.n;i++)if(grip[i]>=0&&(b.string<0||grip[i]<b.note))b={i,grip[i]};
 return b;
}
// The answering note of an alternating bass: the fifth, taken from the held
// grip or by moving one finger to a silent bass string.
inline Bass altBass(const Tuning& t,const Grip& grip,Chord chord){
 const Bass root=rootBass(t,grip);
 if(root.string<0)return root;
 const unsigned mask=shapes[chord.q];const int fifth=(chord.root+(mask&128?7:mask&64?6:mask&256?8:7))%12;
 int reach=3;for(int i=0;i<t.n;i++)if(grip[i]>=0)reach=std::max(reach,grip[i]-t.open[i]);
 for(int i=0;i<=t.n/2-(t.n>4?1:0);i++)if(i!=root.string&&grip[i]>=0&&grip[i]%12==fifth)return {i,grip[i]};
 for(int i=0;i<t.n/2;i++)if(grip[i]<0)for(int f=0;f<=reach;f++)if((t.open[i]+f)%12==fifth)return {i,t.open[i]+f};
 for(int i=0;i<t.n;i++)if(i!=root.string&&grip[i]>=0)return {i,grip[i]};
 return root;
}
}
