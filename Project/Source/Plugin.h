#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Player.h"
#include "PickFiles.h"
#include "StyleSounds.h"
#include "Registration.h"
namespace live {
// Everything a guitar is: one instrument's own controls, its wavetable layer and pick
// design. A whole one, as styles bring it, also has the Performance knobs and the
// effects. No sound ever changes the sequencer, the keyboard split or another instrument.
struct SoundFile {
 // The latest kind is only written when the sound has a level of its own.
 static constexpr int levelMagic=0x38504c46,wholeMagic=0x37504c46,handMagic=0x36504c46,pickMagic=0x35504c46,magic=0x34504c46,thirdMagic=0x33504c46,secondMagic=0x32504c46,firstMagic=0x31504c46;
 // Seven knobs, without the swing that belongs to the rhythm, then the effects and the level.
 static constexpr int knobs=7,stageCount=knobs+reverbCount+delayCount+modCount+cabCount+1,levelAt=stageCount-1;
 static constexpr int bytes=8+controls*2+128+16*contactFrames*2+stageCount*2+4;
 // A release shape below 100 follows at the very end, behind this mark. The three oldest
 // kinds never have one.
 static constexpr int shapeMark=0x5352,attackMark=0x4741;
 using Stage=std::array<int,stageCount>;
 struct Range{int least,most,usual;};
 static constexpr Range range(int i){
  if(i==levelAt)return {-Settings::mostLevel,Settings::mostLevel,0};
  if(i<knobs)return {0,100,initKnob[i<KnSwing?i:i+1]};
  i-=knobs;if(i<reverbCount)return {0,reverbMax(i),reverbDefault(i)};
  i-=reverbCount;if(i<delayCount)return {delayMin(i),delayMax(i),delayDefault(i)};
  i-=delayCount;if(i<modCount)return {modMin(i),modMax(i),modDefault(i)};
  i-=modCount;return {0,cabMax(i),cabDefault(i)};
 }
 static constexpr int place(int unit,int control){
  return unit==OnKnobs?(control<KnSwing?control:control-1):knobs+(unit>OnReverb?reverbCount:0)+(unit>OnDelay?delayCount:0)+(unit>OnMod?modCount:0)+control;
 }
 static std::atomic<int>& on(Settings& s,int i){
  if(i==levelAt)return s.level;
  if(i<knobs)return s.knob[i<KnSwing?i:i+1];
  i-=knobs;if(i<reverbCount)return s.reverb.value[i];
  i-=reverbCount;if(i<delayCount)return s.delay.value[i];
  i-=delayCount;if(i<modCount)return s.mod.value[i];
  return s.cab.value[i-modCount];
 }
 // How many values of the instrument a file of each kind holds, 0 if it is none.
 static constexpr int count(int kind){return kind==magic||kind==pickMagic||kind==handMagic||kind==wholeMagic||kind==levelMagic?controls:kind==thirdMagic?plainControls:kind==secondMagic||kind==firstMagic?oldControls:0;}
 static juce::MemoryBlock write(int g,const Patch& patch,const PickPatch& pick,const Stage* stage=nullptr){
  juce::MemoryBlock data;
  {
   juce::MemoryOutputStream out(data,false);
   const bool hands=stage||pick.hasHand(),has=hands||pick.custom();out.writeInt(stage?((*stage)[levelAt]?levelMagic:wholeMagic):hands?handMagic:has?pickMagic:magic);out.writeInt(g);
   for(int i=0;i<controls;i++)out.writeShort(short(patch[i]));
   if(has)PickFiles::write(out,pick,hands);
   if(stage)for(int i=0;i<stageCount;i++)if(i!=levelAt||(*stage)[levelAt])out.writeShort(short((*stage)[size_t(i)]));
   // An optional four-byte suffix. Keep the original layout at neutral.
   if(const int edge=patch[Aggression]){
    out.writeShort(attackMark);out.writeByte(char(patch[RingShape]));out.writeByte(char(edge+100));
   }else if(patch[RingShape]!=100){out.writeShort(shapeMark);out.writeShort(short(patch[RingShape]));}
  }
  return data;
 }
 // An instrument alone, and the one in use with all that is around it.
 static juce::MemoryBlock encode(const Settings& s,int g){return write(g,s.patches[g],s.picks[g]);}
 static juce::MemoryBlock whole(const Settings& s){
  Stage stage{};for(int i=0;i<stageCount;i++)stage[size_t(i)]=on(const_cast<Settings&>(s),i);
  const int g=s.guitar;return write(g,s.patches[g],s.picks[g],&stage);
 }
 // What a file says. The pick design stays in the file until it is wanted.
 struct Content{int guitar=0,values[allControls]{};Stage stage{};bool whole=false,hands=false,picked=false;juce::int64 picks=0;};
 static bool check(const juce::MemoryBlock& data,Content& c){
  if(data.getSize()<8||data.getSize()>size_t(bytes))return false;
  juce::MemoryInputStream in(data,false);
  const int kind=in.readInt();const bool old=kind==secondMagic||kind==firstMagic;
  const int stored=count(kind);if(!stored||data.getSize()<size_t(8+stored*2))return false;
  const int g=c.guitar=in.readInt();if(g<0||g>=modelCount)return false;
  for(int i=0;i<allControls;i++)c.values[i]=factory(g,i);
  for(int n=0;n<stored;n++){
   const int i=old?fromOld(n):n;c.values[i]=in.readShort();
   if(c.values[i]<minimum(i)||c.values[i]>maximum(i))return false;
  }
  if(kind==firstMagic)for(int i=0;i<controls;i++)c.values[i]=modernize(g,i,c.values[i]);
  c.picks=in.getPosition();c.whole=kind==wholeMagic||kind==levelMagic;c.hands=c.whole||kind==handMagic;c.picked=c.hands||kind==pickMagic;
  if(c.picked&&!PickFiles::read(in,nullptr,c.hands))return false;
  const int has=kind==levelMagic?stageCount:c.whole?levelAt:0;
  const bool shaped=count(kind)==controls&&in.getNumBytesRemaining()==2*has+4;
  if(c.whole){
   c.stage[levelAt]=0;if(!shaped&&in.getNumBytesRemaining()!=2*has)return false;
   for(int i=0;i<has;i++){const Range r=range(i);const int v=c.stage[size_t(i)]=in.readShort();if(v<r.least||v>r.most)return false;}
  }
  if(shaped){
   const int mark=in.readShort();
   if(mark==attackMark){
    const int shape=int(juce::uint8(in.readByte())),edge=int(juce::uint8(in.readByte()))-100;
    if(shape>100||edge==0||edge>100)return false;
    c.values[RingShape]=shape;c.values[Aggression]=edge;
   }else{
    if(mark!=shapeMark)return false;
    const int v=c.values[RingShape]=in.readShort();if(v<0||v>=100)return false;
   }
  }
  return in.getNumBytesRemaining()==0;
 }
 static void fill(const juce::MemoryBlock& data,const Content& c,Patch& patch,PickPatch& pick){
  if(c.picked){juce::MemoryInputStream in(data,false);in.setPosition(c.picks);PickFiles::read(in,&pick,c.hands);}else pick.reset();
  for(int i=0;i<allControls;i++)patch.value[i]=c.values[i];
 }
 static bool apply(Settings& s,const juce::MemoryBlock& data){
  Content c;if(!check(data,c))return false;
  fill(data,c,s.patches[c.guitar],s.picks[c.guitar]);
  if(c.whole)for(int i=0;i<stageCount;i++)on(s,i)=c.stage[size_t(i)];
  s.guitar=c.guitar;return true;
 }
};
// One Part with its fill: bars, hits and drawn lines, for use in any style.
struct PartFile {
 // The last kind is only written for Parts that the one before has no place for.
 static constexpr int oldMagic=0x31545046,magic=0x32545046,wideMagic=0x33545046,handMagic=0x34545046,strengthMagic=0x35545046,most=1<<17;
 static juce::MemoryBlock encode(const Settings&,int style,int part);
 static bool apply(Settings&,int style,int part,const juce::MemoryBlock&);
};
// A whole style with its name, tempo, swing, time signature and the seven Parts
// with their fills. The files in the folder are the User genre.
struct StyleFile {
 // The preset files of the built-in styles also have the number of the style. They and
 // the last kind have the strengths of the strings. The first one, from 0.10.1, is still
 // written for styles that need none.
 static constexpr int magic=0x31545346,presetMagic=0x32545346,strengthMagic=0x33545346,most=1<<20;
 static juce::File folder();
 static juce::File file(const juce::String& name){return folder().getChildFile(name+".fstyle");}
 // Its guitar has a file of its own with the same name, in the folder for guitars.
 static juce::File sound(const juce::String& name);
 // The guitar that belongs to a style file anywhere: right beside it, or in the folder
 // for guitars next to the one it is in.
 static juce::File partner(const juce::File& style);
 // Names double as file names. Empty if nothing usable is left.
 static juce::String tidy(const juce::String& name){return juce::File::createLegalFileName(name.trim()).substring(0,40).trim().trimCharactersAtEnd(". ");}
 static juce::MemoryBlock encode(const Settings&,int id,const Settings::Own&);
 // Checks everything first. With no place to go it does only that.
 static bool read(const juce::MemoryBlock&,Settings::Own&,Meter&,Settings::Extra* to=nullptr);
 // The same style under another name, and without a number.
 static juce::MemoryBlock rename(const juce::MemoryBlock&,const Settings::Own&,const juce::String& name);
 // The number of the own style with a name, or -1. Capitals make no difference.
 static int named(const Settings&,const juce::String& name);
 // Looks for files that came or went.
 static void scan(Settings&);
 // The same for one style that is about to be chosen, so that its rhythm is as new as
 // its guitar, which always comes from the file.
 static void refresh(Settings&,int id);
 // These give the number of the style, or -1 if it did not work. The guitar of the
 // style is saved along with it.
 static int save(Settings&,int id);
 static int saveAs(Settings&,int from,const juce::String& name);
 static int bring(Settings&,const juce::MemoryBlock&,const juce::MemoryBlock& guitar={});
 // An empty style to start with. It has the tempo and time signature of the one before.
 static int blank(Settings&);
 // The file of a built-in style that the user saved over, in "Styles" below its genre.
 static juce::File builtIn(int id);
 // Saves the built-in style in use in its place, with its guitar. As it came it needs no
 // file. "revert" takes the saved version away and brings the original back.
 static bool keep(Settings&);
 static bool revert(Settings&);
 // For projects: which own styles to keep in them, and how they come back.
 static std::vector<std::pair<int,juce::MemoryBlock>> kept(const Settings&);
 static void rewind(Settings&);
 static int recall(Settings&,const juce::MemoryBlock&);
private:
 static int vacant(Settings&);
 static juce::String unused(const Settings&,const juce::String& name);
 static void put(Settings&,int id,const Settings::Own&,const Meter&,const juce::MemoryBlock&);
};
// The guitar that comes with each style. All of them are in one folder, the own styles
// under "User" and the built-in ones under their genre, but those only if the user saved
// another guitar for them. Otherwise it comes from the preset files, and without them
// from StyleSounds.h. What was changed and not saved stays in the project.
struct StyleSound {
 static juce::File folder();
 static juce::File file(const Settings&,int id);
 // As a built-in style came: its preset file, or what StyleSounds.h makes of the default
 // sound of the instrument.
 static juce::MemoryBlock original(int id);
 // As it was saved, or as it was made. Empty if an own style has none.
 static juce::MemoryBlock stored(const Settings&,int id);
 // With the changes in this project.
 static juce::MemoryBlock of(const Settings&,int id);
 // Its instrument, or -1.
 static int guitar(const Settings&,int id);
 // Chosen from the list, a style brings its guitar. The one before keeps its changes.
 static void choose(Settings&,int id);
 static void leave(Settings&);
 static void forget(Settings&,int id);
 // Saves the guitar in use for the built-in style in use.
 static bool keep(Settings&);
};
// The files that the installer brings, one folder for each kind:
//   Styles/<genre>/<name>.fstyle        the rhythms
//   Style sounds/<genre>/<name>.fpluck  the guitars of the styles
//   Default sounds/<number> <name>.fpluck  the instruments as a new instance has them
// They are for everybody who uses the computer and are never written by the plugin. What
// the user saves goes to the folders above and has priority. Without these files the
// plugin plays the same styles from its own copy.
struct Presets {
 static inline juce::File elsewhere;
 static juce::File root();
 static juce::File style(int id){return root().getChildFile("Styles").getChildFile(place(id)+".fstyle");}
 static juce::File guitar(int id){return root().getChildFile("Style sounds").getChildFile(place(id)+".fpluck");}
 static juce::File sound(int g){return root().getChildFile("Default sounds").getChildFile(name(g));}
 // The name of a built-in style below such a folder, and that of an instrument.
 static juce::String place(int id){return library().shelf(id)+"/"+StyleFile::tidy(library()[id].name);}
 static juce::String name(int g){return juce::String(g+1).paddedLeft('0',2)+" "+instruments[g].name+".fpluck";}
 // Puts the rhythms into a library.
 static void read(Library&,const juce::File& from);
};
// The user's own starting point. Every instrument can have a sound that new
// instances begin with, and the one saved last is the instrument they open.
struct Defaults {
 // Tests point this at a folder of their own.
 static inline juce::File elsewhere;
 static juce::File folder(){
  return elsewhere!=juce::File()?elsewhere:juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Fanan").getChildFile("Strum Live").getChildFile("Default sounds");
 }
 static juce::File sound(int g){return folder().getChildFile(Presets::name(g));}
 // The user's sound for an instrument, or the one that was installed. False if there is none.
 static bool find(int g,juce::MemoryBlock& data,SoundFile::Content& c){
  for(const auto& file:{sound(g),Presets::sound(g)}){
   data.reset();if(file.existsAsFile()&&file.getSize()<=SoundFile::bytes&&file.loadFileAsData(data)&&SoundFile::check(data,c)&&c.guitar==g)return true;
  }
  return false;
 }
 static juce::File first(){return folder().getChildFile("First instrument.txt");}
 // The window opens as large as the user left it, in percent of its usual size.
 static constexpr int leastSize=50,usualSize=100,mostSize=225;
 static juce::File size(){return (elsewhere!=juce::File()?elsewhere:folder().getParentDirectory()).getChildFile("Window size.txt");}
 static int loadSize(){const int n=size().existsAsFile()?size().loadFileAsString().getIntValue():0;return n>=leastSize&&n<=mostSize?n:0;}
 static bool saveSize(int n){return size().getParentDirectory().createDirectory().wasOk()&&size().replaceWithText(juce::String(n));}
 static bool save(const Settings& s,int g){
  const auto data=SoundFile::encode(s,g);
  return folder().createDirectory().wasOk()&&sound(g).replaceWithData(data.getData(),data.getSize())&&first().replaceWithText(juce::String(g+1));
 }
 static void load(Settings& s){
  const int before=s.guitar;
  for(int g=0;g<modelCount;g++){juce::MemoryBlock data;SoundFile::Content c;if(find(g,data,c))SoundFile::fill(data,c,s.patches[g],s.picks[g]);}
  const int n=first().existsAsFile()?first().loadFileAsString().getIntValue():0;
  s.guitar=n>=1&&n<=modelCount?n-1:before;
 }
};
inline juce::File StyleFile::sound(const juce::String& name){return StyleSound::folder().getChildFile("User").getChildFile(name+".fpluck");}
inline juce::File StyleFile::folder(){return (Defaults::elsewhere!=juce::File()?Defaults::elsewhere:Defaults::folder().getParentDirectory()).getChildFile("User styles");}
class Live final:public juce::AudioProcessor,private juce::Timer{
public:
 Settings s;
 // Keys played on the screen, and those coming in to be shown there.
 juce::MidiKeyboardState keyboard;
 // The page on display.
 static constexpr int playPage=0,synthPage=1,effectsPage=2,pageCount=3;
 enum Section {stringsTab,pickingTab,handTab,bodyTab,pickupsTab,releaseTab,waveTab,outputTab,sectionCount};
 // UI navigation only. Reopening the editor keeps the last section without changing a sound.
 std::atomic<int> section{stringsTab};
 std::atomic<int> view{playPage},contactPreview{-1},handPreview{-1};
 // A note to hear in the picking roll: its place there, and its velocity times 128.
 std::atomic<int> tonePreview{-1};
 std::atomic<int> display{-1},activePart{0},cursor{-1},cursorBar{0},activeGuitar{-1},preview{-1},tempo{104},bass{-1},request{-1},audition{-1};
 // The whole sound is 11 dB louder at the end, 7 since 0.9.9 and 4 more since 0.20.1,
 // behind the effects, so that they work at the level they were made for. What gets above .8 then (-2 dB)
 // bends softly towards the limit at .99 and is not cut off there.
 static constexpr float boost=3.5481f,knee=.8f;
 static float soften(float x){const float a=std::abs(x);return a<=knee?x:std::copysign(knee+(ceiling-knee)*std::tanh((a-knee)/(ceiling-knee)),x);}
 // The loudest output of each side since the meter last looked, before the
 // limit at .99, so that it also shows how far the sound went over.
 std::atomic<float> peak[2]{};
 static constexpr float ceiling=.99f;static constexpr float ceilingDb=-.0873f;
 // "fillButton" keeps the fill playing while the roll shows it.
 // "resting": the demo pause of a computer that is not registered.
 std::atomic<bool> resting{false},fillButton{false},filling{false},playing{false},host{false},panic{false},synced{false};
 Live();~Live()override{stopTimer();}
 void prepareToPlay(double,int)override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 using AudioProcessor::processBlock;
 void releaseResources()override{resetLive();}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainInputChannelSet().isDisabled()&&(b.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());}
 const juce::String getName()const override{return "Strum Lab";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 double getTailLengthSeconds()const override{return std::max(dsp::Player::longest+.1,dsp::WaveLayer::tail(s.patches[s.guitar]))+s.reverb.tail()+s.delay.tail(tempo.load());}
 // The preset list of the DAW has one entry: what is loaded now, under the name of its style.
 // The DAW saves and restores it with the project, as one piece. To choose it changes nothing,
 // because some DAWs do that right after they have opened a project.
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int i)override{if(i)return {};const auto name=s.nameOf(s.style);return name.isEmpty()?getName():name;}
 void changeProgramName(int,const juce::String&)override{}
 void getStateInformation(juce::MemoryBlock&)override;
 void writeState(juce::MemoryBlock&);
 void setStateInformation(const void*,int)override;
 // What was found out about each pattern the last time the project was asked for, and what it
 // held then. Only those that have changed since are compared with the program's own again.
 struct Compared{uint64_t print=0;bool known=false,sameHits=false,sameStrengths=false;};
 std::vector<Compared> compared;juce::CriticalSection comparing;
 // Called after everything that may have changed a setting, on the message thread. The DAW
 // hears of it only if the project would really be saved differently now.
 void changed();
 // What the timer does: looks at a project that was just opened, and passes on what
 // came from the MIDI keys.
 void followHost();
 Keys keys;
 int lastSlot=-1,lastPart=-1,hits=0,tones=0;
private:
 void timerCallback()override{followHost();}
 uint64_t statePrint();
 // The state the DAW knows of, and the project it belongs to: "loads" counts those that were opened.
 uint64_t told=0;int seen=-1;std::atomic<int> loads{0};
 // Set by the audio thread when a key chose a Part or switched Latch.
 std::atomic<bool> pressed{false};
 void resetLive();
 void demo(juce::AudioBuffer<float>&);
 int64_t demoAt=0;double demoGain=1;
 void strike(int,int,uint32_t,Cell&);
 void pluck(const RollNote&,int,uint32_t,double,unsigned& taken);
 void nextStep(int,double);
 // The time signature being played, and how many steps eight bars of it have.
 Meter meter;
 int round()const{return mostBars*meter.steps();}
 int bars(const Pattern& p)const{return std::clamp(p.length.load(),1,meter.steps()>steps?maxBars:mostBars);}
 uint32_t moment(int i)const{return uint32_t(cycle*round()+i);}
 double due(int i,double cellsPerSecond)const{
  const int feel=s.forStyle(s.style,part)[fillRunning?1:0].feel;const bool own=feel>0&&feel!=quintuplets,six=own?feel>=128:s.swing16!=0;
  return i+stepDelay(moment(i),i%meter.steps(),meter,own?feel-(six?128:1):s.knob[2].load(),six,s.knob[1],cellsPerSecond,feel==quintuplets);
 }
 // Where the bars of the song begin, in quarters after a bar counted from its start.
 double upbeat=0;
 // Where the lines of the pattern stand now.
 void followLines(double cellsPerSecond);
 double lineVolume=1;int lineClock=0;
 void restLines(){synth.line=0;lineVolume=1;}
 void readOldState(juce::MemoryInputStream&,int);
 bool readState(juce::MemoryInputStream&,int);
 void remote(int,bool,int);
 // The guitar of the strokes, and one with the same sound for the picking roll. So the notes
 // ring on their own, and no stroke cuts them off. The third one only plays when a note needs
 // a string on which another one still has some of its length to go.
 dsp::Player synth,solo,third;
 WahUnit wah;CabUnit cab;PhaserUnit phaser;ChorusUnit chorus;DelayUnit delay;ReverbUnit reverb;
 int rr[7]{},part=0,base=36,layout=2,window=0,next=0,pending=-1;
 uint32_t fills=0,sustain=0,clicks=0;uint16_t pedal=0;
 // Playback runs over cycles of eight bars. "phase" and "next" count steps in
 // the current cycle, which makes cycle * round() + step the absolute position.
 int64_t cycle=0;
 bool queuedFill=false,fillRunning=false,wasHost=false,following=false,running=false;
 double sr=48000,phase=0,expected=0,lastSpeed=1,volume=0;
 double lp[2]{},hp[2]{};
};
}
