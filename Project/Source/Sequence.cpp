// Musical checks of the grips and the sequencer. Runs beside Verify.
// Sequence.exe            everything, in about a minute and a half
// Sequence.exe N          section N only, so sections can run side by side
// Sequence.exe 9 SHARD   a quarter of the damaged-state trials, 0 to 3
// Sequence.exe old FILE   opens a state saved by version 0.4
#include "Plugin.h"
#include <chrono>
#include <iostream>
#include <vector>
using namespace juce;
using namespace live;
#define CHECK(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<" "<<#x<<std::endl;return 2;}}while(false)
struct Clock:AudioPlayHead{PositionInfo info;Optional<PositionInfo> getPosition()const override{return info;}};
using Notes=std::vector<int>;
struct Rig{
 std::unique_ptr<Live> live=std::make_unique<Live>();Clock clock;double ppq=0,bpm=120;
 Live& l=*live;
 // Sections 1 to 13 play the keys of 0.8, later sections the current ones.
 explicit Rig(int layout=0){l.s.layout=layout;l.setPlayHead(&clock);clock.info.setIsPlaying(true);l.s.knob[1]=0;l.s.knob[2]=0;l.prepareToPlay(48000,512);}
 ~Rig(){l.setPlayHead(nullptr);}
 std::vector<float> block(int n,MidiBuffer midi={}){
  AudioBuffer<float> a(2,n);clock.info.setPpqPosition(ppq);clock.info.setBpm(bpm);
  l.processBlock(a,midi);ppq+=n*bpm/(60*48000.);
  return {a.getReadPointer(0),a.getReadPointer(0)+n};
 }
 std::vector<float> on(Notes keys,int velocity=100,int n=480){
  MidiBuffer m;for(int k:keys)m.addEvent(MidiMessage::noteOn(1,k,uint8(velocity)),0);return block(n,m);
 }
 void off(Notes keys){MidiBuffer m;for(int k:keys)m.addEvent(MidiMessage::noteOff(1,k),0);block(480,m);}
 void cc(int number,int value){MidiBuffer m;m.addEvent(MidiMessage::controllerEvent(1,number,value),0);block(480,m);}
 std::vector<float> run(int samples){
  std::vector<float> all;while(samples>0){auto x=block(std::min(480,samples));all.insert(all.end(),x.begin(),x.end());samples-=480;}return all;
 }
 Pattern& main(){return l.s.patterns[l.s.style][0][0];}
 void clear(){main().length=1;for(auto& row:main().grid)for(auto& c:row)c.val[Velocity]=0;}
};
static double rms(const std::vector<float>& a){double e=0;for(float x:a)e+=double(x)*x;return std::sqrt(e/double(a.size()));}
static double level=0,last=0;
static double difference(const float* a,const float* b,int n){double e=0,d=0;for(int i=0;i<n;i++){e+=double(a[i])*a[i];d+=std::pow(double(a[i])-b[i],2);}return 10*std::log10(d/e+1e-20);}
int main(int argc,char** argv){
 ScopedJuceInitialiser_GUI init;
 Defaults::elsewhere=File::getSpecialLocation(File::tempDirectory).getChildFile("StrumLiveSequence"+String(Time::getHighResolutionTicks()));
 // Neither the files that are installed on this computer, unless a test run asks for some.
 if(SystemStats::getEnvironmentVariable("FANAN_PRESETS",{}).isEmpty())Presets::elsewhere=Defaults::elsewhere.getSiblingFile("StrumLiveNoPresets");
#include "RegisterSetup.inc"
 const String choice(argc>1?argv[1]:"");const int shard=argc>2?String(argv[2]).getIntValue():-1;
 auto wanted=[&](int section){return choice.isEmpty()||choice.getIntValue()==section;};
 if(choice=="metal"){// Renders four power chords with a guitar's own amplifier and through the cabinet, for measuring and listening.
  CHECK(argc>2);const File file{String(argv[2])};FileOutputStream out(file);out.setPosition(0);out.truncate();CHECK(out.openedOk());
  for(int g:{10,11})for(int set=0;set<4;set++){// Own amplifier, Heavy, Bright, Heavy with full chords.
   auto live=std::make_unique<Live>();Live& l=*live;Clock clock;l.setPlayHead(&clock);l.s.guitar=g;l.s.style=11;l.s.vol=68;auto& v=l.s.cab.value;v[CbOn]=set>0;v[CbType]=set==2;v[CbPower]=set<3;
   l.prepareToPlay(48000,480);clock.info.setBpm(120);const int notes[4][3]={{64,67,71},{60,64,67},{67,71,74},{62,66,69}};
   for(int i=0;i<800;i++){AudioBuffer<float> a(2,480);MidiBuffer m;const int bar=i/200;if(i%200==0){if(bar)for(int k:notes[bar-1])m.addEvent(MidiMessage::noteOff(1,k),0);for(int k:notes[bar])m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);}
    l.processBlock(a,m);for(int j=0;j<480;j++)for(int c=0;c<2;c++)out.writeFloat(a.getSample(c,j));}
   l.setPlayHead(nullptr);
  }
  return 0;
 }
 if(choice=="render"){// A sound file with the first Part of a style over four chords, for listening: render out.raw sound.fpluck style bars.
  // With a note balance from 0 to 2 behind that, and "wide" for eight chords of two bars each.
  CHECK(argc>5);const File file{String(argv[2])};FileOutputStream out(file);out.setPosition(0);out.truncate();CHECK(out.openedOk());MemoryBlock sound;CHECK(File(String(argv[3])).loadFileAsData(sound));
  auto live=std::make_unique<Live>();Live& l=*live;Clock clock;l.setPlayHead(&clock);l.s.choose(String(argv[4]).getIntValue());CHECK(SoundFile::apply(l.s,sound));l.s.vol=68;l.s.balance=argc>6?String(argv[6]).getIntValue():0;l.prepareToPlay(48000,480);
  const int bpm=l.s.bpm,bars=String(argv[5]).getIntValue();clock.info.setBpm(bpm);clock.info.setIsPlaying(true);const int hold=argc>7?2:1,chords[8][3]={{60,64,67},{57,60,64},{53,57,60},{55,59,62},{62,66,69},{52,55,59},{58,62,65},{51,55,58}},turns=argc>7?8:4;
  const double bar=l.s.meter(l.s.style).quarters();double at=0;int now=-1;
  for(;;){
   AudioBuffer<float> a(2,480);MidiBuffer m;const int here=int(at/bar+1.e-6)/hold;if(here*hold>=bars)break;
   if(here!=now){if(now>=0)for(int k:chords[now%turns])m.addEvent(MidiMessage::noteOff(1,k),0);for(int k:chords[here%turns])m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);now=here;}
   clock.info.setPpqPosition(at);l.processBlock(a,m);at+=480*bpm/(60*48000.);
   for(int j=0;j<480;j++)for(int c=0;c<2;c++)out.writeFloat(a.getSample(c,j));
  }
  l.setPlayHead(nullptr);return 0;
 }
 if(choice=="installed"){// After an installation: the plugin looks in the folder that was installed, and everything is there. installed <folder>
  CHECK(argc>2);Presets::elsewhere=File();const File root=Presets::root();std::cout<<"The plugin looks in "<<root.getFullPathName()<<std::endl;CHECK(root==File(String(argv[2])));
  int styles=0;for(int id=0;id<library().size();id++)if(library().has(id)){CHECK(library()[id].filed&&Presets::style(id).existsAsFile()&&Presets::guitar(id).existsAsFile());++styles;}
  for(int g=0;g<modelCount;g++)CHECK(Presets::sound(g).existsAsFile());
  std::cout<<styles<<" styles with their guitars and "<<modelCount<<" instruments are where they belong"<<std::endl;CHECK(styles==Library::capacity);return 0;
 }
 if(choice=="presets")
#include "PresetChecks.inc"
 if(choice=="old"){
  MemoryBlock data,again;CHECK(argc>2&&File(String(argv[2])).loadFileAsData(data));
  // Hosts keep the state inside their own XML, followed by JUCE's private data.
  if(auto xml=AudioProcessor::getXmlFromBinary(data.getData(),int(data.getSize())))
   if(auto* part=xml->getChildByName("IComponent")){MemoryBlock raw;CHECK(raw.fromBase64Encoding(part->getAllSubText()));data=raw;
    // JUCE takes its own data off before the plugin sees the state: a name of 15 characters at the end, its size before that, and eight zero bytes in front of it all.
    const size_t name=15,tail=name+sizeof(int64);
    if(data.getSize()>tail&&std::memcmp(static_cast<const char*>(data.getData())+data.getSize()-name,"JUCEPrivateData",name)==0){int64 own=0;data.copyTo(&own,int(data.getSize()-tail),sizeof(own));if(own>=0&&size_t(own)+tail+sizeof(int64)<=data.getSize())data.setSize(data.getSize()-tail-size_t(own)-sizeof(int64));}
   }
  constexpr size_t size05=18*4+30*14*2*7*steps*5*2+2*modelCount*oldControls;
  const bool recent=data.getSize()>4&&*static_cast<const int*>(data.getData())>=0x46534c36;
  if(!recent){CHECK(data.getSize()>=size05);data.setSize(size05);}
  const int set=data.getSize()>8&&static_cast<const int*>(data.getData())[0]>=0x46534c36?static_cast<const int*>(data.getData())[1]:classicSet;
  // From 0.9 on, a new instance starts with the default sounds saved on this computer.
  const bool defaults=recent&&*static_cast<const int*>(data.getData())>=0x46534c39;if(defaults)Defaults::elsewhere=File();
  Rig r;Rig factory;r.l.s.guitar=7;
  // Since 0.12.1 a new instance has the guitar the user saved for its first style. Projects from before have the default sounds alone. "opening" says that this one is not.
  if(argc<=3){auto& s=factory.l.s;s.guitar=1;for(int g=0;g<modelCount;g++){s.patches[g].reset(g);s.picks[g].reset();}if(defaults)Defaults::load(s);}
  // 0.9 to 0.9.2 could not read default sounds saved by 0.9.3 or later, nor 0.9.3 and 0.9.4 those with a pick design. They kept the factory sound.
  const bool layered=recent&&*static_cast<const int*>(data.getData())>=0x46534c3b;
  const bool picked=recent&&*static_cast<const int*>(data.getData())>=0x46534c3c;
  // And none before 0.10 those with hand percussion.
  const bool handed=recent&&*static_cast<const int*>(data.getData())>=0x46534c3f;
  if(defaults&&!handed)for(int g=0;g<modelCount;g++){MemoryBlock own;int kind=0;if(Defaults::sound(g).loadFileAsData(own)&&own.getSize()>=4){own.copyTo(&kind,0,4);if(kind==SoundFile::handMagic||(!picked&&kind==SoundFile::pickMagic)||(!layered&&kind==SoundFile::magic))factory.l.s.patches[g].reset(g);}}
 r.l.setStateInformation(data.getData(),int(data.getSize()));
  // Up to 0.15 arpeggios were strokes. Only the style in use keeps them.
  // Nor could any before 0.15 read a default sound with a release shape of its own. Projects since then end with the shapes.
  auto ends=[&](size_t size,const char* mark){return data.getSize()>size&&std::memcmp(static_cast<const char*>(data.getData())+data.getSize()-size,mark,4)==0;};
  // With Aggression, since 0.23.0, they end with that as well. A default sound that has some makes every project such a one, and no version before could read it.
  const bool edged=ends(6+2*modelCount,"BAL4");
  if(defaults&&!edged)for(int g=0;g<modelCount;g++){MemoryBlock own;SoundFile::Content c;if(Defaults::sound(g).loadFileAsData(own)&&SoundFile::check(own,c)&&c.values[Aggression])factory.l.s.patches[g].reset(g);}
  if(defaults&&!edged&&!ends(6+modelCount,"BAL3"))for(int g=0;g<modelCount;g++){MemoryBlock own;SoundFile::Content c;if(Defaults::sound(g).loadFileAsData(own)&&SoundFile::check(own,c)&&own.getSize()>4&&std::memcmp(static_cast<const char*>(own.getData())+own.getSize()-4,"RS",2)==0)factory.l.s.patches[g].reset(g);}
  // The guitar of the first style comes last, over the default sound of its instrument.
  if(argc>3)SoundFile::apply(factory.l.s,StyleSound::stored(factory.l.s,factory.l.s.style));
  for(int style=0;style<30;style++)for(int p=0;p<14;p++)for(int f=0;f<2;f++)factory.l.s.patterns[style][p][f].restore(style,p,f!=0,set==strokeSet&&style!=r.l.s.style?currentSet:set);
  CHECK(r.l.s.guitar==factory.l.s.guitar&&r.l.s.touch==(recent?1:0)&&r.l.s.knob[2]==(recent?67:oldSwing(54)));
  for(int style=0;style<30;style++)for(int p=0;p<14;p++)for(int f=0;f<2;f++)CHECK(r.l.s.patterns[style][p][f].sameHits(factory.l.s.patterns[style][p][f],false));
  // Before 0.11 all strings of a stroke were alike.
  if(!recent||*static_cast<const int*>(data.getData())<0x46534c42)for(auto& pair:r.l.s.patterns[r.l.s.style])CHECK(pair[0].isEven());
  for(int g=0;g<modelCount;g++)for(int i=0;i<controls;i++)CHECK(r.l.s.patches[g][i]==factory.l.s.patches[g][i]);
  CHECK(r.l.s.layout==(layered?2:defaults?1:0)&&r.l.s.sync==1);
  r.on({60,64,67});CHECK(rms(r.run(48000))>.005);
  std::cout<<"A "<<data.getSize()<<" byte project from "<<(!recent?"0.4":set==classicSet?"0.5":"0.6 or later")<<" opened with every pattern and sound intact"<<std::endl;return 0;
 }
 if(wanted(1)){// Grips a guitarist would use. x is muted.
  const struct{const char* name;Chord chord;const char* frets;} known[]={
   {"C",{0,0},"x32010"},{"G",{7,0},"320003"},{"D",{2,0},"xx0232"},{"A",{9,0},"x02220"},{"E",{4,0},"022100"},{"F",{5,0},"133211"},
   {"Am",{9,8},"x02210"},{"Em",{4,8},"022000"},{"Dm",{2,8},"xx0231"},{"Bm",{11,8},"x24432"},{"F#m",{6,8},"244222"},{"Bb",{10,0},"x13331"},
   {"G7",{7,19},"320001"},{"C7",{0,19},"x32310"},{"B7",{11,19},"x21202"},{"Cmaj7",{0,2},"x32000"},{"C/E",{0,0,4},"032010"},{"D/F#",{2,0,6},"200232"}};
  Params p;Patch patch;patch.reset(1);p.read(patch);auto& m=instruments[1];const auto tune=dsp::tuningOf(m,p);int wrong=0;
  auto text=[&](const Grip& g){String t;for(int i=0;i<6;i++)t+=g[i]<0?String("x"):String(g[i]-m.tuning[i]);return t;};
  for(auto& k:known){auto t=text(dsp::fingering(tune,k.chord));if(t!=k.frets){std::cout<<k.name<<" got "<<t<<", expected "<<k.frets<<std::endl;++wrong;}}
  int hard=0;double worst=0,total=0;
  for(int q=0;q<34;q++)for(int r=0;r<12;r++){
   auto t0=std::chrono::steady_clock::now();auto g=dsp::fingering(tune,{r,q});
   const double took=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();worst=std::max(worst,took);total+=took;
   int fret[6];for(int i=0;i<6;i++)fret[i]=g[i]<0?-1:g[i]-m.tuning[i];
   if(dsp::fingersFor(fret,6)>4){++hard;std::cout<<roots[r]<<names[q]<<" "<<text(g)<<std::endl;}
  }
  std::cout<<"Grips: "<<wrong<<" unexpected, "<<hard<<" of 408 need over four fingers, slowest search "<<worst<<" us, average "<<total/408<<" us"<<std::endl;
  CHECK(wrong==0&&hard==0);
  auto alt=[&](Chord c){auto b=dsp::altBass(tune,dsp::fingering(tune,c),c);return b.string*100+b.note-m.tuning[b.string];};
  CHECK(alt({0,0})==3);CHECK(alt({7,0})==200);CHECK(alt({9,0})==202);CHECK(alt({2,0})==100);CHECK(alt({4,0})==102);CHECK(alt({5,0})==103);
 }
 if(wanted(2)){// Swing: position of the off-beats inside a beat.
  auto place=[](uint32_t i,int swing,bool fine){return (i+stepDelay(i,swing,fine,0,1))/8.;};
  CHECK(std::abs(place(4,67,false)-2/3.)<.002);CHECK(std::abs(place(2,67,false)-1/3.)<.002);CHECK(place(4,100,false)==.75);
  CHECK(place(4,67,true)==.5);CHECK(std::abs(place(2,67,true)-1/3.)<.002);CHECK(std::abs(place(6,67,true)-5/6.)<.002);
  for(uint32_t i=0;i<32;i++)CHECK(stepDelay(i,0,false,0,1)==0&&stepDelay(i,0,true,0,1)==0);
  std::cout<<"Eighth and sixteenth swing passed"<<std::endl;
 }
 if(wanted(3)){// Each zone reaches the strings it names.
  auto player=std::make_unique<dsp::Player>();auto s=std::make_unique<Settings>();player->prepare(1,s->patches[1],48000);
  uint32_t moment=0;
  auto hit=[&](Chord c,int zone,int k=0){Cell cell;cell.reset(k,100);cell.val[Strings]=int16_t(zone);for(auto& x:player->strings)x.stop();
   player->strike(c,k,0,++moment,cell,0,*s);String t;for(auto& x:player->strings)t+=x.wait>=0?"o":".";return t;};
  const Chord c{0,0},d{2,0};
  CHECK(hit(c,BassNote)==".o....");CHECK(hit(c,AltBass)=="o.....");CHECK(hit(c,String1)==".....o");CHECK(hit(c,String1+2)=="...o..");
  CHECK(hit(c,LowStrings)==".ooo..");CHECK(hit(c,HighStrings)=="....oo");CHECK(hit(d,String6)=="..o...");CHECK(hit(d,BassNote)=="..o...");
  for(int g=0;g<modelCount;g++){player->prepare(g,s->patches[g],48000);for(int q=0;q<34;q++)for(int z=0;z<=String6;z++)CHECK(hit({3,q},z,z%7).containsChar('o'));}
  std::cout<<"String zones passed on "<<modelCount<<" instruments"<<std::endl;
 }
 if(wanted(4)){// A held chord never repeats itself, but a song position always sounds the same.
  const int bar=96000;double closest=-200;
  for(int style:{0,1,5,10,17,25}){
   Rig a,b;for(auto* r:{&a,&b}){r->l.s.style=style;r->l.s.guitar=1;r->l.s.knob[1]=24;}
   auto one=[&](Rig& r){auto x=r.on({48,52,55});auto y=r.run(bar*9-480);x.insert(x.end(),y.begin(),y.end());return x;};
   auto x=one(a),y=one(b);CHECK(x==y);
   for(int i=1;i<8;i++)for(int j=i+1;j<9;j++){double d=difference(&x[size_t(i*bar)],&x[size_t(j*bar)],bar);closest=closest<-100?d:std::min(closest,d);}
  }
  std::cout<<"Closest two bars differ by "<<closest<<" dB, replay is identical"<<std::endl;CHECK(closest>-25);
 }
 if(wanted(5)){// Four-bar Parts, entering in the middle, and pre-roll.
  Rig r;r.clear();auto& p=r.main();p.length=4;p.grid[0][64+8].val[Velocity]=100;
  r.on({48,52,55});r.run(96000*8-480);CHECK(r.l.hits==2);
  Rig m;m.clear();auto& q=m.main();q.length=4;q.grid[0][64+8].val[Velocity]=100;m.ppq=8;
  m.on({48,52,55});CHECK(m.l.cursorBar==2&&m.l.cursor==0&&m.l.hits==0);m.run(24000);CHECK(m.l.hits==1);
  Rig n;n.clear();n.main().grid[0][0].val[Velocity]=100;n.ppq=-2;n.on({48,52,55});n.run(47000);CHECK(n.l.hits==0);n.run(2000);CHECK(n.l.hits==1);
  Pattern grow;grow.resetRow(0,0,0,false);grow.resize(4);CHECK(grow.grid[0][96][Velocity]==grow.grid[0][0][Velocity]&&grow.grid[0][0][Velocity]);
  std::cout<<"Longer Parts passed"<<std::endl;
 }
 if(wanted(6)){// Tempo ramps lose or double no hit.
  Rig r;r.clear();for(int i=0;i<32;i++)r.main().grid[0][i].val[Velocity]=60;
  r.on({48,52,55});
  while(r.ppq<160){
   double from=60+100*(.5+.5*std::sin(r.ppq*.3)),to=60+100*(.5+.5*std::sin(r.ppq*.3+.1));r.bpm=from;const double at=r.ppq;
   r.block(480);r.ppq=at+480*(from+to)*.5/(60*48000.);
  }
  const int expect=int(std::floor(r.ppq*8))+1;std::cout<<"Tempo ramp hits "<<r.l.hits<<", expected about "<<expect<<std::endl;
  CHECK(std::abs(r.l.hits-expect)<=1);
 }
 if(wanted(7)){// Chance.
  auto count=[](int chance){Rig r;r.clear();for(int i=0;i<32;i+=2){auto& c=r.main().grid[0][i];c.val[Velocity]=60;c.val[Chance]=int16_t(chance);}
   r.l.s.speed=2;r.bpm=300;r.on({48,52,55});r.run(480*2000);return r.l.hits;};
  const int all=count(100),half=count(50),none=count(0);std::cout<<"Chance 100 / 50 / 0: "<<all<<" / "<<half<<" / "<<none<<std::endl;
  CHECK(none==0&&std::abs(half/double(all)-.5)<.06);
 }
 if(wanted(8)){// Key velocity, wheel, pedal and slash bass.
  auto level=[](int velocity,int touch,int wheel){Rig r;r.l.s.touch=touch;r.cc(1,wheel);r.on({48,52,55},velocity);return rms(r.run(96000));};
  const double soft=level(40,1,0),loud=level(120,1,0);CHECK(loud>soft*1.8);CHECK(level(40,0,0)==level(120,0,0));CHECK(level(100,1,127)<level(100,1,0)*.7);
  Rig r;r.l.s.latch=0;r.on({48,52,55});r.cc(64,127);r.off({48,52,55});int before=r.l.hits;r.run(192000);CHECK(r.l.hits>before+4);
  r.cc(64,0);before=r.l.hits;r.run(192000);CHECK(r.l.hits==before);
  Rig s;s.l.s.slash=1;s.on({52,55,60});CHECK(s.l.display==0&&s.l.bass==4);s.l.s.slash=0;s.on({48,52,55});CHECK(s.l.bass==-1);
  std::cout<<"Velocity, mod wheel, sustain pedal and slash bass passed"<<std::endl;
 }
 if(wanted(9)){// State: exact round trip, and damaged data changes nothing.
  Rig a,b;MemoryBlock plain;a.l.getStateInformation(plain);
  {// Asking for the project looks only at styles that somebody may have changed. It has to be quick, a DAW does it at any time.
   auto took=[&]()->double{MemoryBlock x;const auto t=std::chrono::steady_clock::now();a.l.getStateInformation(x);CHECK(x==plain);return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();};
   const double again=took();b.l.setStateInformation(plain.getData(),int(plain.getSize()));int open=0;for(int id=0;id<30;id++)open+=!a.l.s.patterns.closed(id)+!b.l.s.patterns.closed(id);
   for(auto& style:a.l.s.patterns)CHECK(style[0][0].length>0);const double all=took(),known=took();
   std::cout<<"The project takes "<<again<<" ms, with every style opened "<<all<<" ms and then "<<known<<" ms"<<std::endl;CHECK(open<=4&&known<all);
   auto& c=a.l.s.patterns[9][4][0].grid[1][3];const int was=c[Velocity];c.val[Velocity]=int16_t(was?0:77);MemoryBlock other;a.l.getStateInformation(other);CHECK(other!=plain);c.val[Velocity]=int16_t(was);took();
  }
  auto& p=a.l.s.patterns[7][3][0];p.resize(4);p.grid[2][101].reset(2,77);p.grid[2][101].val[Strings]=AltBass;p.grid[2][101].val[Chance]=35;p.line[BendLine][300]=120;
  a.l.s.patterns[29][13][1].grid[6][31].reset(6,12);a.l.s.swing16=1;a.l.s.slash=1;a.l.s.touch=0;
  MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);
  CHECK(data==again);auto& c=b.l.s.patterns[7][3][0].grid[2][101];CHECK(b.l.s.patterns[7][3][0].length==4&&c[Velocity]==77&&c[Strings]==AltBass&&c[Chance]==35);
  CHECK(b.l.s.patterns[7][3][0].sameHits(p));
  // The last bytes are the note balance, the level and the release shapes. Without them it is a complete project from before.
  const int whole=int(data.getSize())-6-modelCount;b.l.setStateInformation(data.getData(),whole);CHECK(b.l.s.balance==0&&b.l.s.patterns[7][3][0].sameHits(p));
  Rig d;for(int n=0;n<whole;n+=n>4200?1:97)d.l.setStateInformation(data.getData(),n);
  MemoryBlock after;d.l.getStateInformation(after);
  Rig fresh;MemoryBlock clean;fresh.l.getStateInformation(clean);CHECK(after==clean);
  for(int part=0;part<4;part++)if(shard<0||shard==part){Random random(7+part);for(int n=0;n<750;n++){auto bad=data;for(int j=0;j<4;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));d.l.setStateInformation(bad.getData(),int(bad.getSize()));}}
  d.on({48,52,55});for(float x:d.run(48000))CHECK(std::isfinite(x)&&std::abs(x)<=1);
  std::cout<<"State passed, "<<plain.getSize()<<" bytes untouched, "<<data.getSize()<<" edited"<<std::endl;
 }
 if(wanted(10)){// Every style can be read, played by one hand, and is its own.
  int strokes=0,problems=0;std::vector<String> seen[7],fills;
  std::vector<int> texts;for(int id=0;id<library().size();id++)if(Pattern::written(id))texts.push_back(id);CHECK(texts.size()==size_t(styleCount)+std::size(georgian)+std::size(moreStyles));
  auto fail=[&](int style,int part,const char* why,const char* text){std::cout<<Pattern::written(style)->name<<" "<<(part<7?parts[part]:"fill")<<": "<<why<<"  "<<text<<std::endl;++problems;};
  for(int style:texts){
   auto& st=*Pattern::written(style);std::vector<String> own;
   const Meter time=Meter::read(st.meter);const int whole=time.steps()/2,turn=(time.beats()+1)/2*time.beat()/2;
   for(int n=0;n<9;n++){
    const char* text=n<7?st.part[n]:st.fill[n-7];const int start=n<7?0:turn,size=whole-start;
    StringArray layers=StringArray::fromTokens(text,"/","");int bars=barsIn(text);
    if(bars!=1&&bars!=2&&bars!=4)fail(style,n,"bar count",text);
    for(auto layer:layers){const bool tune=layer.startsWithChar('~');if(tune){layer=layer.substring(1);if(!layer.containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-.|"))fail(style,n,"unknown note",text);}auto list=StringArray::fromTokens(layer,"|","");if(list.size()!=bars)fail(style,n,"layers differ in length",text);for(auto& b:list)if(b.length()!=size)fail(style,n,"bar is not full",text);}
    if(n>=7&&bars!=1)fail(style,n,"fill is longer than a bar",text);
    std::vector<int> taken;char at[4][32]{};
    readRhythm(text,[&](int layer,int bar,int i,char c){
     ++strokes;const auto s=spell(c,layer,st);if(s.row<0){fail(style,n,"unknown character",text);return;}
     const int key=s.row*1000+bar*100+i;if(std::find(taken.begin(),taken.end(),key)!=taken.end())fail(style,n,"two hits in one cell",text);taken.push_back(key);
     if(String("DdABbOoSHhC").containsChar(c))at[bar][start+i]='D';if(String("Uusc").containsChar(c))at[bar][start+i]='U';
     if(st.swing>=50&&!st.sixteenths&&i%4==3)fail(style,n,"fourth sixteenth in a swung beat",text);
    });
    // Judge each half bar by its own subdivision.
    const bool triplets=st.swing>=50&&!st.sixteenths;
    for(int b=0;b<bars;b++)for(int h=0;h<whole;h+=8){
     bool fine=false;for(int i=h;i<h+8;i++)if(i%2&&at[b][i])fine=true;
     for(int i=h;i<h+8;i++){
      if(at[b][i]=='U'&&(triplets?i%4==0:fine?i%2==0:i%4!=2))fail(style,n,"up-stroke against the hand",text);
      if(at[b][i]=='D'&&!triplets&&i%2)fail(style,n,"down-stroke against the hand",text);
     }
    }
    if(n<7){
     if(std::find(own.begin(),own.end(),String(text))!=own.end())fail(style,n,"same as another Part",text);own.push_back(text);
     if((n<2||n==5)&&std::find(seen[n].begin(),seen[n].end(),String(text))!=seen[n].end())fail(style,n,"same as another style",text);seen[n].push_back(text);
    }
   }
   fills.push_back(String(st.fill[0])+st.fill[1]);
  }
  for(size_t i=0;i<fills.size();i++)for(size_t j=0;j<i;j++)if(fills[i]==fills[j])fail(texts[i],7,"fills of another style",Pattern::written(texts[i])->fill[0]);
  // A reset of one row or one bar has to agree with a full restore.
  for(int style=0;style<library().size();style++)if(style<library().bundled||style>=Library::moreFirst)for(int p=0;p<7;p++)for(int f=0;f<2;f++){
   Pattern a,b;a.restore(style,p,f!=0);b.length=a.length.load();for(int k=0;k<7;k++)for(int bar=0;bar<a.length;bar++)b.resetRow(style,p,k,f!=0,currentSet,bar);
   // The notes of an arpeggio are no row, so they only come with the whole Part.
   CHECK(!b.hasTones()&&(Pattern::tuned(style,p,f!=0)||a.hasTones()==Pattern::picked(style,p))&&!a.empty(0));b.setScore(a.score());CHECK(a.sameHits(b,false));
  }
  // A tune as it is written: where its notes start, how high and how long they are, and that a fill cuts them.
  {const auto& lib=library();int id=-1;for(int n=Library::moreFirst;n<lib.size();n++)if(lib[n].name=="Iron Crawl")id=n;CHECK(id>0&&lib[id].text);
   Pattern a;a.restore(id,0,false);std::vector<RollNote> notes;for(unsigned x:a.score())notes.push_back(RollNote::unpack(x));CHECK(notes.size()==3&&a.length==2);
   const int at[]={52,56,60},pitch[]={54,53,49};for(int i=0;i<3;i++)CHECK(notes[size_t(i)].at==at[i]&&notes[size_t(i)].pitch==pitch[i]&&notes[size_t(i)].length==4&&notes[size_t(i)].velocity<=hardest);
   int count=0;readTune("D...|D.../~a--.|b---",[&](int bar,int i,int tone,bool loud,int n){count+=!loud&&i==0&&tone==bar&&n==(bar?4:3);});readTune("D...|..../~..C-|--.A",[&](int bar,int i,int tone,bool loud,int n){count+=loud&&(bar?i==3&&tone==0&&n==1:i==2&&tone==2&&n==4);});readTune("D.../..1.",[&](int,int,int,bool,int){count+=100;});CHECK(count==4);
   for(int n=Library::moreFirst;n<lib.size();n++)for(int p=0;p<7;p++)for(int f=0;f<2;f++)if(Pattern::tuned(n,p,f!=0)){
    CHECK(!Pattern::picked(n,p));a.restore(n,p,f!=0);CHECK(f||a.hasTones());const int size=lib[n].time.steps();for(unsigned x:a.score()){const auto t=RollNote::unpack(x);CHECK(t.valid()&&a.barAt(t.at)*size+stepOf(t.at,a.length)+t.length<=a.length*size);}}}
  std::cout<<texts.size()<<" styles, "<<strokes<<" written strokes, "<<problems<<" problems"<<std::endl;CHECK(problems==0);
 }
 if(wanted(11)){// Levels of every style, played on the steel string at its own tempo.
  double quiet=99,loud=-99;
  for(int style=0;style<styleCount;style++){
   std::cout<<String::fromUTF8(styles[style].name).paddedRight(' ',16);
   for(int p=0;p<7;p++){
    Rig r;r.l.s.style=style;r.l.s.guitar=1;r.l.s.part=p;r.l.request=p;r.bpm=styles[style].bpm;r.l.s.knob[1]=24;r.l.s.knob[2]=styles[style].swing;r.l.s.swing16=styles[style].sixteenths;
    r.on({48,52,55});auto x=r.run(int(48000*480./r.bpm));float peak=0;for(float v:x){CHECK(std::isfinite(v));peak=std::max(peak,std::abs(v));}
    const double level=20*std::log10(rms(x));std::cout<<String(level,1).paddedLeft(' ',7);CHECK(peak<.98f&&peak>.01f);
    if(p<2||p==5){quiet=std::min(quiet,level);loud=std::max(loud,level);}
   }
   std::cout<<std::endl;
  }
  std::cout<<"Main, Drive and Lift range from "<<quiet<<" to "<<loud<<" dB"<<std::endl;CHECK(loud-quiet<15);
  // The end of the chain: untouched up to the knee, never over the limit, never turning back.
  float below=-1;for(int i=-4000;i<=4000;i++){const float x=i*.001f,y=Live::soften(x);CHECK(std::abs(y)<=Live::ceiling&&y>=below-1.e-6f&&(std::abs(x)>Live::knee||y==x));below=y;}
  // At the usual volume of 68 the meter shows about -5 dB for an instrument in the middle.
  std::vector<float> tops;for(int g=0;g<modelCount;g++){Rig r(2);r.l.s.guitar=g;r.on({48,52,55});r.run(96000);tops.push_back(20*std::log10(std::max(r.l.peak[0].load(),r.l.peak[1].load())));std::cout<<instruments[g].name<<" "<<String(tops.back(),1)<<(g%6==5?"\n":"   ");}
  std::sort(tops.begin(),tops.end());std::cout<<"Peaks of the instruments: "<<tops.front()<<" to "<<tops.back()<<" dB, middle "<<tops[modelCount/2]<<" dB"<<std::endl;CHECK(std::abs(tops[modelCount/2]+5)<2);
 }
 if(wanted(12)){// Bends, slides, vibrato, palm, amplifier and stability.
  auto settings=std::make_unique<Settings>();auto& s=*settings;
  auto mag=[](const std::vector<double>& x,double f,double sr){double re=0,im=0;const auto n=double(x.size());for(size_t i=0;i<x.size();i++){const double w=.42-.5*std::cos(dsp::twoPi*double(i)/n)+.08*std::cos(2*dsp::twoPi*double(i)/n),a=dsp::twoPi*f*double(i)/sr;re+=w*x[i]*std::cos(a);im+=w*x[i]*std::sin(a);}return std::sqrt(re*re+im*im)/n;};
  // One string from sample "from" on, with the pitch it is nearest to.
  auto sing=[&](int g,int role,double bend,int from,int n,int zone,double sr=48000.){
   auto p=std::make_unique<dsp::Player>();p->prepare(g,s.patches[g],sr);p->bend=bend;Cell c;c.reset(role,104);c.val[Decay]=5000;c.val[Strings]=int16_t(zone);
   p->strike({4,0},role,0,9,c,0,s);std::vector<double> x;for(int i=0;i<from+n;i++){auto z=p->tick();if(i>=from)x.push_back(z.l);}return x;};
  auto cents=[&](const std::vector<double>& x,double f0){double best=0,at=0;for(double c=-260;c<=260;c+=2){double m=mag(x,f0*std::exp2(c/1200),48000);if(m>best){best=m;at=c;}}return at;};
  for(int g:{1,3,7})for(double bend:{-2.,0.,2.}){const double off=cents(sing(g,0,bend,9600,14400,String1),dsp::hz(64+bend));CHECK(std::abs(off)<=8);}
  // The octave of a string moves its pitch and leaves the grip alone.
  for(int g:{1,3,7})for(int octave:{-2,-1,1,2}){
   auto& own=s.patches[g];own.value[lane(5,Octave)]=octave;const double f=dsp::hz(64+12*octave),off=cents(sing(g,0,0,9600,octave<0?28800:14400,String1),f);
   auto a=std::make_unique<dsp::Player>(),b=std::make_unique<dsp::Player>();a->prepare(g,own,48000);own.reset(g);b->prepare(g,own,48000);
   std::cout<<instruments[g].name<<" octave "<<octave<<": "<<off<<" cents"<<std::endl;CHECK(std::abs(off)<=(octave<0?16:10));
   for(int r=0;r<12;r++)CHECK(a->hold({r,0})==b->hold({r,0}));
  }
  const auto slid=sing(1,6,0,0,2400,String1),settled=sing(1,6,0,6000,6000,String1);
  const double early=cents(slid,dsp::hz(64)),late=cents(settled,dsp::hz(64));CHECK(early<-60&&std::abs(late)<=8);
  std::cout<<"Bend is in tune. A slide starts near "<<early<<" cents and lands at "<<late<<std::endl;
  // Loop, bends and body stay bounded at every sample rate and extreme.
  Random random(3);
  for(double sr:{44100.,96000.,192000.})for(int g=0;g<modelCount;g++){
   auto p=std::make_unique<dsp::Player>();for(int trial=0;trial<3;trial++){
    for(int i=0;i<controls;i++)s.patches[g].value[i]=trial==0?minimum(i):trial==1?maximum(i):minimum(i)+random.nextInt(maximum(i)-minimum(i)+1);
    for(int i=0;i<6;i++){s.patches[g].value[lane(i,Mute)]=0;s.patches[g].value[lane(i,Level)]=100;}
    p->prepare(g,s.patches[g],sr);p->bend=trial-1.;p->bend*=2;p->vibrato=trial==1;Cell c;c.reset(trial==2?6:0,127);p->strike({trial*3,0},trial==2?6:0,0,uint32_t(g),c,0,s);
    for(int i=0;i<6000;i++){const auto z=p->tick();CHECK(std::isfinite(z.l)&&std::isfinite(z.r)&&std::abs(z.l)<5&&std::abs(z.r)<5);}
   }
   s.patches[g].reset(g);
  }
  // Heavy drive: whatever is not a harmonic is a fold-over product.
  auto& q=s.patches[11];for(int i:{Drift,Bend,Noise,Stiffness})q.value[i]=0;q.value[Drive]=100;
  auto x=sing(11,0,0,9600,24000,String1);const double f0=dsp::hz(64),main=mag(x,f0,48000);double worst=0,where=0;
  for(double f=150;f<9000;f+=7){const double k=f/f0;if(std::abs(k-std::round(k))*f0<30)continue;const double m=mag(x,f,48000);if(m>worst){worst=m;where=f;}}
  std::cout<<"Full drive, loudest inharmonic part "<<20*std::log10(worst/main)<<" dB at "<<where<<" Hz"<<std::endl;CHECK(worst/main<.01);q.reset(11);
  // Two strings through the driven amplifier must not make tones of their own.
  auto params=std::make_unique<dsp::Amplifier>();Params set;q.reset(11);set.read(q);params->configure(set,.91,48000);
  std::vector<double> pair;const double one=200,two=263;
  for(int i=0;i<34000;i++){double in[6]{};in[1]=.05*std::sin(dsp::twoPi*one*i/48000);in[3]=.05*std::sin(dsp::twoPi*two*i/48000);
   dsp::Stereo z{in[1]+in[3],in[1]+in[3]};params->tick(z,in,6);if(i>=10000)pair.push_back(z.l);}
  double mixed=0;for(double f:{one+two,2*two-one,2*one-two,2*one+two,one+2*two})mixed=std::max(mixed,mag(pair,f,48000)/mag(pair,one,48000));
  std::cout<<"Loudest tone between two distorted strings "<<20*std::log10(mixed)<<" dB"<<std::endl;CHECK(mixed<.003);
  // On a real banjo the low D is carried by its overtones, not its fundamental.
  auto low=std::make_unique<dsp::Player>();low->prepare(26,s.patches[26],48000);Cell lc;lc.reset(0,104);lc.val[Decay]=5000;low->strike({0,0},0,0,9,lc,0,s,1);
  std::vector<double> ring;for(int i=0;i<16000;i++){auto z=low->tick();if(i>=3000)ring.push_back(z.l);}
  CHECK(mag(ring,4*dsp::hz(50),48000)>1.4*mag(ring,dsp::hz(50),48000));
  // MIDI routing, and the old sound files.
  auto play=[&](std::initializer_list<MidiMessage> list,bool reset=false){Rig r;MidiBuffer m;for(auto& e:list)m.addEvent(e,0);if(reset)m.addEvent(MidiMessage::controllerEvent(1,121,0),0);r.block(480,m);r.on({48,52,55});return r.run(48000);};
  const auto plain=play({}),up=play({MidiMessage::pitchWheel(1,16383)}),shake=play({MidiMessage::channelPressureChange(1,127)}),back=play({MidiMessage::pitchWheel(1,16383),MidiMessage::channelPressureChange(1,127)},true);
  CHECK(plain!=up&&plain!=shake&&plain==back);
  Settings& t=s;auto old=[&](int magic){MemoryBlock data;{MemoryOutputStream out(data,false);out.writeInt(magic);out.writeInt(7);for(int j=0;j<oldControls;j++)out.writeShort(short(t.patches[7][fromOld(j)]));}return data;};
  t.patches[7].value[Depth]=24;t.patches[7].value[lane(5,Mute)]=1;auto file=old(SoundFile::firstMagic);t.patches[7].value[live::Length]=40;
  CHECK(SoundFile::apply(t,file)&&t.patches[7][Depth]==factory(7,Depth)&&t.patches[7][lane(5,Mute)]==1&&t.patches[7][live::Length]==100&&t.patches[7][live::Filter]==0);
  t.patches[7].value[Depth]=24;file=old(SoundFile::secondMagic);CHECK(SoundFile::apply(t,file)&&t.patches[7][Depth]==24);
  t.patches[7].value[live::Fade]=250;file=SoundFile::encode(t,7);t.patches[7].reset(7);CHECK(SoundFile::apply(t,file)&&t.patches[7][Depth]==24&&t.patches[7][live::Fade]==250);
  // The third kind, up to 0.9.2, is a current one without the octaves and the wavetable layer.
  t.patches[7].value[lane(3,Octave)]=-2;file=SoundFile::encode(t,7);t.patches[7].reset(7);CHECK(SoundFile::apply(t,file)&&t.patches[7][lane(3,Octave)]==-2);
  {MemoryBlock third(file.getData(),size_t(8+plainControls*2));const int kind=SoundFile::thirdMagic;third.copyFrom(&kind,0,4);CHECK(SoundFile::apply(t,third)&&t.patches[7][lane(3,Octave)]==0&&t.patches[7][live::Fade]==250);
   third.setSize(third.getSize()-2);CHECK(!SoundFile::apply(t,third));}
  file.setSize(file.getSize()-2);CHECK(!SoundFile::apply(t,file));
  {// A project keeps the octaves, and one of version 10 opens without them.
   Rig a(2),b(2);for(int g:{0,7,29}){a.l.s.patches[g].value[lane(2,Octave)]=2;a.l.s.patches[g].value[lane(5,Octave)]=-1;a.l.s.patches[g].value[Wave]=61;for(int i=0;i<wvCount;i++)a.l.s.patches[g].value[layerAt+i]=layerMax(i)-(i==WvOn?0:i%2);}a.l.s.cab.value[CbOn]=1;a.l.s.patterns[4][2][0].grid[0][5].reset(0,77);a.l.s.even(0);a.l.s.even(4);
   MemoryBlock data;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));
   for(int g=0;g<modelCount;g++)for(int i=0;i<controls;i++)CHECK(b.l.s.patches[g][i]==a.l.s.patches[g][i]);
   const auto* from=static_cast<const char*>(data.getData());constexpr int ints=22+reverbCount+delayCount+modCount+cabCount,head=8+4*ints,sounds=head+8;
   MemoryBlock tenth;{MemoryOutputStream out(tenth,false);out.writeInt(0x46534c3a);out.write(from+4,size_t(head));out.writeInt(plainControls);
    for(int g=0;g<modelCount;g++)out.write(from+sounds+2*g*controls,size_t(2*plainControls));const int rest=sounds+2*modelCount*controls;out.write(from+rest,data.getSize()-size_t(rest));}
   b.l.setStateInformation(tenth.getData(),int(tenth.getSize()));
   for(int g=0;g<modelCount;g++)for(int i=0;i<controls;i++)CHECK(b.l.s.patches[g][i]==(i<octaves?a.l.s.patches[g][i]:factory(g,i)));
   CHECK(b.l.s.cab[CbOn]==1&&b.l.s.patterns[4][2][0].grid[0][5][Velocity]==77);
  }
  std::cout<<"Pitch wheel, aftertouch, stability and old sound files passed"<<std::endl;
 }
 if(wanted(13)){// Global decay and release, filters, and the drawn lines.
  auto s=std::make_unique<Settings>();
  auto sing=[&](int g,int decay,std::initializer_list<std::pair<int,int>> set,int samples=96000){
   auto& q=s->patches[g];q.reset(g);for(auto [i,v]:set)q.value[i]=v;
   auto p=std::make_unique<dsp::Player>();p->prepare(g,q,48000);Cell c;c.reset(0,104);c.val[Decay]=int16_t(decay);p->strike({4,0},0,0,3,c,0,*s);
   std::vector<float> x;for(int i=0;i<samples;i++)x.push_back(float(p->tick().l));q.reset(g);return x;
  };
  // Where 99 % of the energy has passed, in seconds.
  auto heard=[](const std::vector<float>& x){double all=0,sum=0;for(float v:x)all+=double(v)*v;for(size_t i=0;i<x.size();i++)if((sum+=double(x[i])*x[i])>.99*all)return i/48000.;return 0.;};
  auto last=[](const std::vector<float>& x){size_t n=x.size();while(n&&std::abs(x[n-1])<1.e-9f)--n;return n/48000.;};
  for(int g:{0,1,3,11,19,26}){
   const double half=heard(sing(g,760,{{live::Length,50}})),one=heard(sing(g,760,{})),two=heard(sing(g,760,{{live::Length,200}}));
   std::cout<<instruments[g].name<<" heard for "<<half<<" / "<<one<<" / "<<two<<" s at Decay 50 / 100 / 200"<<std::endl;CHECK(half<one*.75&&two>one*1.2);
   // The global knob and the slider of the hit multiply.
   CHECK(std::abs(last(sing(g,400,{{live::Length,200}}))-last(sing(g,800,{})))<.002);
   const double tight=last(sing(g,400,{{live::Fade,10}})),loose=last(sing(g,400,{{live::Fade,300}}));
   // The body fades below what a float can show at slightly different moments.
   std::cout<<"  Release 10 / 300: ends at "<<tight<<" / "<<loose<<" s"<<std::endl;CHECK(std::abs(loose-tight-.255*2.9)<.03);
  }
  // Every type of filter does something, stays finite, and Off is exactly off.
  const auto dry=sing(1,2000,{},24000);CHECK(dry==sing(1,2000,{{Cutoff,3},{live::Peak,100},{live::Sweep,100}},24000));
  auto slope=[](const std::vector<float>& x){double e=0,d=0;for(size_t i=1;i<x.size();i++){e+=double(x[i])*x[i];d+=std::pow(double(x[i])-x[i-1],2);}return d/e;};
  for(int f=1;f<filterCount;f++)for(int peak:{0,100})for(int cut:{0,45,100}){
   const auto wet=sing(1,2000,{{live::Filter,f},{live::Cutoff,cut},{live::Peak,peak},{live::Sweep,peak?100:-100}},24000);
   float top=0;for(float v:wet){CHECK(std::isfinite(v));top=std::max(top,std::abs(v));}
   CHECK(top<=1.f&&wet!=dry);
  }
  CHECK(slope(sing(1,2000,{{live::Filter,2},{live::Cutoff,50}},24000))<.3*slope(dry)&&slope(sing(1,2000,{{live::Filter,4},{live::Cutoff,75}},24000))>2*slope(dry));
  CHECK(slope(sing(1,2000,{{live::Filter,2},{live::Cutoff,40},{live::Sweep,70}},4800))>1.5*slope(sing(1,2000,{{live::Filter,2},{live::Cutoff,40}},4800)));
  // One string, a hit on beats one and three. The line bends the second half.
  auto part=[&](Rig& r){r.clear();r.l.s.guitar=7;r.l.s.patches[7].value[Drift]=r.l.s.patches[7].value[Bend]=0;auto& c=r.main().grid[0][0];c.val[Velocity]=100;c.val[Strings]=String1;c.val[Decay]=5000;c.val[Chance]=100;};
  auto render=[&](auto&& change){Rig r;part(r);change(r.main());r.on({48,52,55});auto x=r.run(96000-480);return x;};
  auto pitch=[](const std::vector<float>& x,int at){int n=9600;double best=-1e9,where=0;std::vector<double> score;
   for(int lag=60;lag<400;lag++){double e=0,a=0,b=0;for(int i=0;i<n;i++){const double u=x[size_t(at+i)],v=x[size_t(at+i+lag)];e+=u*v;a+=u*u;b+=v*v;}score.push_back(e/std::sqrt(a*b+1e-30));}
   for(size_t i=1;i+1<score.size();i++)if(score[i]>best+.002&&score[i]>=score[i-1]&&score[i]>=score[i+1]){best=score[i];const double d=score[i-1]-2*score[i]+score[i+1];where=60+double(i)+(d?.5*(score[i-1]-score[i+1])/d:0);}
   return 48000/where;};
  const auto still=render([](Pattern&){}),bent=render([](Pattern& p){for(int i=64;i<128;i++)p.line[BendLine][i]=200;}),down=render([](Pattern& p){for(int i=64;i<128;i++)p.line[BendLine][i]=-100;});
  const double up=12*std::log2(pitch(bent,60000)/pitch(still,60000)),less=12*std::log2(pitch(down,60000)/pitch(still,60000));
  std::cout<<"Drawn +2.00 and -1.00 semitones, heard "<<up<<" and "<<less<<std::endl;CHECK(std::abs(up-2)<.05&&std::abs(less+1)<.05);
  // A jump glides from the point before, so it arrives on the beat.
  CHECK(std::equal(still.begin(),still.begin()+46700,bent.begin()));
  // The volume line scales the sound that is already ringing.
  const auto quiet=render([](Pattern& p){for(int i=64;i<128;i++)p.line[VolumeLine][i]=25;}),none=render([](Pattern& p){for(int i=64;i<128;i++)p.line[VolumeLine][i]=0;});
  double worst=0;for(int i=52000;i<90000;i++)worst=std::max(worst,std::abs(double(quiet[size_t(i)])-.25*still[size_t(i)]));
  float rest=0,step=0;for(int i=52000;i<90000;i++)rest=std::max(rest,std::abs(none[size_t(i)]));for(int i=47000;i<52000;i++)step=std::max(step,std::abs(none[size_t(i)]-none[size_t(i-1)]));
  std::cout<<"Volume line at 25 %: largest error "<<worst<<", at 0 %: "<<rest<<", steepest step "<<step<<std::endl;CHECK(worst<1.e-4&&rest<1.e-4&&std::equal(still.begin(),still.begin()+46700,quiet.begin()));
  // The lines belong to the state, and to a Part that grows or is reset.
  Rig a,b;auto& p=a.l.s.patterns[3][2][0];const bool same=p.sameHits(b.l.s.patterns[3][2][0]);p.line[BendLine][77]=-155;p.line[VolumeLine][5]=12;CHECK(same&&!p.sameHits(b.l.s.patterns[3][2][0]));
  a.l.s.patches[4].value[live::Filter]=12;a.l.s.patches[4].value[live::Sweep]=-60;a.l.s.patches[4].value[live::Fade]=300;
  MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);
  CHECK(data==again&&b.l.s.patterns[3][2][0].line[BendLine][77]==-155&&b.l.s.patterns[3][2][0].line[VolumeLine][5]==12&&b.l.s.patches[4][live::Sweep]==-60&&b.l.s.patches[4][live::Filter]==12);
  Pattern grow;grow.restore(0,0,false);grow.length=1;for(auto& row:grow.grid)for(int i=steps;i<cycleSteps;i++)row[i].val[Velocity]=0;grow.line[BendLine][9]=50;grow.resize(4);CHECK(grow.line[BendLine][3*steps*fine+9]==50);
  grow.restore(0,0,false);CHECK(grow.flat(BendLine)&&grow.flat(VolumeLine));
  std::cout<<"Decay, release, "<<filterCount-1<<" filters and the pitch and volume lines passed"<<std::endl;
 }
 if(wanted(14)){// Release after the keys, tempo sync, the current keys, Part files and default sounds.
  // Seconds after which a tapped chord stays 45 dB below its loudest moment.
  auto tap=[](int g,int fade,int samples=2880,int role=0,int shape=100){Rig r(1);r.l.s.patches[g].value[RingShape]=shape;r.clock.info.setIsPlaying(false);r.l.s.latch=0;r.l.s.guitar=g;r.l.s.patches[g].value[live::Fade]=fade;r.clear();
   auto& c=r.main().grid[role][0];c.reset(role,100);MidiBuffer m;for(int k:{60,64,67}){m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);m.addEvent(MidiMessage::noteOff(1,k),samples);}
   auto x=r.block(std::max(4800,samples+1),m);auto y=r.run(48000*9);x.insert(x.end(),y.begin(),y.end());return x;};
  auto lasts=[](const std::vector<float>& x){std::vector<double> level;for(size_t i=0;i+2400<=x.size();i+=2400){double e=0;for(size_t j=i;j<i+2400;j++)e+=double(x[j])*x[j];level.push_back(std::sqrt(e/2400));}
   const double top=*std::max_element(level.begin(),level.end());size_t n=level.size();while(n&&level[n-1]<top*.0056)--n;return n*.05;};
  double least=99,most=0;std::vector<double> line;
  for(int g=0;g<modelCount;g++){
   const auto a=tap(g,100),b=tap(g,213),c=tap(g,300);const double one=lasts(a),two=lasts(b),three=lasts(c);least=std::min(least,two);most=std::max(most,two);
   std::cout<<String(instruments[g].name).paddedRight(' ',24)<<" tapped, heard for "<<one<<" / "<<two<<" / "<<three<<" s at Release 100 / 213 / 300"<<std::endl;
   {// Between a tenth and a half of the ringing a straight line loses 5.1 dB, up to four fifths 13.
    auto at=[&](double part){const size_t from=size_t(2880+part*.044*113*48000);double e=0;for(size_t i=from-4800;i<from+4800;i++)e+=double(b[i])*b[i];return 10*std::log10(e);};
    const double half=at(.5)-at(.1),far=at(.8)-at(.1);std::cout<<"  ringing on, half way "<<half<<" dB, four fifths "<<far<<" dB"<<std::endl;line.push_back(half);CHECK(half>-15&&half<-1&&far>-22&&far<-5);}
   CHECK(one<1.6&&three>two+1);for(auto* x:{&a,&b,&c}){float peak=0;for(float v:*x){CHECK(std::isfinite(v));peak=std::max(peak,std::abs(v));}CHECK(peak<.98f&&peak>.01f);CHECK(x->back()==0);}
   // The attack does not depend on the release.
   double worst=0;for(int i=0;i<2800;i++)worst=std::max(worst,double(std::abs(a[size_t(i)]-b[size_t(i)])));CHECK(worst<1.e-6);
  }
  std::sort(line.begin(),line.end());std::cout<<"Half way through the ringing, least, middle and most: "<<line.back()<<" "<<line[line.size()/2]<<" "<<line.front()<<" dB, a straight line has -5.1"<<std::endl;CHECK(std::abs(line[line.size()/2]+5.1)<1.5);
  std::cout<<"Release 213 lasts from "<<least<<" to "<<most<<" s"<<std::endl;CHECK(least>=4.5&&most<=5.2);
  {// The shape morphs from the bell to the straight line, and both end together.
   auto half=[](const std::vector<float>& x){auto at=[&](double part){const size_t from=size_t(2880+part*.044*113*48000);double e=0;for(size_t i=from-4800;i<from+4800;i++)e+=double(x[i])*x[i];return 10*std::log10(e);};return at(.5)-at(.1);};
   for(int g:{1,7,15}){double d[3],t[3];for(int i=0;i<3;i++){const auto x=tap(g,213,2880,0,50*i);d[i]=half(x);t[i]=lasts(x);CHECK(x.back()==0);float seam=0,peak=0;for(int k=2870;k<2990;k++)seam=std::max(seam,std::abs(x[size_t(k)]-x[size_t(k-1)]));for(int k=480;k<2870;k++)peak=std::max(peak,std::abs(x[size_t(k)]-x[size_t(k-1)]));CHECK(seam<=peak*1.05f);}
    std::cout<<"Release shape 0 / 50 / 100, "<<instruments[g].name<<": "<<d[0]<<" / "<<d[1]<<" / "<<d[2]<<" dB at half time, heard for "<<t[0]<<" / "<<t[1]<<" / "<<t[2]<<" s"<<std::endl;CHECK(d[0]<d[1]-.7&&d[1]<d[2]-.7&&d[2]-d[0]>3&&t[0]>3.5&&t[2]<=5.2);}
  }
  // No step in the sound where the keys come up, muted strokes stay short, and the shortest tap plays.
  const auto smooth=tap(1,213,9600);float inside=0,seam=0;for(int i=6000;i<9000;i++)inside=std::max(inside,std::abs(smooth[size_t(i)]-smooth[size_t(i-1)]));for(int i=9590;i<9700;i++)seam=std::max(seam,std::abs(smooth[size_t(i)]-smooth[size_t(i-1)]));
  CHECK(seam<=inside*1.05f);CHECK(lasts(tap(1,213,2880,3))<1&&lasts(tap(1,213,48))>3.6);
  {// While the keys are down or latched the pattern plays as programmed.
   auto play=[](int fade){Rig r(1);r.l.s.patches[1].value[live::Fade]=fade;r.on({60,64,67});return r.run(96000);};const auto x=play(100),y=play(213);
   std::cout<<"A latched pattern at Release 213 is "<<20*std::log10(rms(y)/rms(x))<<" dB louder than at 100"<<std::endl;CHECK(rms(y)<rms(x)*1.3);
  }
  {// Turning through the filter types while strings ring.
   Rig r(1);r.on({60,64,67});for(int i=0;i<200;i++){r.l.s.patches[1].value[live::Filter]=i%filterCount;for(float v:r.block(480))CHECK(std::isfinite(v)&&std::abs(v)<1);}
  }
  {// Keys: 35 stops, 36 to 59 play Parts, 60 and up are chords.
   // The current keys: Stop, seven Parts, and chords right after them.
   CHECK(std::make_unique<Live>()->s.layout==2);for(int i=0;i<7;i++){Rig r(2);r.on({36+white[i],48,52,55});CHECK(r.l.activePart==i&&r.l.display==0);r.on({35});CHECK(r.l.display==-1);}
   {// Stored with the project. One from 0.9 keeps its user Parts, but a current one never starts in them.
    Rig a(2),b(1);a.l.s.part=9;MemoryBlock data;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));CHECK(b.l.s.layout==2&&b.l.s.part==2);
    a.l.s.layout=1;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));CHECK(b.l.s.layout==1&&b.l.s.part==9);}
   for(int i=0;i<14;i++){Rig r(1);r.on({36+12*(i/7)+white[i%7],69});CHECK(r.l.activePart==i&&r.l.display==9*34);}
   Rig r(1);r.on({36,48});CHECK(r.l.display==-1);r.on({60});r.run(48000);CHECK(r.l.display==0&&r.l.hits>0);
   auto x=r.on({35});CHECK(r.l.display==-1&&x.back()==0);CHECK(rms(r.run(48000))==0);r.off({35});CHECK(rms(r.run(48000))==0);r.on({60});CHECK(rms(r.run(48000))>.005);
   r.on({54});r.run(24000);CHECK(r.l.filling);r.off({54});
   Rig old;old.on({35,48});CHECK(old.l.activePart==13&&old.l.display==0);
   Rig up(1);up.l.s.base=48;up.on({47});up.on({72});CHECK(up.l.display==0);up.on({47});CHECK(up.l.display==-1);
  }
  {// Tempo: from the DAW even when it stands still, or the plugin's own.
   Rig r(1);r.bpm=150;r.on({60});CHECK(r.l.tempo==150&&r.l.synced&&r.l.host);r.clock.info.setIsPlaying(false);r.block(480);CHECK(r.l.tempo==150&&r.l.synced&&!r.l.host);
   r.l.s.sync=0;r.l.s.bpm=90;r.clock.info.setIsPlaying(true);r.block(480);CHECK(r.l.tempo==90&&!r.l.synced&&!r.l.host);
   r.clear();r.main().grid[0][0].val[Velocity]=100;r.ppq=1.3;const int before=r.l.hits;r.on({60});r.run(48000);CHECK(r.l.hits==before+1);r.ppq=77;r.run(48000*3);CHECK(r.l.hits==before+2);
  }
  {// Part files carry the Part and its fill into any other place.
   auto s=std::make_unique<Settings>(),t=std::make_unique<Settings>();auto& p=s->patterns[4][2][0];p.resize(4);p.grid[5][99].reset(5,61);p.grid[5][99].val[Strings]=String1;p.line[BendLine][500]=-130;s->patterns[4][2][1].grid[2][7].reset(2,33);
   const auto data=PartFile::encode(*s,4,2);t->patterns[9][8][0].line[VolumeLine][3]=5;CHECK(PartFile::apply(*t,9,8,data));
   for(int f=0;f<2;f++)CHECK(t->patterns[9][8][f].sameHits(s->patterns[4][2][f]));
   for(size_t n=0;n<data.getSize();n+=n<64?1:37){auto cut=data;cut.setSize(n);CHECK(!PartFile::apply(*t,9,8,cut));}
   auto longer=data;longer.append("x",1);CHECK(!PartFile::apply(*t,9,8,longer)&&!PartFile::apply(*t,9,8,SoundFile::encode(*s,1)));
   for(int f=0;f<2;f++)CHECK(t->patterns[9][8][f].sameHits(s->patterns[4][2][f]));
   Random random(5);for(int n=0;n<3000;n++){auto bad=data;for(int j=0;j<3;j++)bad[4+random.nextInt(int(bad.getSize())-4)]=char(random.nextInt(256));PartFile::apply(*t,9,8,bad);const int length=t->patterns[9][8][0].length;CHECK(length==1||length==2||length==4||length==8);}
   std::cout<<"A Part file has "<<data.getSize()<<" bytes"<<std::endl;
  }
  {// Default sounds, and the new settings in the project.
   Rig a(1);a.l.s.patches[7].value[Drive]=33;a.l.s.patches[12].value[Ring]=71;CHECK(Defaults::save(a.l.s,7)&&Defaults::save(a.l.s,12));
   Rig b(1);CHECK(b.l.s.guitar==12&&b.l.s.patches[7][Drive]==33&&b.l.s.patches[12][Ring]==71&&b.l.s.patches[3][Ring]==factory(3,Ring));
   Defaults::sound(7).replaceWithText("damaged");Defaults::first().replaceWithText("99");Rig c(1);CHECK(c.l.s.guitar==1&&c.l.s.patches[7][Drive]==factory(7,Drive)&&c.l.s.patches[12][Ring]==71);
   a.l.s.sync=0;a.l.s.guitar=5;MemoryBlock data;a.l.getStateInformation(data);Rig d;d.l.setStateInformation(data.getData(),int(data.getSize()));CHECK(!d.l.s.sync&&d.l.s.layout==1&&d.l.s.guitar==5&&d.l.s.patches[7][Drive]==33);
   Defaults::folder().deleteRecursively();
  }
  std::cout<<"Release, stop key, key layout, tempo sync, Part files and default sounds passed"<<std::endl;
 }
 if(wanted(15)){
  // The chord starts and stops the pattern, wherever the song is.
  const Notes chord{60,64,67};
  auto rig=[&](Rig& r,double at){r.l.s.latch=0;r.ppq=at;r.clear();auto& p=r.main();p.length=4;for(int b=0;b<4;b++)p.grid[0][b*steps].val[Velocity]=100;p.grid[1][64].val[Velocity]=100;};
  for(bool playing:{true,false})for(double at:{0.,1.37,9.5,77.}){
   Rig r(1);rig(r,at);r.clock.info.setIsPlaying(playing);r.run(9600);CHECK(r.l.hits==0&&r.l.cursor<=0&&!r.l.playing);
   for(int again=0;again<3;again++){
    const int before=r.l.hits;auto x=r.on(chord,100,2400);CHECK(r.l.hits==before+1&&r.l.cursor==0&&r.l.cursorBar==0&&r.l.playing&&rms(x)>.001);
    r.run(96000*2-9600);CHECK(r.l.hits==before+2&&r.l.cursorBar==1);r.run(9600);CHECK(r.l.hits==before+4&&r.l.cursorBar==2);
    r.off(chord);CHECK(!r.l.playing&&r.l.cursor==0&&r.l.cursorBar==0);r.run(4800+again*7000);CHECK(r.l.hits==before+4&&r.l.cursor==0);
   }
  }
  {// Changing chords without a gap goes on, a gap starts again.
   Rig r(1);rig(r,3);r.on(chord);r.run(96000);CHECK(r.l.cursorBar==1);
   MidiBuffer m;for(int k:chord)m.addEvent(MidiMessage::noteOff(1,k),10);for(int k:{62,66,69})m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),10);
   r.block(480,m);r.run(4800);CHECK(r.l.playing&&r.l.cursorBar==1&&r.l.display==2*34);
   r.off({62,66,69});r.on(chord);r.run(2400);CHECK(r.l.cursorBar==0&&r.l.cursor<4);
  }
  {// The same place in the song always sounds the same, whatever came before.
   auto play=[&](double lead){Rig r(1);r.l.s.latch=0;r.l.s.knob[1]=24;r.ppq=16-lead;r.run(int(lead*24000));r.ppq=16;r.on(chord);return r.run(96000);};
   CHECK(play(1)==play(4));
  }
  {// Fingers that arrive one by one, off the grid: one stroke with all of them, and the tempo is kept.
   Rig r(1);rig(r,5.013);MidiBuffer m;m.addEvent(MidiMessage::noteOn(1,60,uint8(100)),0);m.addEvent(MidiMessage::noteOn(1,64,uint8(100)),200);m.addEvent(MidiMessage::noteOn(1,67,uint8(100)),420);
   r.block(480,m);r.run(2400);CHECK(r.l.hits==1&&r.l.display==0);r.run(96000-480-2400-480);CHECK(r.l.hits==1);r.run(960);CHECK(r.l.hits==2);
  }
  {// A tap still plays its first stroke. A loop in the DAW, the pedal and the Hold key keep a held chord going.
   Rig r(1);rig(r,2.2);MidiBuffer m;for(int k:chord){m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);m.addEvent(MidiMessage::noteOff(1,k),40);}r.block(480,m);CHECK(r.l.hits==1&&!r.l.playing);
   r.on(chord);r.run(9600);const int step=r.l.cursor;r.ppq=0;r.run(480);CHECK(r.l.playing&&r.l.cursor>=step);
   r.cc(64,127);r.off(chord);r.run(4800);CHECK(r.l.playing);r.cc(64,0);CHECK(!r.l.playing&&r.l.cursor==0);
  }
  {// Latch joins the song position as before, also when it is switched on in the middle.
   Rig r(1);rig(r,0);r.l.s.latch=1;r.ppq=8;r.on(chord);r.run(480);CHECK(r.l.cursorBar==2);r.off(chord);r.run(48000);CHECK(r.l.playing);
   Rig g(1);rig(g,9);g.on(chord);g.run(4800);CHECK(g.l.cursorBar==0);g.l.s.latch=1;g.run(2400);CHECK(g.l.cursorBar==2&&g.l.playing);
   g.off(chord);g.run(2400);g.l.s.latch=0;g.run(480);CHECK(!g.l.playing&&g.l.cursorBar==0&&g.l.cursor==0);
  }
  std::cout<<"Chords start and stop the pattern"<<std::endl;
 }
 if(wanted(16)){// Drive adds level and sustain on every instrument and never takes any away.
  auto s=std::make_unique<Settings>();double least=99,most=-99,hold=99;
  auto play=[&](int g,int drive){
   auto& patch=s->patches[g];patch.reset(g);patch.value[Drive]=int16_t(drive);auto p=std::make_unique<dsp::Player>();p->prepare(g,patch,48000);std::vector<float> x;
   const Chord chords[]={{9,8},{5,0},{0,0}};
   for(uint32_t n=0;n<3;n++){Cell c;c.reset(0,104);c.val[Decay]=3000;p->strike(chords[n],0,0,n,c,0,*s);for(int i=0;i<30000;i++){auto z=p->tick();x.push_back(float(.5*(z.l+z.r)));}}
   patch.reset(g);double early=0,late=0;for(size_t n=0;n<3;n++)for(size_t i=0;i<6000;i++){early+=std::pow(double(x[n*30000+1500+i]),2);late+=std::pow(double(x[n*30000+23000+i]),2);}
   for(float v:x)CHECK(std::isfinite(v));
   std::cout<<(drive?"":String(instruments[g].name).paddedRight(' ',24))<<String(20*std::log10(rms(x)),1).paddedLeft(' ',7)<<(drive==100?"\n":"");least=std::min(least,20*std::log10(rms(x)));most=std::max(most,20*std::log10(rms(x)));
   level=20*std::log10(rms(x));last=10*std::log10(late/early);return 0;
  };
  for(int g=0;g<modelCount;g++){
   double first=0,before=-99,ring=0;
   for(int d:{0,15,30,45,60,80,100}){CHECK(play(g,d)==0);if(d==0){first=level;ring=last;}CHECK(level>before-1.2&&level>first-.3);before=level;}
   hold=std::min(hold,last-ring);CHECK(level>first+1.5&&last>ring+2.5);
  }
  std::cout<<"Drive: no instrument gets softer, sustain grows by "<<hold<<" dB or more"<<std::endl;
 }
 if(wanted(17)){// The reverb: untouched sound while off, a tail while on, and its place in the project.
  const Notes chord{60,64,67};
  // A chord with a short release, then two seconds of what is left of it.
  auto start=[&](Rig& r){r.l.s.latch=0;r.l.s.patches[r.l.s.guitar].value[Fade]=10;r.on(chord);r.run(24000);r.off(chord);};
  auto play=[&](std::vector<std::pair<int,int>> set){Rig r(1);for(auto [i,v]:set)r.l.s.reverb.value[i]=v;start(r);return r.run(96000);};
  auto late=[](const std::vector<float>& x){return rms({x.end()-12000,x.end()});};
  const auto plain=play({});CHECK(plain==play({{RvMix,100},{RvType,1},{RvDecay,100}}));
  std::vector<float> both[2];
  for(int type:{0,1}){
   const auto longTail=play({{RvOn,1},{RvType,type},{RvMix,60},{RvDecay,90}}),shortTail=play({{RvOn,1},{RvType,type},{RvMix,60},{RvDecay,30}});
   for(auto* x:{&longTail,&shortTail})for(float v:*x)CHECK(std::isfinite(v)&&std::abs(v)<=.99f);
   std::cout<<reverbTypes[type]<<" after two seconds: "<<late(longTail)<<" long, "<<late(shortTail)<<" short, "<<late(plain)<<" without"<<std::endl;
   CHECK(late(longTail)>.0005&&late(longTail)>10*late(plain)&&late(longTail)>3*late(shortTail));both[type]=longTail;
  }
  CHECK(both[0]!=both[1]);
  {// No single tone may stand out of the late tail, or it whistles. Even noise reaches 9 to 10 dB over its surroundings.
   constexpr int size=16384;const double hz=48000./size;
   for(int type:{0,1})for(int decay:{50,68}){
    ReverbSettings set;set.value[RvType]=type;set.value[RvMix]=100;set.value[RvDecay]=decay;set.value[RvPre]=0;set.value[RvLow]=0;set.value[RvHigh]=100;set.value[RvEarly]=100;
    auto engine=std::make_unique<nebula::Engine>();engine->setParams(set.params(true));engine->prepare(48000);
    const int from=int(.6*set.real(RvDecay)*48000);std::vector<float> l(size_t(from+size)),r(l.size());l[0]=r[0]=1;engine->process(l.data(),r.data(),int(l.size()));
    std::vector<std::complex<double>> x(size),y(size);for(int i=0;i<size;i++)x[size_t(i)]=l[size_t(from+i)]*std::pow(std::sin(3.14159265358979*i/size),2);
    // A plain Stockham transform.
    for(int n=size,s=1;n>1;n/=2,s*=2){const int m=n/2;for(int p=0;p<m;p++){const auto w=std::polar(1.,-6.28318530717959*p/n);for(int q=0;q<s;q++){const auto a=x[size_t(q+s*p)],b=x[size_t(q+s*(p+m))];y[size_t(q+s*2*p)]=a+b;y[size_t(q+s*(2*p+1))]=(a-b)*w;}}x.swap(y);}
    double most=0,at=0;for(int b=int(150/hz);b<int(5000/hz);b++){const int w=int(b*.12);double sum=0;for(int j=b-w;j<=b+w;j++)sum+=std::norm(x[size_t(j)]);const double over=10*std::log10(std::norm(x[size_t(b)])*(2*w+1)/sum);if(over>most){most=over;at=b*hz;}}
    std::cout<<reverbTypes[type]<<" with decay "<<decay<<": the strongest tone of the tail is "<<most<<" dB over the rest, at "<<at<<" Hz"<<std::endl;CHECK(most<12);
   }
  }
  {// Every knob at both ends, at three sample rates, while it plays.
   for(double sr:{44100.,48000.,96000.}){Rig r(1);r.l.prepareToPlay(sr,480);r.l.s.reverb.value[RvOn]=1;r.on(chord);
    for(int i=RvType;i<reverbCount;i++)for(int v:{0,reverbMax(i),reverbDefault(i)}){r.l.s.reverb.value[i]=v;for(float x:r.run(4800))CHECK(std::isfinite(x)&&std::abs(x)<=.99f);}}
  }
  {// All notes off lets the room ring, Stop ends it, and so does the switch.
   Rig r(1);auto& v=r.l.s.reverb;CHECK(std::abs(r.l.getTailLengthSeconds()-8.9)<1.e-9);v.value[RvOn]=1;v.value[RvMix]=60;v.value[RvDecay]=90;CHECK(r.l.getTailLengthSeconds()>14);
   start(r);r.cc(123,0);CHECK(rms(r.run(4800))>.0005);r.l.panic=true;CHECK(rms(r.run(4800))<1.e-6);
   start(r);r.cc(123,0);v.value[RvOn]=0;r.run(24000);CHECK(rms(r.run(4800))<1.e-6);
  }
  {// One channel only.
   Rig r(1);r.l.s.reverb.value[RvOn]=1;double sum=0;AudioBuffer<float> a(1,700);MidiBuffer m;for(int k:chord)m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);
   for(int n=0;n<40;n++){r.l.processBlock(a,m);m.clear();for(int i=0;i<700;i++){const float x=a.getSample(0,i);CHECK(std::isfinite(x));sum+=std::abs(x);}}CHECK(sum>1);
  }
  {// Saved with the project. One from 0.9 opens with the reverb off.
   Rig a(1),b(1);int n=0;for(auto& v:a.l.s.reverb.value){v=n<2?1:10+n;++n;}a.l.s.guitar=5;a.l.s.even(a.l.s.style);
   MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);CHECK(data==again&&b.l.s.reverb[RvEarly]==19);
   data.removeSection(8+22*4,(int(reverbCount)+int(delayCount)+int(modCount)+int(cabCount))*4);data[0]=0x39;
   // Its sounds ended before the octaves and the wavetable layer.
   constexpr int sounds=8+22*4+8;for(int g=modelCount;--g>=0;)data.removeSection(size_t(sounds+2*(g*controls+plainControls)),size_t(2*(controls-plainControls)));const int fewer=plainControls;data.copyFrom(&fewer,sounds-4,4);
   b.l.s.guitar=2;b.l.setStateInformation(data.getData(),int(data.getSize()));
   CHECK(b.l.s.guitar==5);for(int i=0;i<reverbCount;i++)CHECK(b.l.s.reverb[i]==reverbDefault(i));
  }
  std::cout<<"Reverb passed"<<std::endl;
 }
 if(wanted(18)){// The delay: untouched sound while off, echoes on the beat, and its place in the project.
  {// One click through the unit alone. Clean, without movement: the echoes come exactly where they belong.
   auto clicks=[](std::vector<std::pair<int,int>> set,double bpm,std::vector<float>& l,std::vector<float>& r){
    DelaySettings s;s.value[DlOn]=1;s.value[DlStyle]=3;s.value[DlMod]=0;s.value[DlDrive]=0;s.value[DlMix]=100;s.value[DlLow]=0;s.value[DlHigh]=100;
    for(auto [i,v]:set)s.value[i]=v;
    auto unit=std::make_unique<DelayUnit>();unit->prepare(48000);l.assign(96000,0.f);r=l;unit->process(l.data(),r.data(),4800,s,bpm);
    l[4800]=r[4800]=.5f;for(int n=4800;n<96000;n+=480)unit->process(l.data()+n,r.data()+n,480,s,bpm);
   };
   auto top=[](const std::vector<float>& x,int from,int to){int at=from;for(int i=from;i<to;i++)if(std::abs(x[size_t(i)])>std::abs(x[size_t(at)]))at=i;return at-4800;};
   std::vector<float> l,r;
   for(int n=0;n<delayTimeCount;n++)for(double bpm:{90.,120.,150.}){
    const int due=int(std::lround(delayTimes[n].beats*60/bpm*48000));if(due>80000)continue;
    clicks({{DlTime,n},{DlFeedback,0}},bpm,l,r);CHECK(std::abs(top(l,5000,96000)-due)<=4&&l==r&&std::abs(l[4800]-.5f)<1.e-6f);
   }
   // Ping-pong: left first, then right. Groove moves every second echo.
   clicks({{DlMode,1},{DlFeedback,60},{DlTime,4}},120,l,r);
   CHECK(std::abs(top(l,5000,20000)-12000)<=4&&std::abs(top(r,5000,40000)-24000)<=6);CHECK(std::abs(l[size_t(4800+top(r,5000,40000))])<1.e-3f&&std::abs(r[size_t(4800+top(l,5000,20000))])<1.e-3f);
   clicks({{DlGroove,30},{DlFeedback,60},{DlTime,4}},120,l,r);CHECK(std::abs(top(l,5000,24000)-15600)<=4&&std::abs(top(l,24000,36000)-24000)<=6);
  }
  const Notes chord{60,64,67};
  auto start=[&](Rig& r){r.l.s.latch=0;r.l.s.patches[r.l.s.guitar].value[Fade]=10;r.on(chord);r.run(9600);r.off(chord);};
  auto play=[&](std::vector<std::pair<int,int>> set){Rig r(1);for(auto [i,v]:set)r.l.s.delay.value[i]=v;start(r);return r.run(96000);};
  const auto plain=play({});CHECK(plain==play({{DlMix,100},{DlStyle,2},{DlFeedback,100}}));
  std::vector<std::vector<float>> seen;
  for(int style=0;style<=delayMax(DlStyle);style++)for(int mode=0;mode<=delayMax(DlMode);mode++){
   auto x=play({{DlOn,1},{DlStyle,style},{DlMode,mode},{DlMix,60},{DlFeedback,70}});for(float v:x)CHECK(std::isfinite(v)&&std::abs(v)<=.99f);
   const double after=rms({x.end()-48000,x.end()}),dry=rms({plain.end()-48000,plain.end()});
   std::cout<<String(delayStyles[style])+" "+delayModes[mode]<<" after one second: "<<after<<", without "<<dry<<std::endl;
   CHECK(after>.0005&&after>5*dry);for(auto& y:seen)CHECK(x!=y);seen.push_back(std::move(x));
  }
  {// The longest feedback still dies away in every character.
   for(int style=0;style<=delayMax(DlStyle);style++){
    DelaySettings s;s.value[DlOn]=1;s.value[DlStyle]=style;s.value[DlFeedback]=100;s.value[DlTime]=1;s.value[DlMix]=100;auto unit=std::make_unique<DelayUnit>();unit->prepare(48000);
    Random random(3);double early=0,late=0;std::vector<float> l(480),r(480);
    for(int n=0;n<3000;n++){for(int i=0;i<480;i++)l[size_t(i)]=r[size_t(i)]=n<50?random.nextFloat()-.5f:0.f;unit->process(l.data(),r.data(),480,s,120);
     for(float v:l){CHECK(std::isfinite(v)&&std::abs(v)<20);(n<300?early:late)+=n<300||n>=2700?double(v)*v:0.;}}
    CHECK(late<early*1.e-3);
   }
  }
  {// Every control at both ends and changing tempo, at three sample rates, with the reverb behind it.
   for(double sr:{44100.,48000.,96000.}){Rig r(1);r.l.prepareToPlay(sr,480);r.l.s.delay.value[DlOn]=1;r.l.s.reverb.value[RvOn]=1;r.on(chord);
    for(int i=DlStyle;i<delayCount;i++)for(int v:{delayMin(i),delayMax(i),delayDefault(i)}){r.l.s.delay.value[i]=v;r.bpm=r.bpm>150?20:r.bpm+17;for(float x:r.run(4800))CHECK(std::isfinite(x)&&std::abs(x)<=.99f);}}
  }
  {// All notes off lets the echoes go on, Stop ends them, and so does the switch.
   Rig r(1);auto& v=r.l.s.delay;v.value[DlOn]=1;v.value[DlMix]=80;v.value[DlFeedback]=80;CHECK(r.l.getTailLengthSeconds()>10);
   start(r);r.cc(123,0);CHECK(rms(r.run(48000))>.0005);r.l.panic=true;CHECK(rms(r.run(48000))<1.e-6);
   start(r);r.cc(123,0);v.value[DlOn]=0;r.run(24000);CHECK(rms(r.run(48000))<1.e-6);
  }
  {// Saved with the project.
   Rig a(1),b(1);int n=0;for(auto& v:a.l.s.delay.value)v=std::min(delayMax(n),n+1),++n;a.l.s.delay.value[DlGroove]=-33;
   MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);
   CHECK(data==again&&b.l.s.delay[DlGroove]==-33&&b.l.s.delay[DlHigh]==11&&b.l.s.delay[DlStyle]==2);
  }
  std::cout<<"Delay passed"<<std::endl;
 }
 if(wanted(19)){// Chorus, phaser and wah.
  const Notes chord{60,64,67};
  auto play=[&](std::vector<std::pair<int,int>> set,int vol=68){Rig r(1);r.l.s.vol=vol;for(auto [i,v]:set)r.l.s.mod.value[i]=v;r.on(chord);return r.run(96000);};
  const auto plain=play({});CHECK(plain==play({{ChType,1},{ChMix,100},{PhMix,100},{WaSense,100},{WaDepth,100}}));
  std::vector<std::vector<float>> seen{plain};
  const char* names[]={"Classic chorus","Super chorus","Phaser","Wah","Wah with LFO"};int at=0;
  for(auto& set:std::vector<std::vector<std::pair<int,int>>>{{{ChOn,1}},{{ChOn,1},{ChType,1}},{{PhOn,1}},{{WaOn,1}},{{WaOn,1},{WaDepth,60}}}){
   auto x=play(set);for(float v:x)CHECK(std::isfinite(v)&&std::abs(v)<=.99f);
   const double gain=20*std::log10(rms(x)/rms(plain));std::cout<<names[at++]<<": "<<gain<<" dB"<<std::endl;
   CHECK(std::abs(gain)<6);for(auto& y:seen)CHECK(difference(x.data(),y.data(),int(x.size()))>-25);seen.push_back(std::move(x));
  }
  {// With Mix at zero the chorus and the phaser leave the sound as it is.
   ModSettings s;s.value[ChOn]=s.value[PhOn]=1;s.value[ChMix]=s.value[PhMix]=0;auto one=std::make_unique<ChorusUnit>();PhaserUnit two;one->prepare(48000);two.prepare(48000);
   Random random(5);std::vector<float> l(480),r(480);
   for(int n=0;n<100;n++){for(auto* x:{&l,&r})for(float& v:*x)v=random.nextFloat()-.5f;const auto a=l,b=r;one->process(l.data(),r.data(),480,s);two.process(l.data(),r.data(),480,s);
    for(int i=0;i<480;i++)CHECK(std::abs(l[size_t(i)]-a[size_t(i)])<1.e-5f&&std::abs(r[size_t(i)]-b[size_t(i)])<1.e-5f);}
  }
  {// The super chorus is wide, and one voice more or less changes it.
   auto wide=[](int spread,int voices){ModSettings s;s.value[ChOn]=s.value[ChType]=1;s.value[ChSpread]=spread;s.value[ChVoices]=voices;auto unit=std::make_unique<ChorusUnit>();unit->prepare(48000);
    Random random(5);std::vector<float> l(480),r(480),d;for(int n=0;n<200;n++){for(int i=0;i<480;i++)l[size_t(i)]=r[size_t(i)]=random.nextFloat()-.5f;unit->process(l.data(),r.data(),480,s);for(int i=0;i<480;i++)d.push_back(l[size_t(i)]-r[size_t(i)]);}return rms(d);};
   CHECK(wide(0,6)<1.e-5);CHECK(wide(100,6)>.02);CHECK(wide(100,6)!=wide(100,5));
  }
  {// The playing opens the wah: louder is brighter. The volume knob does not change it.
   auto bright=[](float level){ModSettings s;s.value[WaOn]=1;WahUnit unit;unit.prepare(48000);Random random(5);double top=0,all=0,last=0;
    for(int i=0;i<96000;i++){double a[2];a[0]=a[1]=level*(random.nextFloat()-.5f);unit.tick(a,s);if(i>48000){top+=(a[0]-last)*(a[0]-last);all+=a[0]*a[0];}last=a[0];}return top/all;};
   const double soft=bright(.04f),loud=bright(.8f);std::cout<<"Wah brightness, soft and loud: "<<soft<<" "<<loud<<std::endl;CHECK(loud>1.5*soft);
   auto a=play({{WaOn,1}},40),b=play({{WaOn,1}},20);for(float& v:b)v*=2;CHECK(difference(a.data(),b.data(),int(a.size()))<-90);
  }
  {// Every control at both ends, all of them on, at three sample rates, with the switches moved while it plays.
   for(double sr:{44100.,48000.,96000.}){Rig r(1);r.l.prepareToPlay(sr,480);for(int i:{ChOn,PhOn,WaOn})r.l.s.mod.value[i]=1;r.on(chord);
    for(int i=0;i<modCount;i++)for(int v:{modMin(i),modMax(i),modDefault(i),i==ChOn||i==PhOn||i==WaOn?1:modDefault(i)}){r.l.s.mod.value[i]=v;for(float x:r.run(2400))CHECK(std::isfinite(x)&&std::abs(x)<=.99f);}}
  }
  {// Switching does not click: a slow sine stays smooth through every switch and type change.
   ModSettings s;auto one=std::make_unique<ChorusUnit>();PhaserUnit two;WahUnit three;one->prepare(48000);two.prepare(48000);three.prepare(48000);
   double was=0,step=0;std::vector<float> l(480),r(480);
   for(int n=0;n<400;n++){if(n%20==0){static constexpr int turn[8][2]={{ChOn,1},{ChType,1},{ChType,0},{ChOn,0},{PhOn,1},{PhOn,0},{WaOn,1},{WaOn,0}};s.value[turn[n/20%8][0]]=turn[n/20%8][1];}
    for(int i=0;i<480;i++){double a[2];a[0]=a[1]=.2*std::sin(2*MathConstants<double>::pi*110*(n*480+i)/48000.);three.tick(a,s);l[size_t(i)]=float(a[0]);r[size_t(i)]=float(a[1]);}
    two.process(l.data(),r.data(),480,s);one->process(l.data(),r.data(),480,s);for(float v:l){step=std::max(step,std::abs(v-was));was=v;}}
   std::cout<<"Largest step while switching: "<<step<<std::endl;CHECK(step<.02);
  }
  {// Stop ends them, and the switch gives the plain sound back.
   Rig r(1);r.l.s.latch=0;for(int i:{ChOn,PhOn,WaOn})r.l.s.mod.value[i]=1;r.on(chord);r.run(9600);r.off(chord);r.l.panic=true;r.run(480);CHECK(rms(r.run(48000))<1.e-6);
   Rig a(1),b(1);a.l.s.mod.value[ChOn]=a.l.s.mod.value[PhOn]=a.l.s.mod.value[WaOn]=1;a.on(chord);b.on(chord);a.run(9600);b.run(9600);
   for(int i:{ChOn,PhOn,WaOn})a.l.s.mod.value[i]=0;a.run(24000);b.run(24000);CHECK(a.run(24000)==b.run(24000));
  }
  {// Saved with the project.
   Rig a(1),b(1);for(int i=0;i<modCount;i++)a.l.s.mod.value[i]=std::min(modMax(i),i+3);
   MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);CHECK(data==again);
   for(int i=0;i<modCount;i++)CHECK(b.l.s.mod[i]==std::min(modMax(i),i+3));
  }
  std::cout<<"Modulation passed"<<std::endl;
 }
 if(wanted(20)){// The cabinet and its power chords.
  const Notes chord{60,64,67};
  {// Root and fifth only, on the low strings, with the root below.
   auto frets=[](Chord c,int g){const auto& m=instruments[g];Params p;Patch patch;patch.reset(g);p.read(patch);c.power=true;const auto grip=dsp::fingering(m,p,c);
    String t;for(int i=0;i<m.count();i++)t+=grip[i]<0?String("x"):String(grip[i]-m.tuning[i]);return t;};
   int six=-1;for(int g=0;g<modelCount&&six<0;g++)if(instruments[g].type==Mag&&instruments[g].tuning==instruments[1].tuning)six=g;CHECK(six>=0);
   const struct{Chord chord;const char* frets;} low[]={{{0,0},"x355xx"},{{7,8},"355xxx"},{{5,20},"133xxx"},{{9,1},"x02xxx"},{{0,18},"x34xxx"}};
   for(auto& x:low){const auto got=frets(x.chord,six);std::cout<<"Power chord "<<roots[x.chord.root]<<": "<<got<<std::endl;CHECK(got==x.frets);}
   for(int g=0;g<modelCount;g++)for(int r=0;r<12;r++)for(int q=0;q<34;q++){
    const auto& m=instruments[g];Params p;Patch patch;patch.reset(g);p.read(patch);
    Chord c{r,q};c.power=true;const auto grip=dsp::fingering(m,p,c);const unsigned tones=chordTones(c);unsigned seen=0;int low=999;
    CHECK(std::popcount(tones)==2&&(tones&1));
    for(int i=0;i<m.count();i++)if(grip[i]>=0){const int pc=(grip[i]-r+120)%12;CHECK(tones&(1u<<pc));seen|=1u<<pc;low=std::min(low,grip[i]);}
    CHECK(seen==tones);if(m.count()>4)CHECK(low%12==r);
   }
   CHECK(chordTones({0,3,-1,true})==129u&&chordTones({0,18,-1,true})==65u&&chordTones({0,7,-1,true})==257u);
  }
  auto play=[&](int guitar,std::vector<std::pair<int,int>> set,int vol=40){Rig r(1);r.l.s.guitar=guitar;r.l.s.vol=vol;for(auto [i,v]:set)r.l.s.cab.value[i]=v;r.on(chord);return r.run(96000);};
  for(int g=0;g<modelCount;g++)if(instruments[g].type==Mag){
   // Off means untouched, whatever its controls say.
   const auto plain=play(g,{});if(g%2)CHECK(plain==play(g,{{CbType,1},{CbGain,100},{CbThump,100},{CbLevel,100}}));
   std::vector<std::vector<float>> seen{plain};
   for(auto& set:std::vector<std::vector<std::pair<int,int>>>{{{CbOn,1}},{{CbOn,1},{CbType,1}},{{CbOn,1},{CbPower,0}}}){
    auto x=play(g,set);for(float v:x)CHECK(std::isfinite(v)&&std::abs(v)<=.99f);
    const double gain=20*std::log10(rms(x)/rms(plain));std::cout<<instruments[g].name<<" through the cabinet: "<<gain<<" dB"<<std::endl;
    CHECK(std::abs(gain)<10);for(auto& y:seen)CHECK(difference(x.data(),y.data(),int(x.size()))>-25);seen.push_back(std::move(x));
   }
  }
  auto feed=[](std::vector<std::pair<int,int>> set,double level,double& left,double& apart){
   CabSettings s;s.value[CbOn]=1;for(auto [i,v]:set)s.value[i]=v;auto unit=std::make_unique<CabUnit>();unit->prepare(48000);left=apart=0;
   for(int i=0;i<96000;i++){double a[2];a[0]=a[1]=level*std::sin(2*MathConstants<double>::pi*110*i/48000.);unit->tick(a,s);if(i>48000){left+=a[0]*a[0];apart+=(a[0]-a[1])*(a[0]-a[1]);}}
   left=std::sqrt(left/48000);apart=std::sqrt(apart/48000);};
  {// The gate shuts out what is quieter than the strings, doubling makes it wide, and more gain does not make it much louder.
   double open,shut,tame,wild,same,wide,none;
   feed({{CbGate,0}},.0005,open,none);feed({{CbGate,60}},.0005,shut,none);CHECK(open>.00005&&shut<1.e-6);
   feed({{CbWidth,0}},.05,none,same);feed({{CbWidth,100}},.05,none,wide);CHECK(same<1.e-9&&wide>.005);
   feed({{CbGain,20}},.05,tame,none);feed({{CbGain,100}},.05,wild,none);std::cout<<"Cabinet, gain 20 and 100: "<<tame<<" "<<wild<<std::endl;CHECK(wild>tame*.8&&wild<tame*8);
  }
  {// Every control at both ends, at three sample rates, with the switches moved while it plays.
   for(double sr:{44100.,48000.,96000.}){Rig r(1);r.l.prepareToPlay(sr,480);r.l.s.cab.value[CbOn]=1;r.on(chord);
    for(int i=0;i<cabCount;i++)for(int v:{0,cabMax(i),i==CbOn?1:cabDefault(i)}){r.l.s.cab.value[i]=v;for(float x:r.run(2400))CHECK(std::isfinite(x)&&std::abs(x)<=.99f);}}
  }
  {// Switching does not click: no step is much larger than those of the steady sound.
   CabSettings s;s.value[CbGain]=20;CabUnit unit;unit.prepare(48000);double was=0,steady=0,moving=0;
   for(int i=0;i<384000;i++){
    const int turn=i/19200;if(i%19200==0){if(turn%4==0)s.value[CbOn]=1;if(turn%4==1)s.value[CbType]=1;if(turn%4==2)s.value[CbType]=0;if(turn%4==3)s.value[CbOn]=0;}
    double a[2];a[0]=a[1]=.05*std::sin(2*MathConstants<double>::pi*110*i/48000.);unit.tick(a,s);auto& top=i%19200<4800?moving:steady;top=std::max(top,std::abs(a[0]-was));was=a[0];}
   std::cout<<"Largest step of the cabinet, steady and switching: "<<steady<<" "<<moving<<std::endl;CHECK(moving<1.6*steady);
  }
  {// Stop ends it, and the switch gives the plain sound back.
   Rig r(1);r.l.s.latch=0;r.l.s.cab.value[CbOn]=1;r.on(chord);r.run(9600);r.off(chord);r.l.panic=true;CHECK(rms(r.run(48000))<1.e-6);
   r.on(chord);CHECK(rms(r.run(9600))>.001);r.on({35});CHECK(rms(r.run(48000))<1.e-6);
   Rig a(1),b(1);for(auto* x:{&a,&b}){x->l.s.guitar=15;x->l.s.cab.value[CbPower]=0;}a.l.s.cab.value[CbOn]=1;a.on(chord);b.on(chord);a.run(9600);b.run(9600);
   a.l.s.cab.value[CbOn]=0;a.run(48000);b.run(48000);const auto one=a.run(24000),two=b.run(24000);CHECK(difference(one.data(),two.data(),int(one.size()))<-90);
  }
  {// Saved with the project.
   Rig a(1),b(1);for(int i=0;i<cabCount;i++)a.l.s.cab.value[i]=i<=CbPower?1-cabDefault(i):i+3;
   MemoryBlock data,again;a.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);CHECK(data==again);
   for(int i=0;i<cabCount;i++)CHECK(b.l.s.cab[i]==(i<=CbPower?1-cabDefault(i):i+3));
  }
  std::cout<<"Cabinet passed"<<std::endl;
 }
 if(wanted(21)){// The wavetable layer.
  auto mag=[](const std::vector<double>& x,double f){double re=0,im=0;const auto n=double(x.size());for(size_t i=0;i<x.size();i++){const double w=.42-.5*std::cos(dsp::twoPi*double(i)/n)+.08*std::cos(2*dsp::twoPi*double(i)/n),a=dsp::twoPi*f*double(i)/48000;re+=w*x[i]*std::cos(a);im+=w*x[i]*std::sin(a);}return std::sqrt(re*re+im*im)/n;};
  auto power=[](const std::vector<double>& x,int from,int n){double e=0;for(int i=from;i<from+n;i++)e+=x[size_t(i)]*x[size_t(i)];return std::sqrt(e/n);};
  const auto& bank=dsp::waveBank();
  {// Every table: each level is finite, closes on itself, holds nothing above its limit, and no two cancel each other.
   auto size=[&](int t,int u,double m){double e=0;for(int i=0;i<dsp::WaveBank::size;i++){const double x=(1-m)*bank.table(t,0)[i]+m*bank.table(u,0)[i];e+=x*x;}return std::sqrt(e/dsp::WaveBank::size);};
   double worst=0;for(int t=0;t<tableCount;t++){
    for(int l=0;l<dsp::WaveBank::levels;l++){const float* x=bank.table(t,l);double top=0;for(int i=0;i<=dsp::WaveBank::size;i++){CHECK(std::isfinite(x[i]));top=std::max(top,std::abs(double(x[i])));}CHECK(top>.05&&top<4&&x[0]==x[dsp::WaveBank::size]);}
    for(int u=0;u<t;u++)worst=std::max(worst,20*std::log10(std::min(size(t,u,0),size(t,u,1))/size(t,u,.5)));}
   std::cout<<"Wavetables: halfway between two tables at most "<<worst<<" dB below the quieter one"<<std::endl;CHECK(worst<2);
   for(double sr:{44100.,48000.,96000.,192000.})for(double f:{30.,110.,440.,1760.,6000.,12000.})CHECK(dsp::WaveBank::limit(dsp::WaveBank::levelFor(f,sr))*f*.25<=std::max(f,std::max(.5*sr,sr-18000.)));
  }
  auto store=std::make_unique<Settings>();auto& s=*store;auto& v=s.patches[1].value;
  auto plain=[&]{s.patches[1].reset(1);v[layerAt+WvOn]=1;v[layerAt+WvA]=v[layerAt+WvB]=0;v[layerAt+WvFall]=0;v[layerAt+WvAttack]=0;v[layerAt+WvSustain]=100;v[layerAt+WvGain]=60;for(int i:{Drift,Spread})v[i]=0;};
  auto play=[&](int from,int n,double bend=0,int up=-1){// The top string on its own. "up" is where the keys are let go.
   auto p=std::make_unique<dsp::Player>();p->prepare(1,s.patches[1],48000);p->bend=bend;Cell c;c.reset(0,104);c.val[Decay]=5000;c.val[Strings]=String1;p->strike({4,0},0,0,9,c,0,s);
   std::vector<double> x;for(int i=0;i<from+n;i++){if(i==up)p->letRing();p->tick();const auto z=p->layer();if(i>=from)x.push_back(z.l+z.r);}return x;};
  auto cents=[&](const std::vector<double>& x,double f0){double best=0,at=0;for(double c=-100;c<=100;c++){const double m=mag(x,f0*std::exp2(c/1200));if(m>best){best=m;at=c;}}return at;};
  plain();for(int octave:{-2,0,2})for(double bend:{0.,2.}){v[layerAt+WvOctave]=octave;const double off=cents(play(4800,24000,bend),dsp::hz(64+12*octave+bend));std::cout<<"Layer octave "<<octave<<" bend "<<bend<<": "<<off<<" cents"<<std::endl;CHECK(std::abs(off)<=2);}
  {// A saw two octaves up: what is not a harmonic has folded over.
   plain();v[layerAt+WvA]=v[layerAt+WvB]=2;v[layerAt+WvOctave]=2;const auto x=play(4800,24000);const double f0=dsp::hz(88),top=mag(x,f0);double worst=0;
   for(double f=200;f<16000;f+=11){const double k=f/f0;if(std::abs(k-std::round(k))*f0>40)worst=std::max(worst,mag(x,f)/top);}std::cout<<"Layer, loudest folded part "<<20*std::log10(worst)<<" dB"<<std::endl;CHECK(worst<.001);
  }
  {// Morph fall starts at A and ends at B. Without it the knob stands still.
   plain();v[layerAt+WvA]=2;v[layerAt+WvFall]=80;const double f=dsp::hz(64);const auto x=play(0,60000);auto third=[&](int at){const std::vector<double> w(x.begin()+at,x.begin()+at+2400);return mag(w,3*f)/mag(w,f);};
   std::cout<<"Morph fall, third harmonic "<<third(0)<<" "<<third(50000)<<std::endl;CHECK(third(0)>.1&&third(50000)<.002);
   v[layerAt+WvFall]=0;v[layerAt+WvMorph]=50;const auto y=play(4800,24000);const double half=mag(y,3*f)/mag(y,f);CHECK(half>.05&&half<.3);
  }
  {// The envelope: a held note stays, a released one goes down in a straight line and ends in its time.
   plain();v[layerAt+WvRelease]=67;const int length=int(48*layerTime(WvRelease,67));const auto x=play(0,24000+length+9600,0,24000);
   CHECK(std::abs(20*std::log10(power(x,20000,2400)/power(x,9600,2400)))<.2);
   const double start=power(x,22000,1600),early=power(x,24000+length/5,1200),half=power(x,24000+length/2-600,1200),late=power(x,24000+4*length/5,1200);std::cout<<"Release after a fifth, a half and four fifths: "<<20*std::log10(early/start)<<" "<<20*std::log10(half/start)<<" "<<20*std::log10(late/start)<<" dB"<<std::endl;
   CHECK(std::abs(early/start-.79)<.03&&std::abs(half/start-.5)<.03&&std::abs(late/start-.19)<.03);
   {// The bell of 0, and half way between the two.
    v[RingShape]=0;const auto bell=play(0,24000+length+9600,0,24000);const double a=power(bell,24000+length/5,1200)/start,b=power(bell,24000+4*length/5,1200)/start;CHECK(a<.45&&a>.15&&b<.03&&b>.0005&&power(bell,24000+length+3000,4800)<1.e-9);
    v[RingShape]=50;const auto mid=play(0,24000+length+9600,0,24000);CHECK(std::abs(power(mid,24000+length/2-600,1200)/start-.27)<.03&&power(mid,24000+length+3000,4800)<1.e-9);v[RingShape]=100;
   }CHECK(power(x,24000+length+3000,4800)<1.e-9);
   v[layerAt+WvSustain]=0;v[layerAt+WvDecay]=50;const auto y=play(0,48000);CHECK(power(y,1000,2000)>20*power(y,12000,2000)&&power(y,40000,4800)<1.e-9);
   v[layerAt+WvAttack]=70;v[layerAt+WvSustain]=100;const auto z=play(0,48000);CHECK(power(z,0,480)<.3*power(z,40000,480));
  }
  {// The next chord bends the line into a bell that ends at the same moment.
   dsp::WaveEnvelope e;e.on(.001,48000);for(int i=0;i<4800;i++)e.next(.01,1,48000);const double top=e.level;e.off(1,48000,1);
   for(int i=0;i<12000;i++)e.next(.01,1,48000);CHECK(std::abs(e.level/top-.75)<.001);e.off(5,48000,0);const double before=e.level;e.leave(5,48000);e.leave(5,48000);
   double step=0,old=before;int n=0;while(e.stage!=dsp::WaveEnvelope::Idle&&n<99999){const double x=e.next(.01,1,48000);step=std::max(step,old-x);old=x;if(++n==3600)CHECK(std::abs(x/before-.548)<.01);}
   CHECK(std::abs(n-36000)<3&&step<.001);
   // In the player: the old note under a new chord, against the same note left alone.
   plain();v[layerAt+WvRelease]=67;const int length=int(48*layerTime(WvRelease,67));
   auto old64=[&](bool change){auto p=std::make_unique<dsp::Player>();p->prepare(1,s.patches[1],48000);Cell c;c.reset(0,104);c.val[Decay]=5000;c.val[Strings]=String1;p->strike({4,0},0,0,9,c,0,s);
    std::vector<double> x;for(int i=0;i<24000+length/2+9600;i++){if(i==24000){p->letRing();if(change)p->strike({7,0},0,1,10,c,0,s);}p->tick();const auto z=p->layer();if(i>=24000+length/2)x.push_back(z.l+z.r);}return mag(x,dsp::hz(64));};
   const double alone=old64(false),under=old64(true);std::cout<<"An old note under a new chord: "<<20*std::log10(under/alone)<<" dB"<<std::endl;CHECK(alone>0&&under<.4*alone);
  }
  {// The filter closes, and its envelope opens it for every stroke.
   plain();v[layerAt+WvA]=v[layerAt+WvB]=2;const double f=dsp::hz(64);auto ratio=[&](int from){const auto x=play(from,4800);return mag(x,6*f)/mag(x,f);};const double open=ratio(9600);
   v[layerAt+WvFilter]=1;v[layerAt+WvCutoff]=40;const double shut=ratio(9600);v[layerAt+WvAmount]=80;v[layerAt+WvFDecay]=50;const double hit=ratio(0),after=ratio(38400);
   std::cout<<"Layer filter, open "<<open<<" shut "<<shut<<" stroke "<<hit<<" later "<<after<<std::endl;CHECK(shut<.2*open&&hit>3*after);
  }
  {// Turned off or down it leaves the strings exactly as they were, and moving its knobs does not click.
   Rig a(2),b(2);for(auto* r:{&a,&b})r->l.s.guitar=1;b.l.s.patches[1].value[layerAt+WvOn]=1;b.l.s.patches[1].value[layerAt+WvGain]=0;
   a.on({60,64,67});b.on({60,64,67});const auto one=a.run(96000),two=b.run(96000);CHECK(difference(one.data(),two.data(),int(one.size()))<-90);
   std::vector<double> against;for(int g=0;g<modelCount;g++){// How loud it is beside the strings at 0 dB, on every instrument.
    Rig x(2),y(2);for(auto* r:{&x,&y})r->l.s.guitar=g;y.l.s.patches[g].value[layerAt+WvOn]=1;x.on({60,64,67});y.on({60,64,67});const auto alone=x.run(96000),both=y.run(96000);std::vector<float> layer(alone.size());for(size_t i=0;i<layer.size();i++)layer[i]=both[i]-alone[i];
    const double d=20*std::log10(rms(layer)/rms(alone));float top=0;for(float z:both)top=std::max(top,std::abs(z));against.push_back(d);std::cout<<"Layer against "<<instruments[g].name<<": "<<d<<" dB, peak together "<<top<<std::endl;CHECK(std::abs(d)<9);}
   std::sort(against.begin(),against.end());const double middle=.5*(against[modelCount/2-1]+against[modelCount/2]);std::cout<<"Layer, middle of all instruments: "<<middle<<" dB"<<std::endl;CHECK(std::abs(middle)<1);
  }
  {// Stop, a muted string, and keys up.
   plain();for(int i=0;i<6;i++)v[lane(i,Mute)]=1;auto p=std::make_unique<dsp::Player>();p->prepare(1,s.patches[1],48000);Cell c;c.reset(0,104);p->strike({0,0},0,0,9,c,0,s);CHECK(!p->wave.busy());
   Rig r(2);r.l.s.latch=0;auto& own=r.l.s.patches[1].value;r.l.s.guitar=1;own[layerAt+WvOn]=1;own[layerAt+WvSustain]=100;own[layerAt+WvRelease]=100;r.on({60,64,67});r.run(9600);r.off({60,64,67});CHECK(rms(r.run(9600))>1.e-4);CHECK(r.l.getTailLengthSeconds()>=10);
   r.l.panic=true;r.run(480);CHECK(rms(r.run(48000))<1.e-6);
  }
  {// Every control at both ends and at random, on all instruments, at three sample rates.
   Random random(5);for(double sr:{44100.,96000.,192000.}){Rig r(2);r.l.prepareToPlay(sr,480);r.on({60,64,67});
    for(int trial=0;trial<90;trial++){const int g=trial%modelCount;r.l.s.guitar=g;for(int i=0;i<wvCount;i++)r.l.s.patches[g].value[layerAt+i]=i==WvOn?1:trial<30?layerMin(i):trial<60?layerMax(i):layerMin(i)+random.nextInt(layerMax(i)-layerMin(i)+1);
     if(trial>=60)r.l.s.patches[g].value[layerAt+WvFilter]=trial%18;for(float x:r.run(9600))CHECK(std::isfinite(x)&&std::abs(x)<=.99f);}}
  }
  std::cout<<"Wavetable layer passed"<<std::endl;
 }
 if(wanted(22)){// Time signatures.
  for(int bar=0;bar<maxBars;bar++)for(int i=0;i<mostSteps;i++){const int at=spot(bar,i);CHECK(at>=0&&at<cellCount&&barOf(at)==bar&&stepOf(at)==i&&(i>=steps||at==bar*steps+i));}
  int kinds=0;std::vector<Meter> all;
  for(int bottom:{2,4,8,16})for(int top=0;top<=20;top++){const Meter m{top,bottom},n=Meter::fit(top,bottom);CHECK(n.valid()&&(!m.valid()||m==n));if(!m.valid())continue;++kinds;all.push_back(m);CHECK(m.steps()>=8&&m.steps()<=mostSteps&&m.beats()*m.beat()==m.steps());}
  CHECK((Meter{4,4}.strong(16)&&!Meter{3,4}.strong(16)&&!Meter{6,8}.strong(12)&&Meter{12,8}.strong(24)&&Meter{12,8}.beat()==12&&Meter{7,8}.beat()==4));
  CHECK((Meter::read("6/8")==Meter{6,8}&&Meter::read("x")==Meter{}&&Meter::read("5/3")==Meter{}&&!Meter{17,16}.valid()&&!Meter{1,8}.valid()));
  // The order of steps never changes, whatever the swing.
  for(auto& m:all)for(bool fine:{false,true})for(int swing:{0,67,100})for(int i=1;i<=m.steps()*24;i++){
   auto delay=[&](int n){return n+stepDelay(uint32_t(n),n%m.steps(),m,swing,fine,100,90.);};CHECK(delay(i)>delay(i-1));}
  // Every bar has its true length: at 120 BPM a step lasts 3000 samples.
  for(auto& m:all)for(int mode=0;mode<3;mode++){// With the song, on press, and with its own tempo.
   Rig r(2);if(mode)r.l.s.latch=0;if(mode==2){r.l.s.sync=0;r.l.s.bpm=120;}
   const int style=r.l.s.style;r.l.s.setMeter(style,m);r.clear();const int size=m.steps(),length=size*3000;
   r.main().grid[0][spot(0,0)].reset(0,100);r.main().grid[1][spot(0,size-1)].reset(1,100);
   r.on({48,52,55});CHECK(r.l.hits==1&&r.l.cursor==0);r.run(length-3000-480-4);CHECK(r.l.hits==1);r.run(8);CHECK(r.l.hits==2&&r.l.cursor==size-1);
   r.run(3000-8);CHECK(r.l.hits==2);r.run(8);CHECK(r.l.hits==3&&r.l.cursor==0);if(size<=32){r.run(4*length-8);CHECK(r.l.hits==10);}
  }
  {// Four bars of 7/8, and a song position in the middle of them.
   Rig r(2);const int style=r.l.s.style;r.l.s.setMeter(style,{7,8});r.clear();r.main().length=4;r.main().grid[0][spot(3,27)].reset(0,100);
   r.ppq=14+3*3.5+3;r.on({48,52,55});CHECK(r.l.cursorBar==3&&r.l.cursor==24&&r.l.hits==0);r.run(3000*3);CHECK(r.l.hits==1&&r.l.cursor==27);
   // A change on the way keeps playing, and nothing gets lost.
   for(Meter m:{Meter{3,4},Meter{15,8},Meter{2,4},Meter{7,8}}){r.l.s.setMeter(style,m);r.run(20000);CHECK(r.l.cursor<m.steps());}
   CHECK(r.main().grid[0][spot(3,27)][Velocity]==100);
  }
  {// A song in 3/4 whose bars begin a beat late, as after a bar of 4/4.
   Rig r(2);const int style=r.l.s.style;r.l.s.setMeter(style,{3,4});r.clear();r.main().grid[0][0].reset(0,100);r.clock.info.setTimeSignature(AudioPlayHead::TimeSignature{3,4});r.clock.info.setPpqPositionOfLastBarStart(4.);
   r.ppq=4;r.on({48,52,55});CHECK(r.l.hits==1&&r.l.cursor==0);r.run(72000-480-4);CHECK(r.l.hits==1);r.run(8);CHECK(r.l.hits==2);
   // Another time signature in the song leaves the bars where the style has them.
   Rig q(2);q.l.s.setMeter(q.l.s.style,{3,4});q.clear();q.main().grid[0][0].reset(0,100);q.clock.info.setTimeSignature(AudioPlayHead::TimeSignature{4,4});q.clock.info.setPpqPositionOfLastBarStart(4.);
   q.ppq=4;q.on({48,52,55});CHECK(q.l.hits==0&&q.l.cursor==8);
  }
  {// Triplets stand on two thirds of the beat.
   Rig r(2);r.clear();r.main().feel=68;r.main().grid[0][4].reset(0,100);r.on({48,52,55});r.run(16000-480-60);CHECK(r.l.hits==0);r.run(120);CHECK(r.l.hits==1);
  }
  {// The state. A project that does not need it keeps the older kind.
   Rig a(2),b(2);MemoryBlock data,again;a.l.s.even(0);a.l.getStateInformation(data);auto kind=[](const MemoryBlock& m){int k=0;m.copyTo(&k,0,4);return k;};CHECK(kind(data)<0x46534c3e);
   a.l.s.setMeter(3,{5,4});a.l.s.setMeter(12,{12,8});auto& p=a.l.s.patterns[12][2][0];p.resize(4);p.grid[3][spot(2,40)].reset(3,71);p.line[BendLine][point(1,170)]=-90;a.l.s.patterns[5][0][1].feel=161;for(int id:{5,12})a.l.s.even(id);
   a.l.getStateInformation(data);CHECK(kind(data)==0x46534c3e);b.l.s.setMeter(7,{2,4});b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);
   auto& q=b.l.s.patterns[12][2][0];CHECK(data==again&&q.sameHits(p)&&q.grid[3][spot(2,40)][Velocity]==71&&q.line[BendLine][point(1,170)]==-90&&b.l.s.patterns[5][0][1].feel==161);
   CHECK((b.l.s.meter(3)==Meter{5,4}&&b.l.s.meter(12)==Meter{12,8}&&b.l.s.meter(7)==Meter{}));
   const auto part=PartFile::encode(a.l.s,12,2);CHECK(PartFile::apply(b.l.s,20,1,part)&&b.l.s.patterns[20][1][0].sameHits(p));
   for(size_t n=0;n<part.getSize();n+=n<64?1:61){auto cut=part;cut.setSize(n);CHECK(!PartFile::apply(b.l.s,20,1,cut));}
   Random random(11);for(int n=0;n<250;n++){auto bad=data;for(int j=0;j<4;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));b.l.setStateInformation(bad.getData(),int(bad.getSize()));for(int id=0;id<Library::capacity;id++)CHECK(b.l.s.meter(id).valid());}
   Rig plain(2);plain.l.getStateInformation(data);b.l.setStateInformation(data.getData(),int(data.getSize()));CHECK(b.l.s.meter(3)==Meter{});
  }
  {// The division of the beat: where the steps of a quarter are played, in quarters.
   auto place=[](int x,int feel){const bool own=feel>0&&feel!=quintuplets,six=feel>=128;return (x+stepDelay(uint32_t(x+8),x+8,{},own?feel-(six?128:1):0,six,0,1,feel==quintuplets))/8.;};
   for(int n=0;n<5;n++)CHECK(std::abs(place(std::array{0,1,3,4,6}[size_t(n)],quintuplets)-n/5.)<1.e-9);
   CHECK(std::abs(place(4,68)-2/3.)<.002&&std::abs(place(4,45)-.61)<.002&&place(4,1)==.5&&std::abs(place(2,195)-1/3.)<.002&&place(4,195)==.5);
   for(int feel:{0,1,45,68,101,161,228,quintuplets}){CHECK(validFeel(feel));for(int loose:{0,100})for(int i=1;i<512;i++){auto at=[&](int n){const bool own=feel>0&&feel!=quintuplets,six=feel>=128;return n+stepDelay(uint32_t(n),n%32,{},own?feel-(six?128:1):0,six,loose,90,feel==quintuplets);};CHECK(at(i)>at(i-1));}}
   CHECK(!validFeel(102)&&!validFeel(-1)&&!validFeel(229)&&!validFeel(256));
  }
  {// Eight bars. The last one is heard, comes back after sixteen, and is saved.
   Rig r(2);r.clear();auto& p=r.main();p.grid[0][0].reset(0,100);for(int n:{2,4,8})p.resize(n);CHECK(p.length==8&&!p.empty(7)&&p.wide());
   for(int bar=0;bar<8;bar++)CHECK(p.grid[0][spot(bar,0)][Velocity]==100);for(int bar=0;bar<7;bar++)p.grid[0][spot(bar,0)].val[Velocity]=0;
   r.on({48,52,55});r.run(96000*7-480-4);CHECK(r.l.hits==0);r.run(8);CHECK(r.l.hits==1&&r.l.cursorBar==7);r.run(96000*8-8);CHECK(r.l.hits==1);r.run(8);CHECK(r.l.hits==2);
   p.line[BendLine][point(6,100)]=77;CHECK(!p.flat(BendLine,6)&&p.flat(BendLine,2));
   MemoryBlock data,again;Rig q(2);r.l.getStateInformation(data);q.l.setStateInformation(data.getData(),int(data.getSize()));q.l.getStateInformation(again);CHECK(data==again&&q.main().sameHits(p)&&q.main().length==8);
   const auto part=PartFile::encode(r.l.s,0,0);CHECK(PartFile::apply(q.l.s,9,3,part)&&q.l.s.patterns[9][3][0].sameHits(p));
   // Longer bars need the same place, so they get four bars and none of the others.
   q.l.s.setMeter(7,{12,8});CHECK(PartFile::apply(q.l.s,7,0,part));auto& w=q.l.s.patterns[7][0][0];CHECK(w.length==4&&w.flat(BendLine));for(auto& row:w.grid)for(int i=cycleSteps;i<cellCount;i++)CHECK(!row[i][Velocity]);
   p.resize(1);CHECK(p.length==1&&!p.wide()&&p.flat(BendLine));
   // The longer meter cannot be combined with eight bars of a loaded style either.
   if(library().has(69)){q.l.s.select(69);CHECK(q.l.s.full(69));q.l.s.setMeter(69,{12,8});CHECK(!q.l.s.full(69)&&q.l.s.forStyle(69,0)[0].length==4);
    Rig t(2);t.l.s.setMeter(69,{12,8});t.l.s.select(69);CHECK(!t.l.s.full(69));auto& row=t.l.s.forStyle(69,0)[0];for(int k=0;k<7;k++)row.resetRow(69,0,k,false);for(auto& r2:row.grid)for(int i=cycleSteps;i<cellCount;i++)CHECK(!r2[i][Velocity]);}
   Pattern one,all;one.restore(0,0,false);one.resize(8);for(int k=0;k<7;k++)for(int bar=0;bar<8;bar++)one.resetRow(0,0,k,false,currentSet,bar);all.restore(0,0,false);const int own=all.length;for(int k=0;k<7;k++)for(int bar=0;bar<8;bar++)for(int i=0;i<steps;i++)CHECK(one.grid[k][spot(bar,i)][Velocity]==all.grid[k][spot(bar%own,i)][Velocity]);
  }
  {// A bank made up for this: five notes to a beat over eight bars, 12/8, 3/8 and plain.
   auto make=[](bool now){MemoryBlock bank;MemoryOutputStream out(bank,false);auto name=[&](const char* s){out.write(s,std::strlen(s)+1);};name(now?"Fanan097":"Fanan096");out.writeShort(Library::local);
    for(int id=0;id<Library::local;id++){name("Style");name("Test");name(now&&id==1?"12/8":now&&id==2?"3/8":"4/4");out.writeShort(100);
     for(int p=0;p<7;p++)for(int f=0;f<2;f++){const int bars=f||!now?1:id==1?2:8,size=!now?32:id==1?48:id==2?12:32;out.writeByte(char(bars));if(now)out.writeByte(char(id==0?quintuplets:0));out.writeShort(short(bars*2));
      for(int b=0;b<bars;b++)for(int i:{0,size-1}){if(now)out.writeShort(short(spot(b,i)));else out.writeByte(char(spot(b,i)));out.writeByte(1);out.writeByte(3);out.writeByte(char(now?90:50));out.writeShort(300);}}}
    out.flush();return bank;};
   const auto bank=make(true),old=make(false);auto lib=std::make_unique<Library>();CHECK(lib->read(bank.getData(),bank.getSize(),Library::local)&&lib->size()==styleCount+Library::local);
   auto& e=(*lib)[styleCount];CHECK(e.parts[0][0].bars==8&&e.parts[0][0].feel==quintuplets&&e.parts[0][0].hits.back().at==255&&e.before.empty());
   CHECK(((*lib)[styleCount+1].time==Meter{12,8})&&(*lib)[styleCount+1].parts[6][0].hits.back().at==spot(1,47)&&((*lib)[styleCount+2].time==Meter{3,8})&&(*lib)[styleCount+2].meter=="3/8");
   CHECK(lib->remember(old.getData(),old.getSize(),Library::local)&&e.before.size()==14&&e.before[0].hits[0].velocity==50&&e.parts[0][0].hits[0].velocity==90);
   auto other=std::make_unique<Library>();CHECK(other->read(old.getData(),old.getSize(),Library::local)&&(*other)[styleCount].parts[0][0].bars==1);
   for(size_t n=0;n<bank.getSize();n+=n<200?1:997){auto cut=std::make_unique<Library>();CHECK(!cut->read(bank.getData(),n,Library::local)&&cut->size()==styleCount);}
   Random random(4);for(int n=0;n<300;n++){auto bad=bank;for(int j=0;j<3;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));auto x=std::make_unique<Library>();if(x->read(bad.getData(),bad.getSize(),Library::local))for(auto& s:x->entries)for(auto& part:s.parts)for(auto& c:part)for(auto& h:c.hits)CHECK(h.at>=0&&h.at<cellCount&&h.row<7&&stepOf(h.at,c.bars)<s.time.steps());}
  }
  std::cout<<kinds<<" time signatures passed"<<std::endl;
 }
 if(wanted(23))
#include "StrengthChecks.inc"
 if(wanted(24))
#include "NoteChecks.inc"
 if(wanted(25)){
#include "BalanceChecks.inc"
 }
 if(wanted(26))
#include "HostChecks.inc"
 std::cout<<"SEQUENCER CHECKS PASSED"<<std::endl;return 0;
}
