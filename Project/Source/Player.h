#pragma once
#include "Fingering.h"
#include "Tone.h"
#include "NoteBalance.h"
#include "WaveLayer.h"
#include "HandVoice.h"
namespace live::dsp {
struct Course{
 StringVoice voices[2][3];int current=0,count[2]{},wait=-1,note=-1;
 Pluck next;
 ContactVoice queued,contact;
 double scrape=1;
 int previousTake=-1;
 std::atomic<int>* indicator=nullptr;
 void stop(){count[0]=count[1]=0;wait=note=-1;contact={};queued={};previousTake=-1;}
 void damp(int frames){
  for(int k=0;k<2;k++)for(int j=0;j<count[k];j++)voices[k][j].cut(frames);
 }
 void tick(Stereo& mix,const Model& m,const Params& p,double sr,double ratio){
  if(wait==0){
   wait=-1;contact=queued;
   if(contact.level!=0&&p.v[Aggression])contact.level*=1.+.60*strikeEdge(p,m,next.string);
   if(indicator&&contact.index>=0)indicator->store(next.string*8+contact.index,std::memory_order_relaxed);
   damp(int(sr*.009));current^=1;note=next.note;
   int n=count[current]=m.wires(next.string);char pair=m.pair(next.string);
   for(int j=0;j<n;j++){
    auto h=next;
    if(j==1&&(pair=='o'||pair=='x'))h.note+=12;
    if(j){h.detune+=(j==1?1:-1)*(1.+p[Drift]*15);h.seed+=j*7193;h.pan+=j==1?.095:-.095;}
    h.amp*=(j?.73:1.)/std::sqrt(double(n));
    voices[current][j].start(h,p,m,sr);
    if(scrape!=1)voices[current][j].noise*=scrape;
   }
  }else if(wait>0)--wait;
  for(int k=0;k<2;k++){
   bool alive=false;
   for(int j=0;j<count[k];j++){
    auto& v=voices[k][j];v.tick(mix,ratio);
    if(v.age<v.end&&v.fade>0)alive=true;
   }
   if(!alive)count[k]=0;
  }
 }
};
// Everything behind the strings. The body and the passive string resonances
// are feed-forward paths, so no setting can make them build up.
struct Body {
 Band open[6];AcousticBody wood;Amplifier amp;
 double dc[2]{},lp[2]{},hp=0,cut=0,drive=0,scale=1;
 double rustle=0,fall=0,previous=0;Random noise;double level=1;
 // Resonator cones and skins: six broad resonances beside the direct sound.
 Band few[6];bool simple=false;double cone=0;
 Biquad colour[2][4];bool voiced=false;
 void configure(const Model& m,const Params& p,double sr){
  for(int i=0;i<m.count();i++)open[i].set(hz(m.tuning[i]+p.course(i,Tune)+12*p.course(i,Octave)+.01*p.course(i,Fine)),22.+120*p[Resonance],sr);
  simple=m.type==Cone||m.type==Skin;
  if(m.type==Mag)amp.configure(p,.01*factory(int(&m-instruments),Drive),sr);
  else if(!simple)wood.configure(m,p,sr);
  else{
   const double size=std::exp2(.80*(.5-p[Size])),q=2.+p[Resonance]*10;
   const double f[]={m.air,m.top,m.top*1.29,m.bridge,m.bridge*1.51,m.bridge*.684};
   for(int i=0;i<6;i++)few[i].set(f[i]*size,q*(i>=3&&m.type==Cone?3.1:1.),sr);
   cone=m.type==Cone?1.68:1.32;
  }
  if(const Voicing* v=voicingOf(m)){
   voiced=true;const double size=std::exp2(.80*(.5-p[Size]));
   for(auto& side:colour)for(int i=0;i<4;i++)side[i].peak(v->colour[i][0]*size,v->colour[i][1],v->colour[i][2],sr);
  }
  hp=1-std::exp(-twoPi*(25+260*p[Highpass]*p[Highpass])/sr);
  cut=1-std::exp(-twoPi*(620.+16000*p[Tone]*p[Tone])/sr);
  drive=.22;scale=1+.075*drive;
  fall=std::exp(-1./(sr*.016));level=levelOf(m);
 }
 // What all of this does to a quiet tone, as a factor for its power. For the note balance.
 double powerAt(double f,const Model& m,const Params& p,double sr)const{
  const Phasor z=std::polar(1.,-twoPi*std::min(f,.45*sr)/sr);
  Phasor open6=0;for(int s=0;s<m.count();s++)if(!p.course(s,Mute))open6+=through(open[s],z);
  Phasor x=1.+open6*p[Sympathy]*.62;
  if(m.type==Mag)x*=through(amp,z);
  else if(simple){
   const Phasor warm=through(few[0],z)*.74+through(few[1],z)*.86+through(few[2],z)*.60,sparkle=through(few[3],z)+.68*through(few[4],z)+.48*through(few[5],z);
   x+=warm*p[Depth]+sparkle*p[Bridge]*cone;
  }else x*=through(wood,z);
  if(voiced)for(auto& c:colour[0])x*=through(c,z);
  return std::norm(x*(1.-lowpassed(hp,z))*lowpassed(cut,z)*level);
 }
 // "strings" holds every string on its own for the driven amplifier. "direct" is
 // how far an electric guitar leaves its own amplifier out, for the cabinet of
 // the Effects page. That one wants the strings half as loud again.
 void tick(Stereo& z,const Model& m,const Params& p,double spread,double* strings,double direct){
  double mid=.5*(z.l+z.r),side=.5*(z.l-z.r);
  if(rustle>1.e-7){double r=noise.next(),x=rustle*(r-previous);mid+=x;strings[0]+=x;previous=r;rustle*=fall;}
  double radiated=0;
  if(simple){
   const double warm=few[0].tick(mid)*.74+few[1].tick(mid)*.86+few[2].tick(mid)*.60;
   const double sparkle=few[3].tick(mid)+.68*few[4].tick(mid)+.48*few[5].tick(mid);
   radiated=warm*p[Depth]+sparkle*p[Bridge]*cone;
  }
  double sympathetic=0;
  for(int s=0;s<m.count();s++)if(!p.course(s,Mute))sympathetic+=open[s].tick(mid);
  mid+=sympathetic*p[Sympathy]*.62;
  Stereo out;
  if(m.type==Mag){
   out.l=mid+side;out.r=mid-side;const Stereo bare=out;amp.tick(out,strings,m.count());
   if(direct>0){out.l+=direct*(1.5*bare.l/level-out.l);out.r+=direct*(1.5*bare.r/level-out.r);}
  }
  else if(simple){mid+=radiated;out.l=mid+side;out.r=mid-side;}
  else{
   wood.tick(mid,out);
   const double centre=.5*(out.l+out.r),wide=.5*(out.l-out.r)*spread;
   out.l=centre+wide+side;out.r=centre-wide-side;
  }
  for(int i=0;i<2;i++){
   double x=(i?out.r:out.l)*level;
   if(voiced)for(auto& c:colour[i])x=c.tick(x);
   dc[i]+=hp*(x-dc[i]);lp[i]+=cut*(x-dc[i]-lp[i]);
   double val=lp[i]*drive;
   (i?z.r:z.l)=lp[i]*scale/std::sqrt(1+val*val);
  }
 }
};
// Cayman's filters behind the instrument, one per side.
struct Filters {
 caymanflt::Filter side[2];double rate=0,shown=-1,env=0,fall=1;int count=0;
 // The combs need memory, so this runs before the audio does.
 void allocate(double sr){if(rate!=sr){rate=sr;for(auto& f:side)f.prepare(sr);clear();}}
 void clear(){for(auto& f:side)f.reset();shown=-1;env=0;count=0;}
 // Shelves and peaks can add 18 dB. Loud ones round off below full scale.
 static double ceiling(double x){const double a=std::abs(x);return a<=.6?x:std::copysign(.6+.4*std::tanh((a-.6)/.4),x);}
 void tick(Stereo& z,const Params& p,double sr){
  if(!p.v[Filter])return;
  if(--count<=0){
   count=16;fall=std::exp(-count/(.30*sr));env*=fall;
   // Every stroke pushes the cutoff by up to five octaves and lets it return.
   const double to=std::log2(cutoffHz(p.v[Cutoff]))+5*p[Sweep]*env;
   shown=shown<0?to:shown+.3*(to-shown);
   for(auto& f:side){f.setType(p.v[Filter]-1);f.setParams(float(std::exp2(std::min(shown,15.))),float(p[Peak]));}
  }
  // Strings are quieter than Cayman's oscillators. Its saturating types
  // should see a similar level.
  z.l=ceiling(side[0].process(float(3*z.l))/3.);z.r=ceiling(side[1].process(float(3*z.r))/3.);
 }
};
// How far the strings are driven one by one: what Drive adds above the guitar's own setting.
inline double stringDrive(int g,const Params& p){const double own=.01*factory(g,Drive);return std::max(0.,(p[Drive]-own)/std::max(.6,1-own));}
struct Player {
 ContactVoice isolated;HandVoices hands;
 void previewContact(const Settings& s,int i,int take,bool up){
  if(model<0||i<0||i>=instruments[model].count())return;
  int last=-1;isolated.start(s.picks[model].current(),model,i,instruments[model].count(),up,.83,.18,0,1.,sr,1,last,take,true);
  s.lastPick=i*8+take;
 }
 Course strings[6];DrivenString driven[6];Overdrive overdrive;Body body;Filters filters;WaveLayer wave;NoteBalance balance;
 double sr=48000;int model=-1;Params patch{};
 // Live controls: key velocity scales every stroke, the wheel adds palm mute.
 double touch=1,wheel=0;
 // No stroke gets harder than this: the limiter for the velocities of the styles.
 double most=1;
 // Pitch wheel in semitones and finger vibrato from aftertouch, 0 to 1.
 double bend=0,vibrato=0;
 // The sequencer's own pitch line, in semitones on top of the wheel.
 double line=0;
 double bent=0,shaken=0,swing=0,ratio=1,spread=1;int control=0;
 bool ready=false;
 Tuning tuned;Grip grip{};int gripKey=-1;
 // The grips found so far. A search can take a quarter of a millisecond, a chord that comes
 // back should cost nothing.
 struct Known{int key=-1;Grip grip{};};
 std::array<Known,251> known{};
 // For which instrument and sample rate the note balance was worked out. The patch is "patch".
 int balanced=-1;double balancedAt=0;
 int lastChord=-1,tail=0;
 // Above 100 % Release also decides how long open strings ring once the keys are
 // up: 44 ms for every percent, so 213 % is five seconds until silence.
 static constexpr double longest=8.8;
 // Memory for the filters, ahead of the audio.
 void allocate(double rate){filters.allocate(rate);wave.allocate(rate);}
 int ringing()const{return int(sr*std::clamp(4.4*(patch[Fade]-1),0.,longest));}
 void letRing(){
  wave.release();
  const int n=ready?ringing():0;if(n<=0||tail<=0)return;
  for(auto& c:strings){
   for(int k=0;k<2;k++)for(int j=0;j<c.count[k];j++)c.voices[k][j].ringOn(n,sr,patch[RingShape]);
   if(c.wait>=0)c.next.ring=n;
  }
  tail=std::max(tail,n+int(.08*sr));
 }
 void reset(){
  hands={};isolated={};for(auto& c:strings)c.stop();
  for(auto& d:driven)d={};
  body={};filters.clear();wave.clear();ready=false;bent=shaken=swing=0;ratio=1;control=0;model=-1;lastChord=gripKey=-1;tail=0;
 }
 void prepare(int g,const Patch& settings,double rate){
  allocate(rate);
  if(model!=g||sr!=rate){reset();model=g;sr=rate;}
  // Filters are only worked out again when a control has moved.
  Params now;now.read(settings);
  // Aggression is captured on each attack and needs no body rebuild.
  patch.v[Aggression]=now.v[Aggression];
  const bool moved=std::memcmp(now.v,patch.v,sizeof(now.v))!=0;
  if(!ready||moved){patch=now;body.configure(instruments[g],patch,sr);overdrive.configure(stringDrive(g,patch),sr);ready=true;}
  // A stop or a jump of the song changes nothing about it.
  if(moved||balanced!=g||balancedAt!=sr){balance.stale=true;balanced=g;balancedAt=sr;}
  for(int i=0;i<6;i++)if(patch.course(i,Mute)||!patch.course(i,Level)){strings[i].stop();wave.damp(i,int(.005*sr));}
 }
 static int keyOf(const Chord& chord){return (chord.code()*13+chord.bass+1)*2+(chord.power?1:0);}
 // Another tuning needs other grips.
 void tune(const Tuning& now){if(now.n!=tuned.n||now.open!=tuned.open){tuned=now;gripKey=-1;for(auto& k:known)k.key=-1;}}
 void take(int key,const Grip& found){gripKey=key;grip=found;known[size_t(key)%known.size()]={key,found};}
 // The grip search is only done for a chord that is new in this tuning.
 const Grip& hold(Chord chord){
  tune(tuningOf(instruments[model],patch));const int key=keyOf(chord);
  if(key!=gripKey){const auto& k=known[size_t(key)%known.size()];if(k.key==key){gripKey=key;grip=k.grip;}else take(key,fingering(tuned,chord));}
  return grip;
 }
 // The hand holds the grip as if every string had its usual pitch. The octave of
 // a string only moves what is heard. A string that is left out stays out.
 int heard(int i,int note)const{return note<0?note:note+12*patch.course(i,Octave);}
 bool playable(int i)const{return !patch.course(i,Mute)&&patch.course(i,Level)>0;}
 // Reduce a grip to the strings of one zone. Zones never come back empty
 // while the grip has a playable string.
 void select(int zone,Grip& notes,Chord chord)const{
  const int n=tuned.n;int active[6],num=0;
  for(int i=0;i<n;i++)if(notes[i]>=0&&playable(i))active[num++]=i;
  if(!num||zone==AllStrings)return;
  Grip only;only.fill(-1);
  if(zone==LowStrings||zone==HighStrings){
   const int half=std::max(1,zone==LowStrings?(num+1)/2:num/2);
   for(int j=0;j<half;j++){int i=active[zone==LowStrings?j:num-1-j];only[i]=notes[i];}
  }else{
   Bass b;
   if(zone==BassNote)b=rootBass(tuned,notes);
   else if(zone==AltBass)b=altBass(tuned,notes,chord);
   else{
    // A string outside the grip hands over to its nearest neighbour.
    int want=std::max(0,n-1-(zone-String1)),pick=active[0];
    for(int j=1;j<num;j++)if(std::abs(active[j]-want)<std::abs(pick-want))pick=active[j];
    b={pick,notes[pick]};
   }
   if(!playable(b.string))b={active[0],notes[active[0]]};
   only[b.string]=b.note;
  }
  notes=only;
 }
 // "moment" seeds the natural variation. Equal moments sound identical.
 void strike(Chord chord,int k,int cell,uint32_t moment,const Cell& c,int take,const Settings& s,int solo=-1,int auditionTake=-1,bool handOnly=false,const std::atomic<int16_t>* shares=nullptr){
  const auto& m=instruments[model];const auto& p=patch;
  int n=m.count();if(solo>=n&&solo!=6)return;
  Grip notes=m.tuning;
  if(solo<0)notes=hold(chord);
  else for(int i=0;i<n;i++)notes[i]+=p.course(i,Tune);
  uint32_t seed=scramble(moment*0x9e3779b1u+uint32_t(k)*7919u)^scramble(uint32_t(87391+chord.code()*1217+take*10007));
  Random rng{seed|1u};
  const auto& hand=s.picks[model].current().hand;
  const double impact=hand[HImpact]*c[Impact]*.0001;
  const bool tapping=handOnly||hand[HTap]||c[TapOnly];
  if(!tapping&&solo<0&&lastChord!=gripKey){
   for(int i=0;i<n;i++){
    auto& v=strings[i];const int note=heard(i,notes[i]);if(v.note!=note)v.damp(int(sr*.048));
    if(v.wait>=0&&v.next.note!=note)v.wait=-1;
    wave.change(i,note,p);
   }
   if(lastChord>=0)body.rustle=.017*p[Fret]*m.noise;
   lastChord=gripKey;
  }
  const int zone=solo<0?std::clamp(c[Strings],0,int(String6)):int(AllStrings);
  const bool whole=zone==AllStrings;
  if(!whole)select(zone,notes,chord);
  double velocity=std::clamp(c[Velocity]/127.*touch,.01,std::clamp(most,.01,1.)),dynamics=.01*s.knob[0];
  // The lane scales one impact per stroke, independently of the pick on each string.
  // Damping closes the selected courses only. A pure tap leaves an open chord alone.
  const double damping=(10000-(100-hand[HDamp])*(100-c[Damp]))*.0001;
  const int closeTime=int(sr*(.007+.68*(1.-damping)*(1.-damping)*(1.-damping)));
  if(damping>0&&!handOnly)for(int i=0;i<n;i++)if((whole||notes[i]>=0)&&(solo<0||solo==6||solo==i)){
   strings[i].damp(closeTime);wave.damp(i,closeTime);
   if(strings[i].wait>=0)strings[i].wait=-1;
  }
  // Out of silence a note starts where the wheel stands, it does not glide there.
  // This comes before the hand, which ends the silence.
  if(tail<=0&&!wave.busy())bent=bend+line;
  if(impact>0){
   constexpr double strength[]={.82,.52,.39,.94,1.,.24,.42};
   hands.start(hand,m,p,sr,velocity,impact*(tapping?1.:strength[k]),seed);
   tail=std::max(tail,hands.remaining+int(.085*sr));
  }
  if(tapping)return;
  // The instrument's Decay and Release scale those of every hit.
  const double longer=p[Length],release=c[2]*p[Fade];
  if(k==3||k==5)for(int i=0;i<n;i++)if(whole||notes[i]>=0){
   auto& v=strings[i];
   const int quick=int(sr*(k==5?.053:.023+.11*(1-velocity)+.00022*release));v.damp(quick);wave.damp(i,quick);
   if(v.wait>0)v.wait=-1;
  }
  int order[6],num=0;bool up=k==1||((k==2||k==6)&&take);
  for(int j=0;j<n;j++){
   int i=up?n-1-j:j;
   if((solo<0||solo==6||solo==i)&&notes[i]>=0&&playable(i))order[num++]=i;
  }
  if(!num)return;
  // A full strum lays the hand back on strings the grip leaves out.
  if(whole&&solo<0)for(int i=0;i<n;i++)if(notes[i]<0){strings[i].damp(int(sr*.048));wave.change(i,-1,p);}
  bool profile=s.profile!=0;
  spread=std::min(1.6,patch[Width]*s.knob[7]*.02*1.9);
  double fraction=k==1?.53:k==2?.68:k==6?.80:k==4?1.:.91;
  if(k==0&&cell%16==0&&profile)fraction=.98;
  if(profile)fraction+=.16*rng.next();
  int play=std::clamp(int(std::round(num*(fraction+.96*(p[Reach]-.61)))),1,num);
  if(p.v[Reach]==100||k==4||solo==6||!whole)play=num;
  double roll=p.v[Spread]*.001*(up?.63:k==2?1.6:k==4?.65:k==3?.48:1.);
  roll*=1+.20*rng.next();
  double sustain=s.knob[3]*.01;
  double extra=std::max(0.,(sustain-.6)/.4);
  double d=std::min(5.,c[1]*.001*longer);
  double hold=d*(1.+(std::min(1.,sustain/.6)-1.)*.88*(1-d/5.));
  hold+=(5.-hold)*extra*extra;
  double length=rings(k)?std::min(5.,hold+release*.001+.015):std::min(1.,(k==3?.14:k==5?.10:.46)*longer);
  if(solo>=0)length=3.;
  double palm=std::min(1.,p[Palm]+.9*wheel);palm*=palm;
  double weight=k==5?.22:k==3?.68:k==6?.62:k==2?.76:k==1?.85:1.;
  double force=std::clamp(velocity*(.60+.45*s.knob[4]*.01+.32*dynamics),.06,1.2);
  double gain=.118*weight*std::pow(velocity,1.+.52*dynamics)*(1+.26*dynamics*rng.next())/std::sqrt(double(std::max(3,n)));
  if(solo>=0&&solo<6)gain=.074;
  if(zone>=BassNote)gain*=1.25;
  // How hard each string is struck, by its place in the stroke, and what that does to
  // its level: the same as a lower velocity for this string alone. The stroke as a whole
  // keeps the loudness that its strongest string stands for, within 3 dB.
  double press[6]{},level[6]{},loudest=0,sum=0,least=1;
  for(int j=0;j<play;j++){
   press[j]=shares?std::clamp(shares[std::min(j,places-1)].load(std::memory_order_relaxed)*.01,0.,1.):1.;
   level[j]=std::pow(press[j],1.+.52*dynamics);loudest=std::max(loudest,level[j]);sum+=level[j]*level[j];least=std::min(least,press[j]);
  }
  if(least<1&&sum>0){const double whole=std::min(1.42,loudest*std::sqrt(play/sum));for(int j=0;j<play;j++)level[j]*=whole;}
  // With an order of their own the strings differ less by chance, or it would be lost.
  const double chance=.17-.08*std::min(1.,4*(1-least));
  const double evening=s.balance*.5;if(evening>0)balance.refresh(m,p,body,sr);
  for(int j=0;j<play;j++){
   if(press[j]<=0)continue;
   int i=order[j];auto& course=strings[i];
   double t=roll*(j+(j?.16*rng.next():0.))/std::max(1,n-1);
   int delay=int(sr*t);
   double tilt=level[j]*(1.+chance*rng.next());
   double excitation=press[j]*force*(.38+.0096*p.course(i,Force));
   double shade=profile?(m.type==Mag&&k==3?1.23:m.type==Cone&&k==2?1.18:k==1?.97:1.):1.;
   double power=gain*tilt*shade*p.course(i,Level)/80.*(.65+.35*excitation)*(j==0?1.1:1.);
   // The wavetable layer goes round the body, so it keeps the level without the balance.
   const double plain=power;double tint=0;
   if(evening>0){const auto fix=balance.fix(m,p,i,heard(i,notes[i]),evening);power*=fix.level;tint=fix.tilt;}
   int frames=std::max(12,int(sr*length)-delay);
   double mute=k==3?.042:k==5?.027:k==6?.60:1.;
   mute*=longer;
  if(!rings(k))mute*=std::exp((9-c[1])*.025);
   // Short strokes on the bass side rest the palm on the strings.
   else if((zone==LowStrings||zone==BassNote||zone==AltBass)&&c[1]<250)palm=std::max(palm,.8*(1-16.e-6*c[1]*c[1]));
   if(damping>0){
    // Continuous shortening, even on long sustains. Keep a few ms for the contact.
    frames=std::max(12,int(frames/(1.+damping*frames/std::max(1,closeTime))));
    mute*=1.-.96*damping;
   }
   int rel=std::min(int(sr*(.012+.001*release)),frames/2);
   double attack=std::min(sr*(.0007+.001*c[0]),frames*.4);
   course.next={i,heard(i,notes[i]),k,delay,frames,std::max(1,rel),power,
    p[Width]*s.knob[7]*.02*p.course(i,Pan)/100.,std::max(1.,attack),
    9.*p[Drift]*rng.next(),excitation,mute,palm,
    k==6?(take?-1.:-2.):0.,tint,uint32_t(rng.state+7919*i)};
   // Auditioned strings have no key to wait for.
   if(solo>=0&&damping<=0)course.next.ring=ringing();
   // The original scrape and the sampled component share the stroke intensity.
   // Contact starts inside Course::tick, following delayed and cancelled strings.
   auto& pick=s.picks[model].current();const int source=pick[CSource];
   const double blend=source==Original?0.:source==Sampled||source==NoContact?1.:pick[CBlend]*.01;
   const double amount=c[PickAmount]*.01;
   course.scrape=amount*(1.-blend);course.indicator=&s.lastPick;
   course.queued.start(pick,model,i,n,up,velocity*press[j],power,course.next.pan,
     amount*s.knob[4]*.01,sr,scramble(seed+unsigned(i)*137),course.previousTake,auditionTake);
   course.wait=delay;
   // The wavetable layer plays along, except where a hand only touches the strings.
   if(k!=5)wave.start(i,course.next.note,delay,rings(k)?frames-course.next.release:int(.045*sr),plain,course.next.pan,course.next.slide,!rings(k),p);
  }
  filters.env=std::max(filters.env,velocity);
  // Let the body ring out after the last string.
  tail=std::max(tail,int(sr*std::min(5.,length+.08)));
  if(solo>=0)tail=std::max(tail,ringing()+int(.08*sr));
 }
 bool sounding()const{return tail>0||wave.busy();}
 // The second guitar follows the hands on the first one. A grip that one has found
 // already need not be searched again.
 void follow(const Player& first){wheel=first.wheel;bend=first.bend;vibrato=first.vibrato;line=first.line;}
 void share(const Player& first,const Chord& chord){
  if(model<0||model!=first.model||first.gripKey!=keyOf(chord))return;
  tune(tuningOf(instruments[model],patch));if(gripKey!=first.gripKey&&first.tuned.n==tuned.n&&first.tuned.open==tuned.open)take(first.gripKey,first.grip);
 }
 // "farthest" is how high the spare guitar may go when all strings that have a note are busy.
 static constexpr int frets=20,farthest=36;
 // Samples until the note on a string has had its full length. What follows is its release.
 // The last few milliseconds do not count, so notes that follow each other can share a string.
 int toGo(int i)const{
  const auto& c=strings[i];if(c.wait>=0)return std::max(1,c.next.life-c.next.release);
  int left=0;for(int j=0;j<c.count[c.current];j++){const auto& v=c.voices[c.current][j];if(v.drop<=0&&v.fade>0)left=std::max(left,v.end-v.release-v.age);}
  return left>int(.015*sr)?left:0;
 }
 // The best string for a note, or -1: the one that has it in the grip, or one near by. A string
 // that still has a note to finish is only used to play the same note again. With "force" the
 // one that is done soonest gives way.
 int place(int note,unsigned taken,bool force,int reach=frets)const{
  int best=-1;double least=1.e9;
  for(int i=0;i<tuned.n;i++){
   const int fret=note-tuned.open[i];if(!playable(i)||taken>>i&1||fret<0||fret>reach)continue;
   const bool rings=strings[i].count[0]||strings[i].count[1]||strings[i].wait>=0;
   const int now=strings[i].wait>=0?strings[i].next.note:strings[i].note;const bool same=rings&&now==heard(i,note);const int left=toGo(i);
   if(left&&!same&&!force)continue;
   const double cost=.3*fret-(grip[i]==note?3.:0.)+(rings&&!same?1.5:0.)+(!left?0.:same?-100.:100.+1000*left/sr);
   if(cost<least){least=cost;best=i;}
  }
  return best;
 }
 // Another chord takes over: what is only fading and does not belong to it ends with the first
 // note of the new one. A note that has not had its length yet stays.
 void turn(const Chord& chord){
  hold(chord);if(lastChord==gripKey)return;
  const unsigned has=chordTones(chord);
  if(lastChord>=0)for(int i=0;i<tuned.n;i++)if(const int at=strings[i].note;at>=0&&!toGo(i)&&!(has>>((at-chord.root+120)%12)&1)){strings[i].damp(int(sr*.048));wave.damp(i,int(sr*.048));}
  lastChord=gripKey;
 }
 // One note of the picking roll, "written" over a C chord. It sounds like a stroke on one string
 // alone and always gets its full length: if all strings that have it are still busy, the
 // "spare" guitar plays it. "taken" are the strings of the other notes of this moment.
 // Returns the string, or -1 if all are taken.
 int pluck(const Chord& chord,int written,int force127,double seconds,uint32_t moment,bool up,const Settings& s,unsigned& taken,Player* spare=nullptr){
  if(model<0||chord.root<0)return -1;
  turn(chord);if(spare){if(spare->model!=model)spare=nullptr;else{spare->share(*this,chord);spare->turn(chord);}}
  int lowest=128;for(int i=0;i<tuned.n;i++)if(playable(i))lowest=std::min(lowest,tuned.open[i]);
  if(lowest>127)return -1;
  for(int note=toneFor(written,chord,lowest);note>=lowest;note-=12){
   if(const int i=place(note,taken,false);i>=0){taken|=1u<<i;sing(i,note,written,force127,seconds,moment,up,s);return i;}
   if(spare){int i=spare->place(note,0,false);if(i<0&&place(note,0,true)>=0)i=spare->place(note,0,false,farthest);if(i>=0){spare->sing(i,note,written,force127,seconds,moment,up,s);return i;}}
   if(const int i=place(note,taken,true);i>=0){taken|=1u<<i;sing(i,note,written,force127,seconds,moment,up,s);return i;}
  }
  return -1;
 }
 void sing(int best,int note,int written,int force127,double seconds,uint32_t moment,bool up,const Settings& s){
  const auto& m=instruments[model];const auto& p=patch;const int n=m.count();auto& course=strings[best];
  const int left=(course.wait>=0?course.next.note:course.note)==heard(best,note)?toGo(best):0;
  const uint32_t seed=scramble(moment*0x9e3779b1u+uint32_t(written)*7919u);Random rng{seed|1u};
  const double velocity=std::clamp(force127/127.*touch,.01,std::clamp(most,.01,1.)),dynamics=.01*s.knob[0];
  if(!sounding())bent=bend+line;
  spread=std::min(1.6,p[Width]*s.knob[7]*.02*1.9);
  // Never shorter than drawn. Sustain above its middle and Release add to it, as for a stroke.
  const double extra=std::max(0.,(s.knob[3]*.01-.6)/.4),release=255*p[Fade];double hold=seconds;
  if(hold<5)hold+=(5.-hold)*extra*extra;
  // The same note once more on this string does not end the first one early.
  hold=std::max(hold,left/sr);
  const double length=hold+release*.001+.015;
  double palm=std::min(1.,p[Palm]+.9*wheel);palm*=palm;
  const double force=std::clamp(velocity*(.60+.45*s.knob[4]*.01+.32*dynamics),.06,1.2),excitation=force*(.38+.0096*p.course(best,Force));
  const double gain=.118*1.25*(up?.85:1.)*std::pow(velocity,1.+.52*dynamics)*(1+.13*dynamics*rng.next())/std::sqrt(double(std::max(3,n)));
  const double plain=1.1*gain*(1.+.08*rng.next())*p.course(best,Level)/80.*(.65+.35*excitation);
  NoteBalance::Fix fix;if(const double evening=s.balance*.5;evening>0){balance.refresh(m,p,body,sr);fix=balance.fix(m,p,best,heard(best,note),evening);}
  const double power=plain*fix.level;
  const int frames=std::max(12,int(sr*length)),rel=std::min(int(sr*(.012+.001*release)),frames/2);
  course.next={best,heard(best,note),up?1:0,0,frames,std::max(1,rel),power,
   p[Width]*s.knob[7]*.02*p.course(best,Pan)/100.,std::max(1.,std::min(sr*.0017,frames*.4)),
   9.*p[Drift]*rng.next(),excitation,p[Length],palm,0.,fix.tilt,uint32_t(rng.state+7919*best)};
  auto& pick=s.picks[model].current();const int source=pick[CSource];
  const double blend=source==Original?0.:source==Sampled||source==NoContact?1.:pick[CBlend]*.01;
  course.scrape=1.-blend;course.indicator=&s.lastPick;
  course.queued.start(pick,model,best,n,up,velocity,power,course.next.pan,s.knob[4]*.01,sr,scramble(seed+unsigned(best)*137),course.previousTake);
  course.wait=0;
  wave.start(best,course.next.note,0,frames-course.next.release,plain,course.next.pan,0,false,p);
  filters.env=std::max(filters.env,velocity);
  tail=std::max(tail,int(sr*(length+.08)));
 }
 Stereo tick(double direct=0){
  Stereo out;
  if(model<0||(tail<=0&&!wave.busy()))return out;
  auto& m=instruments[model];
  if(--control<=0){
   control=StringVoice::tuneEvery;
   bent+=.25*(bend+line-bent);shaken+=.02*(vibrato-shaken);
   swing+=5.4*control/sr;swing-=std::floor(swing);
   ratio=std::exp2((bent+.22*shaken*std::sin(twoPi*swing))/12);
  }
  if(tail<=0)return out;
  --tail;
  double each[6]{};Stereo dry{};
  for(int i=0;i<m.count();i++){
   Stereo one;strings[i].tick(one,m,patch,sr,ratio);
   auto& contact=strings[i].contact;
   if(contact.level!=0){
    const double z=contact.tick(),a=z*(1-contact.pan),b=z*(1+contact.pan);
    one.l+=a*contact.feed;one.r+=b*contact.feed;
    dry.l+=a*(1-contact.feed);dry.r+=b*(1-contact.feed);
   }
   if(overdrive.wet>0){
    const double z=driven[i].tick(.5*(one.l+one.r),overdrive),pan=strings[i].next.pan;one.l=z*(1-pan);one.r=z*(1+pan);
   }
   out.l+=one.l;out.r+=one.r;each[i]=.5*(one.l+one.r);
  }
  if(hands.remaining)hands.tick(out,dry,each);
  body.tick(out,m,patch,spread,each,direct);out.l+=dry.l;out.r+=dry.r;filters.tick(out,patch,sr);
  if(tail<sr*.006){double scale=tail/(sr*.006);out.l*=scale;out.r*=scale;}
  if(tail==0){for(auto& v:strings)v.stop();body={};body.configure(m,patch,sr);filters.clear();}
  return out;
 }
 // The wavetable layer on its own, clear of the body and the amplifier. Call it after tick.
 Stereo layer(){return wave.tick(ratio,patch);}
};
}
