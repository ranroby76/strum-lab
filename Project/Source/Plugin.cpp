#include "Plugin.h"
#include <BinaryData.h>

using namespace juce;
namespace live {
const Library& library(){
 static const Library result=[]{
  Library lib;
  if(!lib.read(BinaryData::Performances_bin,BinaryData::Performances_binSize,Library::embedded))return lib;
  lib.bundled=lib.size();
  const auto path=SystemStats::getEnvironmentVariable("FANAN_STYLE_BANK",{});
  const File file=path.isNotEmpty()?File(path):File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Fanan/Strum Live/Styles/Local097.fbank");
  auto load=[](const File& f){MemoryBlock data;if(f.getSize()>0&&f.getSize()<=4*1024*1024)f.loadFileAsData(data);return data;};
  // The file of 0.9.6 beside it says how the same styles sounded then.
  const auto data=load(file),old=load(file.getSiblingFile("Local096.fbank"));
  if(lib.read(data.getData(),data.getSize(),Library::local)||lib.read(old.getData(),old.getSize(),Library::local))
   lib.remember(old.getData(),old.getSize(),Library::local);
  lib.extend();
  Presets::read(lib,Presets::root());
  return lib;
 }();
 return result;
}
// The number of a style in a file is one byte, as long as that was enough. From 254 on it
// is a 254 with the number behind it. 255 stands for no style, which is -1 here.
static void writeNumber(OutputStream& out,int id){if(id<0)out.writeByte(-1);else if(id<254)out.writeByte(char(id));else{out.writeByte(char(254));out.writeShort(short(id));}}
static int readNumber(InputStream& in){
 const int id=uint8_t(in.readByte());if(id!=254)return id==255?-1:id;
 const int more=in.readShort();return more>=254?more:Library::idCount;
}
static int numberBytes(int id){return id<254?1:3;}
File Presets::root(){
 if(elsewhere!=File())return elsewhere;
 if(const auto path=SystemStats::getEnvironmentVariable("FANAN_PRESETS",{});File::isAbsolutePath(path))return File(path);
 const String name="Fanan/Strum Lab";
#if JUCE_MAC
 return File("/Library/Application Support").getChildFile(name);
#elif JUCE_WINDOWS
 return File::getSpecialLocation(File::commonApplicationDataDirectory).getChildFile(name);
#else
 // Installed for one user, or for all.
 const File own=File("~/.local/share").getChildFile(name),shared=File("/usr/local/share").getChildFile(name);
 return own.isDirectory()?own:shared.isDirectory()?shared:File("/usr/share").getChildFile(name);
#endif
}
// Called while the library is made, so nothing in here may ask for it.
void Presets::read(Library& lib,const File& from){
 auto files=from.getChildFile("Styles").findChildFiles(File::findFiles,true,"*.fstyle");if(files.isEmpty())return;files.sort();
 std::vector<Library::Entry> found(static_cast<size_t>(Library::capacity));auto page=std::make_unique<Settings::Extra>(Library::ownFirst);
 for(const auto& f:files){
  MemoryBlock data;Settings::Own o;Meter m;
  if(f.getSize()>StyleFile::most||!f.loadFileAsData(data)||!StyleFile::read(data,o,m)||o.number<0||found[size_t(o.number)].filed||!StyleFile::read(data,o,m,page.get()))continue;
  auto& e=found[size_t(o.number)];e.filed=true;e.name=o.name;e.bpm=o.bpm;e.swing=o.swing;e.sixteenths=o.sixteenths;e.time=m;e.meter=String(m.top)+"/"+String(m.bottom);
  for(int p=0;p<7;p++)for(int k=0;k<2;k++){
   auto& sheet=e.sheets[p][k]=page->part[p][k].page();
   // For a style that is not in the program this is all there is.
   auto& clip=e.parts[p][k];clip.bars=sheet.bars;clip.feel=sheet.feel;
   for(const auto& n:sheet.notes)clip.hits.push_back({n.at,n.row,n.val[Strings],n.val[Velocity],n.val[Decay]});
  }
 }
 lib.adopt(found);
}
const unsigned char* contactData() noexcept{
 static_assert(BinaryData::Attacks_binSize==6*8*contactFrames*2);
 return reinterpret_cast<const unsigned char*>(BinaryData::Attacks_bin);
}
Live::Live():AudioProcessor(BusesProperties().withOutput("Main",AudioChannelSet::stereo(),true)){(void)library();Registration::get().check();Defaults::load(s);StyleFile::scan(s);
 // The opening style comes as it was saved, rhythm and guitar.
 if(const int id=s.style;s.hasSaved(id)||StyleSound::file(s,id).existsAsFile()){if(s.hasSaved(id))s.choose(id);SoundFile::apply(s,StyleSound::stored(s,id));}
 s.start=SoundFile::whole(s);startTimer(250);
}
// A number for the whole state as the DAW gets it, a different one for every other state.
uint64_t Live::statePrint(){
 MemoryBlock data;getStateInformation(data);uint64_t h=0x2545f4914f6cdd1dull^data.getSize();
 for(size_t i=0;i<data.getSize();i+=8){uint64_t v=0;std::memcpy(&v,static_cast<const char*>(data.getData())+i,std::min<size_t>(8,data.getSize()-i));h=(h^v)*0x9e3779b97f4a7c15ull;h^=h>>29;}
 return h;
}
void Live::changed(){
 // Before the first look at a project nobody knows whether it is another one, so the DAW is told.
 const int now=loads;const auto print=statePrint();const bool same=seen==now&&told==print;told=print;seen=now;
 if(!same)updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true).withProgramChanged(true));
}
void Live::followHost(){
 if(pressed.exchange(false)){changed();return;}
 if(const int now=loads;seen!=now){told=statePrint();seen=now;}
}
void Live::resetLive(){
 synth.reset();solo.reset();third.reset();restLines();
 keys={};display=-1;bass=-1;cursor=-1;cursorBar=0;lastSlot=-1;lastPart=-1;running=false;window=0;
 fills=sustain=0;pedal=0;queuedFill=false;fillRunning=false;filling=false;playing=false;following=false;pending=-1;part=s.part;activePart=part;
 phase=0;next=0;hits=0;tones=0;volume=0;
 for(auto& x:rr)x=0;
 for(auto& x:lp)x=0;for(auto& x:hp)x=0;
}
void Live::prepareToPlay(double rate,int){sr=rate;demoAt=0;demoGain=1;resting=false;synth.allocate(rate);solo.allocate(rate);third.allocate(rate);resetLive();reverb.prepare(rate,s.reverb);delay.prepare(rate);wah.prepare(rate);cab.prepare(rate);phaser.prepare(rate);chorus.prepare(rate);wasHost=false;}
void Live::remote(int note,bool on,int chan){
 int pc=note%12,offset=(layout==1?note>=base+12:note<base)?7:0;
 uint32_t flag=1u<<((offset?16:0)+chan-1);
 if(pc==6){if(on){queuedFill=true;fills|=flag;}else fills&=~flag;return;}
 if(pc==8){if(on)sustain|=flag;else sustain&=~flag;return;}
 if(!on)return;
 // A key pressed by hand changes the project. While the song plays its keys do that all the
 // time, and they will again, so then it is no change to save.
 auto byHand=[this]{auto* h=getPlayHead();const auto info=h?h->getPosition():Optional<AudioPlayHead::PositionInfo>();if(!info||!info->getIsPlaying())pressed=true;};
 if(byKey[pc]>=0){pending=offset+byKey[pc];s.part=pending;byHand();}
 else if(pc==10){s.latch=1-int(s.latch);byHand();}
 else if(pc==1||pc==3)audition=pc==1?6:5;
}
void Live::strike(int k,int i,uint32_t at,Cell& c){
 if(!c[Velocity]||keys.memory.root<0)return;
 if(c[Chance]<100&&int(scramble(at*7u+uint32_t(k)+0x51f1u)%100u)>=c[Chance])return;
 auto chord=keys.memory;if(!s.slash)chord.bass=-1;
 // Many notes at once turn to noise in the metal amplifier.
 if(s.cab.power()){chord.power=true;chord.bass=-1;}
 synth.touch=s.touch?keys.touch():1.;
 lastSlot=keys.memory.slot();lastPart=part;++hits;
 int amount=c[Robin];rr[k]=(rr[k]+amount)%200;
 synth.share(solo,chord);
 synth.most=s.limitOn?s.limit/127.:1.;
 synth.strike(chord,k,meter.strong(i%meter.steps())?0:1,at,c,amount>0&&rr[k]>=100,s,-1,-1,false,k<strums?s.forStyle(s.style,part)[0].strength[k]:nullptr);
 synth.most=1;
}
void Live::pluck(const RollNote& t,int i,uint32_t at,double seconds,unsigned& taken){
 // Without a chord yet, a note that is only listened to sounds as it is written.
 auto chord=keys.memory;if(chord.root<0)chord={0,0};if(!s.slash)chord.bass=-1;
 for(auto* g:{&solo,&third}){g->touch=s.touch&&running?keys.touch():1.;g->most=s.limitOn?s.limit/127.:1.;g->follow(synth);}
 solo.share(synth,chord);third.share(solo,chord);
 if(solo.pluck(chord,t.pitch,t.velocity,seconds,at,i/2%2!=0,s,taken,&third)>=0)++tones;
 solo.most=third.most=1;
}
void Live::nextStep(int i,double cellsPerSecond){
 if(pending>=0){part=pending;pending=-1;activePart=part;}
 const int inBar=i%meter.steps();
 if(inBar==0)fillRunning=false;
 if(fills||queuedFill||fillButton)fillRunning=true;queuedFill=false;
 filling=fillRunning;
 auto& pattern=s.forStyle(s.style,part)[fillRunning?1:0];
 const int bar=(i/meter.steps())%bars(pattern);
 cursor=inBar;cursorBar=bar;
 if(!running||keys.memory.root<0)return;
 followLines(cellsPerSecond);
 for(int k=0;k<7;k++)strike(k,i,moment(i),pattern.grid[k][spot(bar,inBar)]);
 // The notes of the picking roll that start here, the lowest first.
 RollNote now[12];int count=0;const uint32_t cell=uint32_t(spot(bar,inBar));
 for(auto& x:pattern.tones)if(const uint32_t v=x.load(std::memory_order_relaxed);v&&(v&255)==cell&&count<12)now[count++]=RollNote::unpack(v);
 std::sort(now,now+count,[](const RollNote& a,const RollNote& b){return a.pitch<b.pitch;});
 // A note lasts to the place where the grid has its end, with the swing and the timing there.
 unsigned taken=0;for(int n=0;n<count;n++)pluck(now[n],i,moment(i),std::max(.01,(due(i+now[n].length,cellsPerSecond)-due(i,cellsPerSecond))/cellsPerSecond),taken);
}
void Live::followLines(double cellsPerSecond){
 // Without a running pattern the lines stay where they were, so the strings
 // can ring out without a jump.
 const int i=next-1;if(!running||keys.memory.root<0||i<0)return;
 const auto& pat=s.forStyle(s.style,part)[fillRunning?1:0];
 const int size=meter.steps(),bar=(i/size)%bars(pat);
 // The lines swing along with the hits drawn above them.
 const double from=due(i,cellsPerSecond),to=due(i+1,cellsPerSecond);
 const double at=i%size+std::clamp((phase-from)/std::max(.05,to-from),0.,1.);
 synth.line=.01*pat.follow(BendLine,bar,at,size);lineVolume=.01*pat.follow(VolumeLine,bar,at,size);
}
// Without a registration the sound rests for a moment after a while of playing. That is counted in
// samples, so that a bounce has the rests as well, and only while something sounds. The music
// goes on underneath, so nothing is out of step afterwards.
void Live::demo(AudioBuffer<float>& b){
 const bool trial=!Registration::get().registered();if(!trial){demoAt=0;resting=false;if(demoGain>=1)return;}
 const int channels=std::min(2,b.getNumChannels()),n=b.getNumSamples();
 const int64_t plays=int64_t(Registration::demoPlays*sr),all=plays+int64_t(Registration::demoRests*sr);const double step=1/(.03*sr);
 bool sounds=false;for(int k=0;k<channels;k++)sounds=sounds||b.getMagnitude(k,0,n)>1.e-4f;
 for(int j=0;j<n;j++){
  if(trial&&(sounds||demoAt>=plays)&&++demoAt>=all)demoAt=0;
  demoGain=std::clamp(demoGain+(demoAt<plays?step:-step),0.,1.);
  for(int k=0;k<channels;k++)b.getWritePointer(k)[j]*=float(demoGain);
 }
 resting=demoAt>=plays;
}
void Live::processBlock(AudioBuffer<float>& b,MidiBuffer& midi){
 ScopedNoDenormals clean;b.clear();
 bool hostNow=false,position=false;double bpm=s.bpm,ppq=0;
 // Without sync the pattern keeps its own tempo and starts with the first chord,
 // whatever the DAW does.
 bool known=false,turned=false;const Meter now=s.meter(s.style);
 if(auto* h=s.sync?getPlayHead():nullptr)if(auto info=h->getPosition()){
  hostNow=info->getIsPlaying();
  if(auto t=info->getBpm();t&&std::isfinite(*t)&&*t>0){bpm=*t;known=true;}
  if(hostNow)if(auto q=info->getPpqPosition();q&&std::isfinite(*q)&&std::abs(*q)<1.e12){position=true;ppq=*q;}
  // Bars start where the song starts them, also after a change of the time
  // signature on the way, if the song and the style have the same one.
  double from=0;
  if(position)if(auto sign=info->getTimeSignature();sign&&Meter{sign->numerator,sign->denominator}==now)
   if(auto start=info->getPpqPositionOfLastBarStart();start&&std::isfinite(*start)&&std::abs(*start)<1.e12){
    const double bar=now.quarters();from=*start-bar*std::floor(*start/bar);if(from<1.e-3||bar-from<1.e-3)from=0;
   }
  if(position&&std::abs(from-upbeat)>1.e-3){upbeat=from;turned=true;}
 }
 // A new time signature keeps the bar and the place in it, as far as it has one.
 if(!(now==meter)){
  const int old=meter.steps(),size=now.steps();
  if(next>0||phase>0){
   const int bar=std::min(mostBars-1,int(phase/old));phase=bar*size+std::fmod(phase-bar*old,double(size));
   next=int(std::ceil(phase-1.e-9));
  }
  meter=now;turned=true;
 }
 synced=known;
 bpm=std::clamp(bpm,20.,350.);tempo=int(std::round(bpm));host=hostNow;
 double speed=s.speed==0?.5:s.speed==1?1.:2.,beatInc=bpm/(60*sr),inc=beatInc*perBeat*speed;
 // Tempo ramps move the position a few samples away from the estimate. Those
 // are followed below. Only a real relocation resets keys and voices.
 // With Latch off the chord starts and stops the pattern, and the song only
 // sets the tempo.
 const bool follow=hostNow&&s.latch;
 bool jump=follow&&wasHost&&position&&std::abs(expected-ppq)>std::max(.02,2*beatInc);
 // Stop / Reset also ends the echoes and the reverb. When the song stops or
 // jumps they ring on.
 bool hush=panic.exchange(false);
 // These two run sample by sample ahead of the tone controls, so they end at once.
 auto quiet=[&]{hush=true;wah.silence();cab.silence();};
 if(hush)quiet();
 if(hush||base!=s.base||layout!=s.layout||jump||wasHost!=hostNow){keyboard.reset();resetLive();base=s.base;layout=s.layout;}
 if(follow&&position){
  double now=(ppq-upbeat)*perBeat*speed;
  if(std::abs(now-std::round(now))<1.e-7)now=std::round(now);
  const int size=round();
  if(!following||jump||turned||speed!=lastSpeed||phase==0){
   cycle=int64_t(std::floor(now/size));phase=now-double(cycle)*size;
   next=std::max(0,int(std::floor(phase))-3);
   while(next<size&&due(next,inc*sr)<phase-1.6*inc)++next;
  }else{
   // Follow the song position through tempo ramps instead of drifting away.
   const double error=now-(double(cycle)*size+phase);
   if(std::abs(error)<.5)phase+=error;
  }
 }
 expected=ppq+b.getNumSamples()*beatInc;lastSpeed=speed;wasHost=hostNow;following=follow&&position;
 int selected=s.guitar;
 auto ready=[&]{for(auto* g:{&synth,&solo,&third})g->prepare(selected,s.patches[selected],sr);};
 ready();activeGuitar=selected;
 if(int cmd=handPreview.exchange(-1);cmd>=0&&(cmd>>1)==selected){
  if(!running)restLines();
  Cell c;c.reset(4,108);synth.touch=1;
  synth.strike({0,0},4,0,scramble(++clicks),c,1,s,6,-1,(cmd&1)!=0);
 }
 if(int cmd=contactPreview.exchange(-1);cmd>=0&&(cmd>>8)==selected){
  const int slot=cmd&7,course=(cmd>>3)&7,up=(cmd>>6)&1;bool only=(cmd&128)!=0;
  if(!running)restLines();
  Cell cell;cell.reset(up,106);synth.touch=1;
  if(only)synth.previewContact(s,course,slot,up!=0);
  else synth.strike({0,0},up,0,scramble(++clicks),cell,1,s,course,slot);
 }
 if(int course=preview.exchange(-1);course>=0){
  if(!running)restLines();
  Cell a;a.reset(0,106);synth.touch=1;synth.strike({0,0},0,0,scramble(++clicks),a,1,s,course);
 }
 if(const int x=tonePreview.exchange(-1);x>=0){
  if(!running)restLines();
  unsigned taken=0;pluck({0,x%128,std::clamp(x/128,1,127),8},0,scramble(++clicks),.5,taken);
 }
 if(int q=request.exchange(-1);q>=0){pending=q;s.part=q;}
 if(b.getNumSamples()>0)keyboard.processNextMidiBuffer(midi,0,b.getNumSamples(),true);
 auto it=midi.cbegin();auto end=midi.cend();const int channels=b.getNumChannels();
 const double target=.008*s.vol*std::pow(10.,.05*s.level),lf=1.-std::exp(-1665/sr),hf=1.-std::exp(-16336/sr);
 const double body=std::pow(10.,(s.knob[5]-50)*.0075)-1,air=std::pow(10.,(s.knob[6]-50)*.008)-1;
 for(int j=0;j<b.getNumSamples();j++){
  bool started=false;
  auto stop=[&]{const double at=phase;const int grid=next;resetLive();ready();if(hostNow&&s.latch){phase=at;next=grid;}started=false;};
  while(it!=end&&(*it).samplePosition<=j){
   auto meta=*it;++it;if(meta.numBytes<2||meta.numBytes>3)continue;
   auto msg=meta.getMessage();
   if(msg.isAllNotesOff()||msg.isAllSoundOff()){stop();if(msg.isAllSoundOff())quiet();continue;}
   if(msg.isController()){
    const uint16_t bit=uint16_t(1u<<(msg.getChannel()-1));
    if(msg.isSustainPedalOn())pedal|=bit;
    else if(msg.isSustainPedalOff())pedal&=uint16_t(~bit);
    else if(msg.isControllerOfType(1))synth.wheel=msg.getControllerValue()/127.;
    else if(msg.isResetAllControllers()){pedal&=uint16_t(~bit);synth.wheel=synth.bend=synth.vibrato=0;}
    continue;
   }
   if(msg.isPitchWheel()){synth.bend=2*std::clamp((msg.getPitchWheelValue()-8192)/8191.,-1.,1.);continue;}
   if(msg.isChannelPressure()){synth.vibrato=msg.getChannelPressureValue()/127.;continue;}
   if(!msg.isNoteOnOrOff())continue;
   int n=msg.getNoteNumber();bool on=msg.isNoteOn();
   // The key below the first Part is Stop / Reset.
   if(layout&&n==base-1){if(on){stop();quiet();}continue;}
   if(n>=base+(layout==1?24:12)){keys.key(n,on,msg.getChannel(),msg.getVelocity());if(on)started=true;}
   else if(n>=base-(layout?0:12))remote(n,on,msg.getChannel());
  }
  if(started){
   if(!running&&!(hostNow&&s.latch)){
    phase=0;next=0;++cycle;window=int(.018*sr);
    // In a song every place keeps its own small variations, so it always
    // sounds the same. Chords on the grid are complete and need no waiting.
    if(position){
     const double here=ppq+j*beatInc,grid=24*here;cycle=int64_t(std::llround(here*perBeat*speed));
     if(std::abs(grid-std::round(grid))<.0005*sr*24*beatInc)window=0;
    }
   }
   keys.commit();running=true;display=keys.memory.code();bass=s.slash?keys.memory.bass:-1;
   if(keys.down>=3)window=0;
  }
  if(!keys.down&&!s.latch&&!sustain&&!pedal){
   // However short the tap, the first stroke of a pattern is played.
   window=0;
   if(running&&next>0){
    running=false;synth.letRing();solo.letRing();third.letRing();
    // Back to the start.
    phase=0;next=0;cursor=0;cursorBar=0;fillRunning=false;filling=false;
   }
  }
  if(!running&&pending>=0){part=pending;activePart=part;pending=-1;}
  if(int k=audition.load()>=0?audition.exchange(-1):-1;k>=0&&keys.memory.root>=0){if(!running)restLines();Cell a;a.reset(k,105);strike(k,0,scramble(++clicks),a);}
  // In a song only the first stroke waits for the other fingers.
  if(window>0){--window;if(hostNow)phase+=inc;}
  else if(running||(hostNow&&s.latch)){
   const int size=round();
   if(next<size){
    const double when=due(next,inc*sr);
    if(phase>=when-.5*inc){const int now=next++;nextStep(now,inc*sr);}
   }
   phase+=inc;if(phase>=size-.5*inc&&next>=size){phase-=size;next-=size;++cycle;}
  }
  if(--lineClock<=0){lineClock=32;followLines(inc*sr);}
  auto z=synth.tick(cab.share());bool more[2];
  for(int k=0;k<2;k++){auto& g=k?third:solo;more[k]=g.sounding();if(more[k]){g.follow(synth);const auto w=g.tick(cab.share());z.l+=w.l;z.r+=w.r;}}
  double a[2]={z.l,z.r};
  volume+=(target*lineVolume-volume)*std::min(1.,180./sr);
  if(channels==1)a[0]=a[1]=(a[0]+a[1])*.5;
  wah.tick(a,s.mod);cab.tick(a,s.cab);
  // The wavetable layer stays clean: it joins the strings behind wah and cabinet.
  if(synth.wave.busy()){auto w=synth.layer();if(channels==1)w.l=w.r=.5*(w.l+w.r);a[0]+=w.l;a[1]+=w.r;}
  for(int k=0;k<2;k++)if(auto& g=k?third:solo;more[k]&&g.wave.busy()){auto w=g.layer();if(channels==1)w.l=w.r=.5*(w.l+w.r);a[0]+=w.l;a[1]+=w.r;}
  if(synth.isolated.level!=0){double dry=synth.isolated.tick();a[0]+=dry;a[1]+=dry;}
  for(int k=0;k<channels;k++){
   lp[k]+=lf*(a[k]-lp[k]);hp[k]+=hf*(a[k]-hp[k]);
   b.setSample(k,j,float((a[k]+lp[k]*body+(a[k]-hp[k])*air)*volume));
  }
 }
 // The other effects come after the volume, so their tails stay when a drawn
 // line dips. Each goes through the ones after it.
 if(hush){phaser.silence();chorus.silence();delay.silence();reverb.silence();}
 auto effects=[&](float* left,float* right,int n){
  phaser.process(left,right,n,s.mod);chorus.process(left,right,n,s.mod);delay.process(left,right,n,s.delay,bpm);reverb.process(left,right,n,s.reverb);
 };
 if(channels>1)effects(b.getWritePointer(0),b.getWritePointer(1),b.getNumSamples());
 else if(channels==1)for(int at=0;at<b.getNumSamples();){
  float other[256];auto* one=b.getWritePointer(0,at);const int n=std::min(256,b.getNumSamples()-at);
  std::copy(one,one+n,other);effects(one,other,n);
  for(int i=0;i<n;i++)one[i]=.5f*(one[i]+other[i]);
  at+=n;
 }
 demo(b);
 float loud[2]{};
 for(int k=0;k<channels;k++){
  auto* x=b.getWritePointer(k);
  for(int j=0;j<b.getNumSamples();j++){x[j]*=boost;loud[k]=std::max(loud[k],std::abs(x[j]));x[j]=soften(x[j]);}
 }
 if(channels==1)loud[1]=loud[0];
 for(int k=0;k<2;k++)if(loud[k]>peak[k])peak[k]=loud[k];
 playing=running||(hostNow&&s.latch);
 midi.clear();
}
// State 18 adds the strengths of the strings and the picking roll to the patterns. In the older kinds the style
// in use and every one with a pattern of its own have all strings alike, and the others
// are as they come, so those kinds are still written where that is true and no pattern
// has notes in its picking roll.
// State 17 adds the guitars of styles other than the one in use, as far as they were
// changed or belong to an own style that is kept, and is only written with one.
// State 16 adds the velocity limiter and the own styles in use, at the end.
// State 15 extends the hit and pick records for hand percussion. State 14 adds the time signatures that differ from
// the ones of the styles, and is only written when it is needed. Settings with, since 0.9, the tempo sync and the key layout
// and, since version 10, the effects. Then instrument patches, since
// version 11 with the octaves of the strings and the wavetable layer, then only those
// patterns that differ from the factory ones, each with all its audible hits and, since 0.8,
// the lines that were drawn. The factory set
// in the header names the built-in patterns the rest refers to. If a released
// Styles.h changes, add a set in Parts.h and keep the previous table, or the previous text
// in formerTexts for single Parts, or saved projects change their groove.
static constexpr int strengthState=0x46534c42,guitarState=0x46534c41,ownState=0x46534c40,handState=0x46534c3f,meterMagic=0x46534c3e,catalogMagic=0x46534c3d,stateMagic=0x46534c3c,layerMagic=0x46534c3b,tenthMagic=0x46534c3a,ninthMagic=0x46534c39,eighthMagic=0x46534c38,seventhMagic=0x46534c37,sixthMagic=0x46534c36;
static void writePattern(OutputStream& os,const Pattern& pat,bool picks=true,bool wide=false,bool hands=false,bool strengths=false){
 const int cells=wide?cellCount:cycleSteps,points=wide?pointCount:cyclePoints;
 const int lanes=hands?int(laneCount):picks?int(Impact):int(PickAmount);
 int hitCount=0;
 for(auto& row:pat.grid)for(int i=0;i<cells;i++)hitCount+=row[i][Velocity]>0;
 os.writeByte(char(pat.length.load()));
 os.writeShort(short(hitCount));
 for(int k=0;k<7&&hitCount;k++)for(int i=0;i<cells&&hitCount;i++){
  auto& c=pat.grid[k][i];if(!c[Velocity])continue;
  os.writeShort(short(k*cells+i));
  for(int j=0;j<lanes;j++)os.writeShort(c.val[j].load());
  --hitCount;
 }
 // A hit erased by the editor during the loop leaves an empty record.
 while(hitCount-->0)for(int j=0;j<=lanes;j++)os.writeShort(0);
 int drawn=0;for(int n=0;n<lineCount;n++)if(!pat.flat(n))drawn|=1<<n;
 os.writeByte(char(drawn));if(wide)os.writeByte(char(pat.feel.load()));
 for(int n=0;n<lineCount;n++)if(drawn&(1<<n))for(int i=0;i<points;i++)os.writeShort(pat.line[n][i].load());
 if(!strengths)return;
 // The strokes that have strengths, one bit for each, and then those.
 int uneven=0;for(int k=0;k<strums;k++)if(!pat.isEven(k))uneven|=1<<k;
 os.writeByte(char(uneven));
 for(int k=0;k<strums;k++)if(uneven&(1<<k))for(auto& x:pat.strength[k])os.writeByte(char(x.load()));
 const auto notes=pat.score();os.writeShort(short(notes.size()));for(unsigned x:notes)os.writeInt(int(x));
}
// Steps over a pattern and says whether it can be read.
static bool checkPattern(MemoryInputStream& in,bool fill,bool lines,bool picks,bool wide=false,bool hands=false,bool strengths=false){
 if(in.getNumBytesRemaining()<3)return false;
 const int length=in.readByte(),count=in.readShort();
 if((length!=1&&length!=2&&length!=4&&(length!=mostBars||!wide))||(fill&&length>1)||count<0||count>7*(wide?cellCount:cycleSteps))return false;
 const int64 bytes=int64(count)*2*((hands?int(laneCount):picks?int(Impact):int(PickAmount))+1);
 if(in.getNumBytesRemaining()<bytes)return false;
 in.setPosition(in.getPosition()+bytes);
 if(lines){
  if(in.getNumBytesRemaining()<1)return false;
  const int drawn=in.readByte();if(drawn<0||drawn>=1<<lineCount)return false;
  if(wide&&(in.getNumBytesRemaining()<1||!validFeel(uint8_t(in.readByte()))))return false;
  const int64 more=int64(std::popcount(unsigned(drawn)))*2*(wide?pointCount:cyclePoints);
  if(in.getNumBytesRemaining()<more)return false;
  in.setPosition(in.getPosition()+more);
 }
 if(strengths){
  if(in.getNumBytesRemaining()<1)return false;
  const int uneven=in.readByte();if(uneven<0||uneven>=1<<strums)return false;
  const int64 more=int64(std::popcount(unsigned(uneven)))*places;if(in.getNumBytesRemaining()<more)return false;
  in.setPosition(in.getPosition()+more);
  if(in.getNumBytesRemaining()<2)return false;
  const int notes=in.readShort();if(notes<0||notes>Pattern::mostTones||in.getNumBytesRemaining()<4*notes)return false;
  in.setPosition(in.getPosition()+4*notes);
 }
 return true;
}
static void readPattern(MemoryInputStream& in,Pattern& pat,bool lines,bool picks,bool wide=false,bool hands=false,bool strengths=false){
 const int cells=wide?cellCount:cycleSteps,points=wide?pointCount:cyclePoints;
 const int length=in.readByte(),count=in.readShort();
 for(auto& row:pat.grid)for(auto& c:row)c.val[Velocity]=0;
 for(int n=0;n<count;n++){
  const int at=in.readShort();int x[laneCount]{};x[PickAmount]=100;x[Impact]=100;for(int j=0;j<(hands?int(laneCount):picks?int(Impact):int(PickAmount));j++)x[j]=in.readShort();
  if(at<0||at>=7*cells||x[Velocity]<=0)continue;
  const int k=at/cells;auto& c=pat.grid[k][at%cells];
  for(int j=0;j<laneCount;j++)c.val[j]=int16_t(std::clamp(x[j],0,laneMax(k,j)));
 }
 pat.length=length;
 const int drawn=lines?in.readByte():0;
 pat.feel=wide?int(uint8_t(in.readByte())):0;
 for(int n=0;n<lineCount;n++){pat.flatten(n);if(drawn&(1<<n))for(int i=0;i<points;i++)pat.line[n][i]=int16_t(std::clamp(int(in.readShort()),lineMin[n],lineMax[n]));}
 pat.even();const int uneven=strengths?in.readByte():0;
 for(int k=0;k<strums;k++)if(uneven&(1<<k))for(auto& x:pat.strength[k])x=int16_t(std::clamp(int(in.readByte()),0,evenly));
 pat.clearTones();for(int n=strengths?in.readShort():0;n>0;n--)pat.add(RollNote::unpack(uint32_t(in.readInt())));
}
MemoryBlock PartFile::encode(const Settings& s,int style,int part){
 const auto& pair=s.forStyle(style,part);const bool strengths=!pair[0].isEven()||pair[0].hasTones()||pair[1].hasTones(),hands=strengths||pair[0].hasHand()||pair[1].hasHand();const bool wide=hands||pair[0].wide()||pair[1].wide();
 MemoryBlock data;{MemoryOutputStream out(data,false);out.writeInt(strengths?strengthMagic:hands?handMagic:wide?wideMagic:magic);for(auto& pat:pair)writePattern(out,pat,true,wide,hands,strengths);}
 return data;
}
bool PartFile::apply(Settings& s,int style,int part,const MemoryBlock& data){
 if(data.getSize()<8||data.getSize()>size_t(most))return false;
 MemoryInputStream in(data,false);const int kind=in.readInt();const bool strengths=kind==strengthMagic,hands=strengths||kind==handMagic,wide=hands||kind==wideMagic,picks=wide||kind==magic;if(!picks&&kind!=oldMagic)return false;
 const auto start=in.getPosition();
 if(!checkPattern(in,false,true,picks,wide,hands,strengths)||!checkPattern(in,true,true,picks,wide,hands,strengths)||in.getNumBytesRemaining()!=0)return false;
 s.ensure(style);in.setPosition(start);for(auto& pat:s.forStyle(style,part)){readPattern(in,pat,true,picks,wide,hands,strengths);pat.fit(s.meter(style));}
 return true;
}
MemoryBlock StyleFile::encode(const Settings& s,int id,const Settings::Own& o){
 const Meter m=s.meter(id);MemoryBlock data;bool strengths=false;for(int p=0;p<7;p++)for(const auto& pat:s.forStyle(id,p))if(!pat.isEven()||pat.hasTones())strengths=true;
 {
  MemoryOutputStream out(data,false);const bool preset=o.number>=0;strengths=strengths||preset;
  out.writeInt(preset?presetMagic:strengths?strengthMagic:magic);out.writeString(o.name);if(preset)writeNumber(out,o.number);out.writeShort(short(o.bpm));out.writeByte(char(o.swing));out.writeByte(char(o.sixteenths));
  out.writeByte(char(m.top));out.writeByte(char(m.bottom));
  for(int p=0;p<7;p++)for(const auto& pat:s.forStyle(id,p))writePattern(out,pat,true,true,true,strengths);
 }
 return data;
}
bool StyleFile::read(const MemoryBlock& data,Settings::Own& o,Meter& m,Settings::Extra* to){
 if(data.getSize()<16||data.getSize()>size_t(most))return false;
 MemoryInputStream in(data,false);const int kind=in.readInt();const bool strengths=kind!=magic;if(strengths&&kind!=presetMagic&&kind!=strengthMagic)return false;
 Settings::Own got;got.used=true;got.name=in.readString();if(got.name.isEmpty()||got.name!=tidy(got.name)||in.getNumBytesRemaining()<7)return false;
 if(kind==presetMagic&&((got.number=readNumber(in))<0||got.number>=Library::capacity))return false;
 got.bpm=in.readShort();got.swing=in.readByte();got.sixteenths=in.readByte();Meter time;time.top=in.readByte();time.bottom=in.readByte();
 if(got.bpm<40||got.bpm>240||got.swing<0||got.swing>100||got.sixteenths<0||got.sixteenths>1||!time.valid())return false;
 const auto start=in.getPosition();
 for(int p=0;p<7;p++)for(int f=0;f<2;f++)if(!checkPattern(in,f!=0,true,true,true,true,strengths))return false;
 if(in.getNumBytesRemaining())return false;
 if(to){in.setPosition(start);for(auto& pair:to->part)for(auto& pat:pair){readPattern(in,pat,true,true,true,true,strengths);pat.fit(time);}}
 got.filed=o.filed;o=got;m=time;return true;
}
MemoryBlock StyleFile::rename(const MemoryBlock& data,const Settings::Own& o,const String& name){
 MemoryBlock renamed;int kind=0;data.copyTo(&kind,0,4);
 {MemoryOutputStream out(renamed,false);out.writeInt(kind==magic?magic:strengthMagic);out.writeString(name);const size_t rest=4+o.name.getNumBytesAsUTF8()+1+(o.number>=0?numberBytes(o.number):0);out.write(static_cast<const char*>(data.getData())+rest,data.getSize()-rest);}
 return renamed;
}
File StyleFile::partner(const File& style){
 const File beside=style.withFileExtension("fpluck"),in=style.getParentDirectory();if(beside.existsAsFile())return beside;
 // "Styles/Blues/X.fstyle" has it in "Style sounds/Blues", and one from the user's folder under "User".
 const File own=in.getSiblingFile("Style sounds").getChildFile("User").getChildFile(beside.getFileName());
 return in.getFileName()=="User styles"?own:in.getParentDirectory().getSiblingFile("Style sounds").getChildFile(in.getFileName()).getChildFile(beside.getFileName());
}
void Settings::fillOwn(int id,Extra& to)const{
 Own o;Meter m;Saved x;const auto data=isOwn(id)?stored(id):findSaved(id,x)?x.data:MemoryBlock();
 if(!StyleFile::read(data,o,m,&to))to.reset(id);
}
void Settings::freshen(int id){
 Saved x;if(isOwn(id)||!findSaved(id,x))return;ensure(id);if(!untouched(id))return;
 auto page=std::make_unique<Extra>(id);fillOwn(id,*page);setMeter(id,x.time);
 for(int p=0;p<7;p++)for(int f=0;f<2;f++)forStyle(id,p)[f].copy(page->part[p][f]);
 const ScopedLock hold(ownLock);laid[id]=x.data;
}
bool Settings::sameAs(int id,const MemoryBlock& data)const{
 Own o;Meter m;auto page=std::make_unique<Extra>(id);
 if(!StyleFile::read(data,o,m,page.get())||!(meter(id)==m))return false;
 for(int p=0;p<7;p++)for(int f=0;f<2;f++)if(!forStyle(id,p)[f].sameHits(page->part[p][f]))return false;
 return true;
}
int StyleFile::named(const Settings& s,const String& name){
 const ScopedLock hold(s.ownLock);
 for(int i=0;i<Library::ownMost;i++)if(s.owned[i].used&&s.owned[i].name.equalsIgnoreCase(name))return Library::ownFirst+i;
 return -1;
}
int StyleFile::vacant(Settings& s){
 const ScopedLock hold(s.ownLock);
 // The one being played may still be read by the audio, even if it is given up.
 for(int i=0;i<Library::ownMost;i++)if(!s.owned[i].used&&s.style!=Library::ownFirst+i){s.guitars.erase(Library::ownFirst+i);return Library::ownFirst+i;}
 return -1;
}
String StyleFile::unused(const Settings& s,const String& name){
 String n=name;for(int i=2;named(s,n)>=0||file(n).existsAsFile();i++)n=name.substring(0,36).trim()+" "+String(i);
 return n;
}
void StyleFile::put(Settings& s,int id,const Settings::Own& o,const Meter& m,const MemoryBlock& data){
 const int i=id-Library::ownFirst;
 {const ScopedLock hold(s.ownLock);s.owned[i]=o;s.owned[i].used=true;s.ownData[i]=data;}
 if(auto* e=s.extras[id-styleCount].load())s.fillOwn(id,*e);
 s.setMeter(id,m);
}
// Whether the Parts in use differ from the stored ones.
static bool edited(const Settings& s,int id){return s.extras[id-styleCount].load()&&StyleFile::encode(s,id,s.own(id))!=s.stored(id);}
void StyleFile::scan(Settings& s){
 auto files=folder().findChildFiles(File::findFiles,false,"*.fstyle");files.sort();
 std::vector<int> seen;
 for(const auto& f:files){
  MemoryBlock data;Settings::Own o;Meter m;
  if(f.getSize()>most||!f.loadFileAsData(data)||!read(data,o,m))continue;
  // A file that was renamed gives its new name to the style.
  if(const String name=f.getFileNameWithoutExtension();name!=o.name||o.number>=0){
   if(name!=tidy(name))continue;
   data=rename(data,o,name);if(!read(data,o,m))continue;
  }
  o.filed=true;int id=named(s,o.name);
  if(id>=0){
   // Another window may have saved it. What was changed here stays as it is.
   // The one in use waits until it is chosen again, when its guitar comes along.
   if(!s.own(id).filed||s.stored(id)==data||id==s.style||s.hasGuitar(id)||edited(s,id)){seen.push_back(id);continue;}
  }else id=vacant(s);
  if(id<0)continue;
  put(s,id,o,m,data);seen.push_back(id);
 }
 // Without its file a style that is in use stays in the project.
 for(int id:s.ownList())if(s.own(id).filed&&std::find(seen.begin(),seen.end(),id)==seen.end()){
  const bool keep=s.style==id||edited(s,id);const ScopedLock hold(s.ownLock);auto& o=s.owned[id-Library::ownFirst];o.filed=false;o.used=keep;
 }
 // The built-in styles that were saved over. A file somewhere else is none of them.
 std::map<int,Settings::Saved> found;
 for(const auto& f:folder().getSiblingFile("Styles").findChildFiles(File::findFiles,true,"*.fstyle")){
  MemoryBlock data;Settings::Own o;Meter m;
  if(f.getSize()<=most&&f.loadFileAsData(data)&&read(data,o,m)&&library().has(o.number)&&builtIn(o.number)==f)found[o.number]={o,m,data};
 }
 const ScopedLock hold(s.ownLock);
 // A project that is open keeps what it knows of the style in use, for Reset.
 if(s.laid.count(s.style)||s.older.count(s.style)){if(const auto at=s.saved.find(s.style);at!=s.saved.end())found[s.style]=at->second;else found.erase(s.style);}
 s.saved=std::move(found);
}
void StyleFile::refresh(Settings& s,int id){
 const bool own=Settings::isOwn(id);if(own?!s.own(id).filed:!library().has(id))return;
 const File f=own?file(s.own(id).name):builtIn(id);const bool there=f.existsAsFile();
 MemoryBlock data;Settings::Own o;Meter m;
 const bool good=there&&f.getSize()<=most&&f.loadFileAsData(data)&&read(data,o,m)&&(own?o.number<0&&o.name==s.own(id).name:o.number==id);
 if(own){
  // What was changed here stays, and so does a rhythm whose guitar was changed here.
  if(!good||s.stored(id)==data||s.hasGuitar(id)||edited(s,id))return;
  o.filed=true;put(s,id,o,m,data);return;
 }
 // A file that cannot be read just now changes nothing.
 if(there&&!good)return;
 MemoryBlock before;
 {
  const ScopedLock hold(s.ownLock);if(good)s.saved[id]={o,m,data};else s.saved.erase(id);
  if(const auto at=s.laid.find(id);at!=s.laid.end())before=at->second;
 }
 s.ensure(id);
 if(s.hasGuitar(id)){
  // Its guitar is from before the style was saved, and so is its rhythm.
  if(good&&before.isEmpty()&&s.untouched(id)&&!s.sameAs(id,data)){const ScopedLock hold(s.ownLock);s.older.insert(id);}
  return;
 }
 if(before.isEmpty()||before==data||!s.sameAs(id,before))return;
 // Nothing was changed here since it was brought in. Make room for the new version.
 s.setMeter(id,library()[id].time);for(int p=0;p<7;p++)for(int k=0;k<2;k++)s.forStyle(id,p)[k].restore(id,p,k!=0);
 const ScopedLock hold(s.ownLock);s.laid.erase(id);
}
File StyleFile::builtIn(int id){return folder().getSiblingFile("Styles").getChildFile(Presets::place(id)+".fstyle");}
// Both files of a style. Without a guitar only the first one is written.
static bool writeStyle(const String& name,const MemoryBlock& data,const MemoryBlock& guitar){
 const File sound=StyleFile::sound(name);
 return StyleFile::folder().createDirectory().wasOk()&&StyleFile::file(name).replaceWithData(data.getData(),data.getSize())
  &&(guitar.isEmpty()||(sound.getParentDirectory().createDirectory().wasOk()&&sound.replaceWithData(guitar.getData(),guitar.getSize())));
}
static Settings::Own describe(const Settings& s,int id,const String& name){
 Settings::Own o;o.name=name;o.used=true;o.filed=true;
 if(s.style==id){o.bpm=s.bpm;o.swing=s.knob[2];o.sixteenths=s.swing16;}
 else if(Settings::isOwn(id)){const auto from=s.own(id);o.bpm=from.bpm;o.swing=from.swing;o.sixteenths=from.sixteenths;}
 else{const auto& from=library()[id];o.bpm=from.bpm;o.swing=from.swing;o.sixteenths=from.sixteenths;}
 return o;
}
bool StyleFile::keep(Settings& s){
 const int id=s.style;if(Settings::isOwn(id))return false;
 const auto& e=library()[id];auto o=describe(s,id,tidy(e.name));o.number=id;o.filed=false;const Meter m=s.meter(id);const auto data=encode(s,id,o);const File f=builtIn(id);
 const bool same=s.untouched(id)&&o.bpm==e.bpm&&o.swing==e.swing&&o.sixteenths==e.sixteenths;
 if(!(same?!f.existsAsFile()||f.deleteFile():f.getParentDirectory().createDirectory().wasOk()&&f.replaceWithData(data.getData(),data.getSize())))return false;
 {
  const ScopedLock hold(s.ownLock);s.older.erase(id);
  if(same){s.saved.erase(id);s.laid.erase(id);}else{s.saved[id]={o,m,data};s.laid[id]=data;}
 }
 return StyleSound::keep(s);
}
bool StyleFile::revert(Settings& s){
 const int id=s.style;if(Settings::isOwn(id))return false;
 for(const auto& f:{builtIn(id),StyleSound::file(s,id)})if(f.existsAsFile()&&!f.deleteFile())return false;
 {const ScopedLock hold(s.ownLock);s.saved.erase(id);s.laid.erase(id);s.older.erase(id);}
 s.setMeter(id,library()[id].time);for(int p=0;p<7;p++)for(int f=0;f<2;f++)s.restorePart(id,p,f);
 s.choose(id);SoundFile::apply(s,StyleSound::original(id));StyleSound::forget(s,id);return true;
}
int StyleFile::save(Settings& s,int id){
 if(!Settings::isOwn(id))return -1;
 s.ensure(id);const auto o=describe(s,id,s.own(id).name);const auto data=encode(s,id,o);
 if(!writeStyle(o.name,data,StyleSound::of(s,id)))return -1;
 StyleSound::forget(s,id);
 const ScopedLock hold(s.ownLock);s.owned[id-Library::ownFirst]=o;s.ownData[id-Library::ownFirst]=data;return id;
}
int StyleFile::saveAs(Settings& s,int from,const String& wanted){
 const String name=tidy(wanted);if(name.isEmpty())return -1;
 int to=named(s,name);if(to==from)return save(s,from);
 // A new style that had no file yet gets its name with this.
 if(to<0&&Settings::isOwn(from)&&!s.own(from).filed){
  Settings::Own old=s.own(from);{const ScopedLock hold(s.ownLock);s.owned[from-Library::ownFirst].name=name;}
  if(save(s,from)>=0)return from;
  const ScopedLock hold(s.ownLock);s.owned[from-Library::ownFirst]=old;return -1;
 }
 if(to<0)to=vacant(s);if(to<0)return -1;
 s.ensure(from);const auto o=describe(s,from,name);const auto data=encode(s,from,o);const Meter m=s.meter(from);
 if(!writeStyle(name,data,StyleSound::of(s,from)))return -1;
 put(s,to,o,m,data);StyleSound::forget(s,to);StyleSound::forget(s,from);
 // The changes went to the new one. The style they were made in is as it was saved.
 if(Settings::isOwn(from)){Settings::Own before;Meter time;const auto kept=s.stored(from);before.filed=true;if(s.own(from).filed&&read(kept,before,time))put(s,from,before,time,kept);}
 return to;
}
int StyleFile::bring(Settings& s,const MemoryBlock& from,const MemoryBlock& guitar){
 // A preset file becomes a style of the user like any other.
 Settings::Own o;Meter m;if(!read(from,o,m))return -1;const auto data=o.number<0?from:rename(from,o,o.name);o.number=-1;
 SoundFile::Content c;const bool with=SoundFile::check(guitar,c);
 if(const int same=named(s,o.name);same>=0&&s.stored(same)==data&&(!with||StyleSound::stored(s,same)==guitar))return same;
 const int id=vacant(s);if(id<0)return -1;
 o.filed=false;const String name=unused(s,o.name);put(s,id,o,m,data);
 {const ScopedLock hold(s.ownLock);s.owned[id-Library::ownFirst].name=name;}
 s.ensure(id);o=s.own(id);o.filed=true;const auto own=encode(s,id,o);
 const bool ok=writeStyle(name,own,with?guitar:MemoryBlock());const ScopedLock hold(s.ownLock);
 if(ok){s.owned[id-Library::ownFirst]=o;s.ownData[id-Library::ownFirst]=own;}else s.owned[id-Library::ownFirst].used=false;
 return ok?id:-1;
}
int StyleFile::blank(Settings& s){
 const int now=s.style;const bool again=Settings::isOwn(now)&&s.own(now).used&&!s.own(now).filed&&s.own(now).name.startsWith("New Style");
 // A style that only this project has is not one to empty, though it has no file either.
 int id=again?now:-1;
 // An empty one that was never used will do.
 for(int have:s.ownList())if(id<0&&!s.own(have).filed)if(const auto* e=s.extras[have-styleCount].load();e&&e->empty())id=have;
 const bool known=id>=0;if(!known)id=vacant(s);if(id<0)return -1;
 auto o=describe(s,now,known?s.own(id).name:unused(s,"New Style"));o.filed=false;const Meter m=s.meter(now);
 // Made in a place of its own, so the audio never meets half of it.
 MemoryBlock data;{
  auto none=std::make_unique<Pattern>();none->blank();
  MemoryOutputStream out(data,false);out.writeInt(strengthMagic);out.writeString(o.name);out.writeShort(short(o.bpm));out.writeByte(char(o.swing));out.writeByte(char(o.sixteenths));out.writeByte(char(m.top));out.writeByte(char(m.bottom));
  for(int i=0;i<14;i++){if(i%2)none->even();else none->fall();writePattern(out,*none,true,true,true,true);}
 }
 put(s,id,o,m,data);StyleSound::forget(s,id);return id;
}
File StyleSound::folder(){return StyleFile::folder().getSiblingFile("Style sounds");}
File StyleSound::file(const Settings& s,int id){
 if(Settings::isOwn(id))return StyleFile::sound(s.own(id).name);
 return folder().getChildFile(Presets::place(id)+".fpluck");
}
static bool loadSound(const File& f,MemoryBlock& data,SoundFile::Content& c){
 data.reset();return f.existsAsFile()&&f.getSize()<=SoundFile::bytes&&f.loadFileAsData(data)&&SoundFile::check(data,c);
}
MemoryBlock StyleSound::original(int id){
 if(!library().has(id))return {};
 {MemoryBlock preset;SoundFile::Content c;if(loadSound(Presets::guitar(id),preset,c))return preset;}
 const auto x=styleGuitar(id);auto patch=std::make_unique<Patch>();auto pick=std::make_unique<PickPatch>();patch->reset(x.guitar);
 MemoryBlock data;SoundFile::Content c;if(Defaults::find(x.guitar,data,c))SoundFile::fill(data,c,*patch,*pick);
 SoundFile::Stage stage{};for(int i=0;i<SoundFile::stageCount;i++)stage[size_t(i)]=SoundFile::range(i).usual;
 for(const auto& n:scenes::sets(x.scene))stage[size_t(SoundFile::place(n.unit,n.control))]=n.value;
 const auto trim=styleTrim(id);auto& presence=stage[size_t(SoundFile::place(OnKnobs,KnPresence))];presence=std::clamp(presence+trim.presence,0,100);stage[SoundFile::levelAt]=trim.level;
 return SoundFile::write(x.guitar,*patch,*pick,&stage);
}
MemoryBlock StyleSound::stored(const Settings& s,int id){
 const bool own=Settings::isOwn(id);if(own?!s.own(id).filed:!library().has(id))return {};
 MemoryBlock data;SoundFile::Content c;if(loadSound(file(s,id),data,c))return data;
 return own?MemoryBlock():original(id);
}
MemoryBlock StyleSound::of(const Settings& s,int id){
 if(id==s.style)return SoundFile::whole(s);
 {const ScopedLock hold(s.ownLock);if(const auto at=s.guitars.find(id);at!=s.guitars.end())return at->second;}
 return stored(s,id);
}
int StyleSound::guitar(const Settings& s,int id){
 MemoryBlock data;SoundFile::Content c;const bool own=Settings::isOwn(id);
 if((!own||s.own(id).filed)&&loadSound(file(s,id),data,c))return c.guitar;
 return own?-1:loadSound(Presets::guitar(id),data,c)?c.guitar:styleGuitar(id).guitar;
}
void StyleSound::forget(Settings& s,int id){const ScopedLock hold(s.ownLock);s.guitars.erase(id);}
void StyleSound::leave(Settings& s){
 const int id=s.style;auto now=SoundFile::whole(s);
 // A new instance opens with the user's default guitar. Untouched, that is no change.
 if(now==stored(s,id)||now==s.start){forget(s,id);return;}
 const ScopedLock hold(s.ownLock);s.guitars[id]=std::move(now);
}
void StyleSound::choose(Settings& s,int id){
 leave(s);StyleFile::refresh(s,id);s.choose(id);const bool first=s.start.getSize()>0;MemoryBlock data;
 {const ScopedLock hold(s.ownLock);if(const auto at=s.guitars.find(id);at!=s.guitars.end())data=at->second;}
 if(data.isEmpty())data=stored(s,id);
 // Without a guitar of its own a style plays the one in use.
 SoundFile::apply(s,data);forget(s,id);if(first)s.start.reset();
}
bool StyleSound::keep(Settings& s){
 const int id=s.style;if(Settings::isOwn(id))return false;
 const auto now=SoundFile::whole(s);const File f=file(s,id);
 // The original needs no file.
 const bool ok=now==original(id)?!f.existsAsFile()||f.deleteFile():f.getParentDirectory().createDirectory().wasOk()&&f.replaceWithData(now.getData(),now.getSize());
 if(ok)forget(s,id);return ok;
}
std::vector<std::pair<int,MemoryBlock>> StyleFile::kept(const Settings& s){
 std::vector<std::pair<int,MemoryBlock>> all;
 for(int id=Library::ownFirst;id<Library::idCount;id++){
  const auto o=s.own(id);if(!o.used)continue;
  const auto* e=s.extras[id-styleCount].load();auto data=e?encode(s,id,o):s.stored(id);
  if(id==s.style||(o.filed?data!=s.stored(id):!e||!e->empty()))all.push_back({id,std::move(data)});
 }
 return all;
}
// The own styles as their files have them, and none that has no file.
void StyleFile::rewind(Settings& s){
 {const ScopedLock hold(s.ownLock);s.guitars.clear();s.start.reset();}
 for(int id:s.ownList()){
  auto o=s.own(id);Meter m;const auto data=s.stored(id);
  if(o.filed&&read(data,o,m))put(s,id,o,m,data);
  else{const ScopedLock hold(s.ownLock);s.owned[id-Library::ownFirst].used=false;}
 }
}
// A project brings its own styles along. One with the name of a file plays as the
// project has it, and the file stays as it is until it is saved.
int StyleFile::recall(Settings& s,const MemoryBlock& data){
 Settings::Own o;Meter m;if(!read(data,o,m))return -1;
 if(const int id=named(s,o.name);id>=0){
  s.ensure(id);o.filed=s.own(id).filed;read(data,o,m,s.extras[id-styleCount].load());s.setMeter(id,m);
  const ScopedLock hold(s.ownLock);s.owned[id-Library::ownFirst]=o;return id;
 }
 const int id=vacant(s);if(id<0)return -1;
 o.filed=false;put(s,id,o,m,data);return id;
}
// The note balance, the level of the sound and the release shape of every instrument follow
// at the very end, behind every kind of project, if one of them is not 0. 0.13.0 had the
// balance alone and 0.14.0 the first two. What is missing is 0, as those versions sounded.
static constexpr int balanceMark=0x314c4142,levelMark=0x324c4142,shapesMark=0x334c4142,edgeMark=0x344c4142,shapesSize=6+modelCount;
void Live::getStateInformation(MemoryBlock& dest){
 writeState(dest);bool any=s.balance||s.level,edge=false;
 for(auto& p:s.patches){any=any||p[RingShape];edge=edge||p[Aggression]!=0;}
 if(!any&&!edge)return;
 MemoryOutputStream os(dest,true);os.writeInt(edge?edgeMark:shapesMark);os.writeByte(char(s.balance.load()));os.writeByte(char(s.level.load()));
 for(auto& p:s.patches)os.writeByte(char(p[RingShape]));
 if(edge)for(auto& p:s.patches)os.writeByte(char(p[Aggression]+100));
}
void Live::writeState(MemoryBlock& dest){
 // Read only, so that no style counts as opened for it.
 const Settings& s=this->s;
 dest.setSize(0);MemoryOutputStream os(dest,false);
 const auto& lib=library();
 // Styles after the first 30 have changed since 0.9.6, so they need the new kind.
 const auto own=StyleFile::kept(s);std::map<int,MemoryBlock> guitars;
 {const ScopedLock hold(s.ownLock);guitars=s.guitars;}
 for(auto& [id,data]:own)if(!guitars.count(id))if(auto g=StyleSound::stored(s,id);!g.isEmpty())guitars[id]=std::move(g);
 std::erase_if(guitars,[&](const auto& x){return x.first==s.style||(Settings::isOwn(x.first)&&!s.own(x.first).used);});
 // Which patterns have other hits than they came with, and whether the strengths of the
 // strings are such that an older kind of project would open with others.
 const int current=Settings::isOwn(s.style)?0:s.style.load();auto factory=std::make_unique<Pattern>();
 std::vector<char> changed(size_t(lib.size()*28));bool strengths=false;
 auto place=[](int id,int p,int f){return size_t(id*28+p*2+f);};
 const ScopedLock hold(comparing);compared.resize(changed.size());
 auto compare=[&](int id,int p,int f){
  auto& c=compared[place(id,p,f)];const auto& pat=s.forStyle(id,p)[f];const uint64_t now=pat.print();
  if(!c.known||c.print!=now){factory->restore(id,p,f!=0);c={now,true,pat.sameHits(*factory,false),pat.sameStrengths(*factory)};}
  return c;
 };
 // One that nobody has opened has nothing to say here, nor for the kind of project below.
 auto asItCame=[&](int id){return id<styleCount&&id!=current&&s.patterns.closed(id);};
 for(int id=0;id<lib.size();id++){
  if(asItCame(id)||(id>=styleCount&&!s.extras[id-styleCount].load()))continue;
  bool used=id==current,even=true,falls=true;
  for(int p=0;p<(id<styleCount?14:7);p++)for(int f=0;f<2;f++){
   const auto& pat=s.forStyle(id,p)[f];const auto found=compare(id,p,f);
   if(!found.sameHits){used=true;changed[place(id,p,f)]=1;if(pat.hasTones())strengths=true;}
   if(!f){even=even&&pat.isEven();falls=falls&&found.sameStrengths;}
  }
  if(used?!even:!falls)strengths=true;
 }
 const bool sounds=strengths||!guitars.empty(),mine=sounds||!own.empty()||s.limitOn||s.limit!=Settings::usualLimit;
 bool hands=mine;
 for(auto& p:s.picks)if(p.hasHand()){hands=true;break;}
 if(!hands)for(int id=0;id<lib.size()&&!hands;id++){
  if(asItCame(id)||(id>=styleCount&&!s.extras[id-styleCount].load()))continue;
  for(int part=0;part<(id<styleCount?14:7)&&!hands;part++)
   for(const auto& pat:s.forStyle(id,part))if(pat.hasHand()){hands=true;break;}
 }
 bool wide=hands||s.style>=styleCount;
 for(int id=0;id<lib.size();id++)if(!(s.meter(id)==lib[id].time)||(id>=styleCount&&s.extras[id-styleCount].load()))wide=true;
 if(!wide)for(int id=0;id<styleCount;id++)if(!asItCame(id))for(auto& part:s.patterns[id])for(auto& pat:part)wide=wide||pat.wide();
 bool expanded=wide||s.bpm<60||s.bpm>170;
 bool picks=expanded;
 for(auto& p:s.picks)if(p.custom()){picks=true;break;}
 if(!picks)for(int id=0;id<styleCount;id++)if(!asItCame(id))for(auto& part:s.patterns[id])for(auto& pat:part)for(auto& row:pat.grid)for(auto& c:row)if(c[Velocity]&&c[PickAmount]!=100)picks=true;
 os.writeInt(strengths?strengthState:sounds?guitarState:mine?ownState:hands?handState:wide?meterMagic:expanded?catalogMagic:picks?stateMagic:layerMagic);os.writeInt(currentSet);
 for(auto* x:{&s.guitar,&s.style,&s.base,&s.part,&s.bpm,&s.vol,&s.speed,&s.profile,&s.latch,&s.swing16,&s.touch,&s.slash})os.writeInt(x==&s.style&&Settings::isOwn(*x)?0:x->load());
 for(auto& k:s.knob)os.writeInt(k);
 os.writeInt(s.sync);os.writeInt(s.layout);
 for(auto& v:s.reverb.value)os.writeInt(v);
 for(auto& v:s.delay.value)os.writeInt(v);
 for(auto& v:s.mod.value)os.writeInt(v);
 for(auto& v:s.cab.value)os.writeInt(v);
 os.writeInt(modelCount);os.writeInt(controls);
 for(auto& p:s.patches)for(int i=0;i<controls;i++)os.writeShort(short(p[i]));
 if(wide){
  int count=0;for(int id=0;id<lib.size();id++)count+=!(s.meter(id)==lib[id].time);
  writeNumber(os,count);
  for(int id=0;id<lib.size();id++)if(const Meter m=s.meter(id);!(m==lib[id].time)){writeNumber(os,id);os.writeByte(char(m.top));os.writeByte(char(m.bottom));}
 }
 // A pattern is written with other hits, and in the latest kind also with other strengths.
 auto differs=[&](int id,int p,int f){
  if(changed[place(id,p,f)])return true;if(!strengths)return false;
  return !asItCame(id)&&!compare(id,p,f).sameStrengths;
 };
 for(int style=0;style<30;style++)for(int p=0;p<14;p++)for(int f=0;f<2;f++){
  if(!differs(style,p,f))continue;
  writeNumber(os,style);os.writeByte(char(p));os.writeByte(char(f));writePattern(os,s.patterns[style][p][f],picks,wide,hands,strengths);
 }
 if(expanded)for(int id=styleCount;id<library().size();id++){
  if(!s.extras[id-styleCount].load())continue;
  for(int p=0;p<7;p++)for(int f=0;f<2;f++){
   if(!differs(id,p,f))continue;
   writeNumber(os,id);os.writeByte(char(p));os.writeByte(char(f));writePattern(os,s.forStyle(id,p)[f],true,wide,hands,strengths);
  }
 }
 writeNumber(os,-1);
 if(picks)for(auto& p:s.picks)PickFiles::write(os,p,hands);
 if(!mine)return;
 os.writeByte(char(s.limitOn.load()));os.writeByte(char(s.limit.load()));os.writeByte(char(own.size()));
 for(auto& [id,data]:own){os.writeByte(char(id==s.style));os.writeInt(int(data.getSize()));os.write(data.getData(),data.getSize());}
 if(!sounds)return;
 // A built-in style has its number, an own one none and its name.
 os.writeShort(short(guitars.size()));
 for(auto& [id,data]:guitars){
  if(Settings::isOwn(id)){writeNumber(os,-1);os.writeString(s.nameOf(id));}else writeNumber(os,id);
  os.writeInt(int(data.getSize()));os.write(data.getData(),data.getSize());
 }
}
bool Live::readState(MemoryInputStream& in,int version){
 const bool lines=version>=eighthMagic;const bool strengths=version==strengthState,sounds=strengths||version==guitarState,mine=sounds||version==ownState,hands=mine||version==handState,wide=hands||version==meterMagic,expanded=wide||version==catalogMagic;const bool picks=expanded||version==stateMagic;const int stored=version>=layerMagic?controls:lines?plainControls:oldControls,ints=version>=tenthMagic?22+reverbCount+delayCount+modCount+cabCount:version==ninthMagic?22:20;
 const int header=4+ints*4+2*4;
 if(in.getNumBytesRemaining()<header+2*modelCount*stored+1)return false;
 const int set=in.readInt();if(set<classicSet||set>currentSet)return false;
 // The keys of older projects keep their meaning in a DAW, where recorded clips
 // depend on them. The app has none and always uses the current layout.
 const bool app=wrapperType==wrapperType_Standalone;
 int v[22+reverbCount+delayCount+modCount+cabCount]{};v[20]=1;
 // Projects from before the effects open with them switched off.
 constexpr int delayAt=22+reverbCount,modAt=delayAt+delayCount,cabAt=modAt+modCount;
 for(int i=0;i<reverbCount;i++)v[22+i]=reverbDefault(i);
 for(int i=0;i<delayCount;i++)v[delayAt+i]=delayDefault(i);
 for(int i=0;i<modCount;i++)v[modAt+i]=modDefault(i);
 for(int i=0;i<cabCount;i++)v[cabAt+i]=cabDefault(i);
 for(int i=0;i<ints;i++)v[i]=in.readInt();
 if(in.readInt()!=modelCount||in.readInt()!=stored)return false;
 std::vector<short> patch;patch.reserve(size_t(modelCount*stored));
 for(int i=0;i<modelCount*stored;i++)patch.push_back(in.readShort());
 std::vector<std::pair<int,Meter>> times;
 if(wide){
  if(in.getNumBytesRemaining()<1)return false;
  const int count=readNumber(in);if(count<0||count>Library::capacity||in.getNumBytesRemaining()<3*count)return false;
  for(int i=0;i<count;i++){
   const int id=readNumber(in);Meter m;m.top=in.readByte();m.bottom=in.readByte();
   if(id<0||id>=Library::capacity||!m.valid())return false;times.push_back({id,m});
  }
 }
 // Validate every pattern before the first one is applied.
 const auto start=in.getPosition();
 for(;;){
  if(in.getNumBytesRemaining()<1)return false;
  const int style=readNumber(in);if(style<0)break;
  if(in.getNumBytesRemaining()<2)return false;
  const int p=in.readByte(),f=in.readByte();
  if(style>=(expanded?Library::capacity:styleCount)||p<0||p>=(style<styleCount?14:7)||f<0||f>1||!checkPattern(in,f!=0,lines,picks,wide,hands,strengths))return false;
 }
 const auto pickStart=in.getPosition();
 if(picks){for(int g=0;g<modelCount;g++)if(!PickFiles::read(in,nullptr,hands))return false;if(!mine&&in.getNumBytesRemaining())return false;}
 int limitOn=0,limitAt=Settings::usualLimit;std::vector<std::pair<bool,MemoryBlock>> own;
 struct Named{int id;String name;MemoryBlock data;};std::vector<Named> guitars;
 if(mine){
  if(in.getNumBytesRemaining()<3)return false;
  limitOn=in.readByte();limitAt=in.readByte();const int count=in.readByte();
  if(limitOn<0||limitOn>1||limitAt<1||count<0||count>Library::ownMost)return false;
  for(int i=0;i<count;i++){
   if(in.getNumBytesRemaining()<5)return false;
   const int chosen=in.readByte(),bytes=in.readInt();if(chosen<0||chosen>1||bytes<1||bytes>StyleFile::most||bytes>in.getNumBytesRemaining())return false;
   MemoryBlock data;in.readIntoMemoryBlock(data,bytes);Settings::Own o;Meter m;if(!StyleFile::read(data,o,m))return false;
   own.push_back({chosen!=0,std::move(data)});
  }
  const int more=sounds?(in.getNumBytesRemaining()<2?-1:int(in.readShort())):0;if(more<0||more>Library::idCount)return false;
  for(int i=0;i<more;i++){
   if(in.getNumBytesRemaining()<1)return false;
   const int id=readNumber(in);const String name=id<0?in.readString():String();
   if((id<0?name.isEmpty()||name!=StyleFile::tidy(name):id>=Library::capacity)||in.getNumBytesRemaining()<4)return false;
   const int bytes=in.readInt();if(bytes<1||bytes>SoundFile::bytes||bytes>in.getNumBytesRemaining())return false;
   MemoryBlock data;in.readIntoMemoryBlock(data,bytes);SoundFile::Content c;if(!SoundFile::check(data,c))return false;
   guitars.push_back({id,name,std::move(data)});
  }
  if(in.getNumBytesRemaining())return false;
 }
 auto limit=[&](int i,int a,int b){return std::clamp(v[i],a,b);};
 s.guitar=limit(0,0,modelCount-1);s.select(expanded?library().has(v[1])?v[1]:0:limit(1,0,29));s.base=limit(2,12,96)/12*12;s.part=limit(3,0,13);
 s.bpm=expanded?limit(4,40,240):limit(4,60,170);s.vol=limit(5,0,100);s.speed=limit(6,0,2);s.profile=limit(7,0,1);s.latch=limit(8,0,1);
 s.limitOn=limitOn;s.limit=limitAt;
 s.swing16=limit(9,0,1);s.touch=limit(10,0,1);s.slash=limit(11,0,1);
 s.resetMeters();for(auto& [id,m]:times)s.setMeter(id,m);
 for(int i=0;i<8;i++)s.knob[i]=limit(12+i,0,100);
 s.sync=limit(20,0,1);s.layout=app?2:limit(21,0,2);if(s.layout==2)s.part=s.part%7;
 for(int i=0;i<reverbCount;i++)s.reverb.value[i]=limit(22+i,0,reverbMax(i));
 for(int i=0;i<delayCount;i++)s.delay.value[i]=limit(delayAt+i,delayMin(i),delayMax(i));
 for(int i=0;i<modCount;i++)s.mod.value[i]=limit(modAt+i,modMin(i),modMax(i));
 for(int i=0;i<cabCount;i++)s.cab.value[i]=limit(cabAt+i,0,cabMax(i));
 for(int g=0,n=0;g<modelCount;g++){
  s.patches[g].reset(g);s.picks[g].reset();
  for(int j=0;j<stored;j++){
   const int i=lines?j:fromOld(j),x=std::clamp(int(patch[size_t(n++)]),minimum(i),maximum(i));
   s.patches[g].value[i]=version==sixthMagic?modernize(g,i,x):x;
  }
 }
 for(int style=0;style<30;style++){
  // One that is still as it came needs nothing.
  if(set>=strokeSet&&s.patterns.closed(style))continue;
  for(int p=0;p<14;p++)for(int f=0;f<2;f++)s.patterns[style][p][f].restore(style,p,f!=0,set==strokeSet?currentSet:set);
 }
 for(int id=styleCount;id<library().size();id++)if(auto* e=s.extras[id-styleCount].load()){e->reset(id,set==strokeSet?currentSet:set);e->fit(s.meter(id));}
 // Up to 0.15 the arpeggios were strokes. The styles a project plays or has changed keep
 // them, all others are the new ones. The app has no project, it only opens where it was
 // left, so there the style in use is a new one too unless it was changed.
 std::set<int> struck;
 auto strokesOf=[&](int id){
  if(set!=strokeSet||!struck.insert(id).second)return;
  for(int p=0;p<(id<styleCount?14:7);p++)for(int f=0;f<2;f++){auto& pat=s.forStyle(id,p)[f];pat.restore(id,p,f!=0,set);pat.fit(s.meter(id));}
 };
 if(!app)strokesOf(s.style);
 if(picks){in.setPosition(pickStart);for(auto& p:s.picks)PickFiles::read(in,&p,hands);}
 in.setPosition(start);
 std::vector<int> recalled;
 auto recall=[&](int id){
  if(wide||id<styleCount||std::find(recalled.begin(),recalled.end(),id)!=recalled.end())return;
  recalled.push_back(id);if(library()[id].before.empty())s.setMeter(id,{});else s.recall(id);
 };
 recall(s.style);
 // In older projects all strings are alike, in every style they use.
 if(!strengths)s.even(s.style);
 for(int style=readNumber(in);style>=0;style=readNumber(in)){
  const int p=in.readByte(),f=in.readByte();if(!library().has(style)){
   // A project can travel without its private bank. Consume the record and keep the other edits.
   checkPattern(in,f!=0,lines,picks,wide,hands,strengths);continue;
  }
  // Every Part of a style comes from the set the project was made with.
  if(style>=styleCount&&!s.extras[style-styleCount].load()){s.ensure(style);if(set==loudSet){auto* e=s.extras[style-styleCount].load();e->reset(style,set);e->fit(s.meter(style));}}
  recall(style);strokesOf(style);if(!strengths)s.even(style);
  auto& pat=s.forStyle(style,p)[f];readPattern(in,pat,lines,picks,wide,hands,strengths);pat.fit(s.meter(style));
 }
 StyleFile::rewind(s);
 for(auto& [chosen,data]:own)if(const int id=StyleFile::recall(s,data);id>=0&&chosen)s.select(id);
 for(auto& g:guitars){
  const int id=g.id<0?StyleFile::named(s,g.name):g.id;if(id<0||(g.id>=0&&!library().has(id))||g.data==StyleSound::stored(s,id))continue;
  const ScopedLock hold(s.ownLock);s.guitars[id]=std::move(g.data);
 }
 return true;
}
// Versions 2 to 5 stored every one-bar pattern in full. Their Shuffle scale is
// converted so the off-beat keeps its place, and key velocity stays ignored.
void Live::readOldState(MemoryInputStream& in,int version){
 const bool old=version==0x46534c32||version==0x46534c33,current=version==0x46534c35;
 auto read=[&](int a,int b){return std::clamp(in.readInt(),a,b);};
 s.guitar=read(0,current?modelCount-1:2);s.style=read(0,29);s.base=read(12,96)/12*12;s.part=read(0,13);
 s.bpm=read(60,170);s.vol=read(0,100);s.speed=read(0,2);s.profile=read(0,1);s.latch=read(0,1);
 for(auto& k:s.knob)k=read(0,100);
 s.resetMeters();s.knob[2]=oldSwing(s.knob[2]);s.swing16=0;s.touch=0;s.slash=0;s.sync=1;s.layout=wrapperType==wrapperType_Standalone?2:0;if(s.layout)s.part=s.part%7;s.reverb.reset();s.delay.reset();s.mod.reset();s.cab.reset();s.limitOn=0;s.limit=Settings::usualLimit;StyleFile::rewind(s);
 for(int style=0;style<30;style++)for(int p=0;p<14;p++)for(int f=0;f<2;f++){
  auto& pat=s.patterns[style][p][f];pat.length=1;pat.feel=0;pat.even();pat.clearTones();
  for(int n=0;n<lineCount;n++)pat.flatten(n);
  for(int k=0;k<7;++k)for(int i=0;i<cellCount;++i){
   auto& c=pat.grid[k][i];c.reset(k,0);
   if(i>=steps||(old&&i%2))continue;
   for(int j=0;j<5;++j){
    int x=std::clamp(int(in.readShort()),0,old&&j==1?100:laneMax(k,j));
    c.val[j]=int16_t(old&&j==1?oldDecay(k,x):x);
   }
  }
 }
 if(version==0x46534c32)for(int p=0;p<7;p++)migrateDelta(s.patterns[0][p][0],p);
 for(int g=0;g<modelCount;g++){
  s.patches[g].reset(g);s.picks[g].reset();
  if(current)for(int j=0;j<oldControls;j++){const int i=fromOld(j);s.patches[g].value[i]=modernize(g,i,std::clamp(int(in.readShort()),minimum(i),maximum(i)));}
 }
}
void Live::setStateInformation(const void* data,int size){
 if(!data||size<18*4)return;
 int even=0,level=0;std::array<int,modelCount> shapes{},edges{};const auto* end=static_cast<const char*>(data)+size;
 auto shaped=[&](bool extended){
  const int length=shapesSize+(extended?modelCount:0);
  if(size<length+4)return false;
  const auto* at=end-length;if(ByteOrder::littleEndianInt(at)!=uint32(extended?edgeMark:shapesMark)||at[4]<0||at[4]>2||std::abs(int(at[5]))>Settings::mostLevel)return false;
  for(int g=0;g<modelCount;g++)if(at[6+g]<0||at[6+g]>100)return false;
  if(extended){
   for(int g=0;g<modelCount;g++)if(uint8(at[shapesSize+g])>200)return false;
   for(int g=0;g<modelCount;g++)edges[g]=int(uint8(at[shapesSize+g]))-100;
  }
  even=at[4];level=at[5];for(int g=0;g<modelCount;g++)shapes[size_t(g)]=at[6+g];return true;
 };
 if(shaped(true))size-=shapesSize+modelCount;
 else if(shaped(false))size-=shapesSize;
 else if(ByteOrder::littleEndianInt(end-6)==uint32(levelMark)&&end[-2]>=0&&end[-2]<3&&std::abs(int(end[-1]))<=Settings::mostLevel){even=end[-2];level=end[-1];size-=6;}
 else if(ByteOrder::littleEndianInt(end-5)==uint32(balanceMark)&&end[-1]>0&&end[-1]<3){even=end[-1];size-=5;}
 MemoryInputStream in(data,size_t(size),false);const auto version=in.readInt();
 if(version==strengthState||version==guitarState||version==ownState||version==handState||version==meterMagic||version==catalogMagic||version==stateMagic||version==layerMagic||version==tenthMagic||version==ninthMagic||version==eighthMagic||version==seventhMagic||version==sixthMagic){if(!readState(in,version))return;}
 else{
  const bool old=version==0x46534c32||version==0x46534c33,current=version==0x46534c35;
  if((!old&&!current&&version!=0x46534c34)||size!=18*4+30*14*2*7*(old?16:steps)*5*2+(current?2*modelCount*oldControls:0))return;
  readOldState(in,version);
 }
 {const ScopedLock hold(s.ownLock);s.older.clear();s.laid.clear();}
 {
  const int id=s.style;Settings::Saved x;
  if(!Settings::isOwn(id)&&s.untouched(id)&&!(s.findSaved(id,x)&&s.sameAs(id,x.data))){const ScopedLock hold(s.ownLock);s.older.insert(id);}
 }
 for(int g=0;g<modelCount;g++){s.patches[g].value[RingShape]=shapes[g];s.patches[g].value[Aggression]=edges[g];}
 s.balance=even;s.level=level;request=s.part.load();panic=true;++loads;
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new live::Live;}

