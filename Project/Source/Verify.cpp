#include <juce_audio_utils/juce_audio_utils.h>
#include "Plugin.h"
#include "RegisterWindow.h"
#include "Manual.h"
#include <iostream>
#include <fstream>
using namespace juce;
using namespace live;
#define CHECK(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<" "<<#x<<std::endl;return 2;}}while(false)
struct Clock:AudioPlayHead{ PositionInfo info;Optional<PositionInfo> getPosition()const override{return info;} };
int main(int argc,char** argv){
 ScopedJuceInitialiser_GUI init;
 int n=0;for(int r=0;r<12;r++)for(int q:{19,0,8,2,32}){
  Keys keys;for(int j=0;j<12;j++)if(shapes[q]&(1<<j))keys.key(48+r+j,true);
  keys.commit();CHECK(keys.memory.code()==r*34+q);n++;
 }
 std::cout<<n<<" chord roots and qualities verified"<<std::endl;
 // Never touch the sounds the user has saved.
 Defaults::elsewhere=File::getSpecialLocation(File::tempDirectory).getChildFile("StrumLiveVerify"+String(Time::getHighResolutionTicks()));
 // Neither the files that are installed on this computer, unless a test run asks for some.
 if(SystemStats::getEnvironmentVariable("FANAN_PRESETS",{}).isEmpty())Presets::elsewhere=Defaults::elsewhere.getSiblingFile("StrumLiveNoPresets");
#include "RegisterSetup.inc"
 auto obj=std::make_unique<Live>();auto& l=*obj;Clock clk;
 // Written for the keys of 0.8. Section 14 of Sequence checks the new ones.
 l.s.layout=0;
 clk.info.setIsPlaying(true);clk.info.setBpm(120);l.setPlayHead(&clk);
 int64_t at=0;l.s.knob[1]=0;l.s.knob[2]=0;
 // The timing checks below count the hits of the simple 0.3 to 0.5 rhythms.
 for(int style=0;style<30;style++)for(int p=0;p<14;p++)for(int f=0;f<2;f++)l.s.patterns[style][p][f].restore(style,p,f!=0,classicSet);
 auto reset=[&](){l.prepareToPlay(48000,512);at=0;};
 auto run=[&](int len,std::initializer_list<int> keys,int t=0){
  AudioBuffer<float> buf(2,len);MidiBuffer midi;
  for(int k:keys)midi.addEvent(k<0?MidiMessage::noteOff(1,-k):MidiMessage::noteOn(1,k,uint8(95)),t);
  clk.info.setPpqPosition(at/24000.);clk.info.setTimeInSamples(at);at+=len;
  l.processBlock(buf,midi);return buf.getMagnitude(0,0,len);
 };
 reset();CHECK(run(500,{38})==0);CHECK(l.display==-1&&l.hits==0);
 reset();CHECK(run(1024,{36,57})>0);CHECK(l.lastSlot==46&&l.activePart==0);
 run(200,{-57,-36});run(200,{57});CHECK(l.display==9*34);
 run(200,{-57});run(200,{57,60,64});CHECK(l.display==9*34+8);
 run(200,{-57});CHECK(l.display==9*34+8);run(200,{-60});CHECK(l.display==9*34+8);
 run(200,{-64});CHECK(l.display==9*34+8&&l.keys.down==0);
 reset();CHECK(run(800,{57,60,64,40})>0);CHECK(l.lastSlot==47&&l.lastPart==2);
 reset();CHECK(run(800,{40,64,60,57})>0);CHECK(l.lastSlot==47&&l.lastPart==2);
 reset();run(5950,{48,52,55,36});run(512,{-48,-52,-55,-36,38,57,60,64},50);
 CHECK(l.activePart==1&&l.display==314&&l.cursor==2);
 reset();run(512,{48,52,55,59,36});CHECK(l.lastSlot==3);
 run(100,{-48});run(100,{-52});run(100,{-55});run(100,{-59});CHECK(l.display==2);
 run(100,{48,52,58});CHECK(l.display==19);
 reset();run(256,{42,38,57});CHECK(l.filling&&l.activePart==1);
 run(96000,{-42,-38,-57});CHECK(!l.filling&&l.hits>1&&l.display==306);
 reset();l.s.latch=0;run(256,{48,52,55});run(96000,{-48,-52,-55});CHECK(l.hits==1);
 l.s.latch=1;reset();run(512,{57,40});CHECK(l.lastSlot==46);
 run(512,{-40,-57,38,60,64,67});CHECK(l.display==0);
 run(5800,{});CHECK(l.activePart==1);
 l.panic=true;run(1024,{});CHECK(l.hits==0&&l.display<0);
 for(int i=0;i<14;i++){
   int key=(i<7?36:24)+white[i%7];
   reset();run(1024,{key,57});CHECK(l.activePart==i&&l.display==306);
 }
 l.s.base=48;reset();run(1024,{50,69});CHECK(l.display==306&&l.lastPart==1);
 l.s.base=36;clk.info.setIsPlaying(false);reset();
 CHECK(run(200,{57})==0);CHECK(run(100,{60})==0);CHECK(run(1024,{64})>0);CHECK(l.lastSlot==47);
 l.s.patterns[1][9][1].grid[2][1].val[3]=77;l.s.patterns[1][9][1].grid[2][1].val[4]=42;MemoryBlock b;l.getStateInformation(b);l.s.patterns[1][9][1].grid[2][1].val[4]=89;
 l.setStateInformation(b.getData(),int(b.getSize()));CHECK(l.s.patterns[1][9][1].grid[2][1][4]==42);
 std::cout<<"Parts, split, gate, latch, MIDI simultaneity, fill, state and chord releases passed"<<std::endl;
 for(int i:{1,2,0}){l.s.guitar=i;reset();CHECK(run(1800,{36,57,60,64})>0);CHECK(l.activeGuitar==i);}
 std::cout<<"Three physical models played"<<std::endl;
 l.s.knob[1]=initKnob[1];l.s.knob[2]=initKnob[2];
 // A saved project must retain every custom pattern, even one adjusted slider.
 auto mockOld=[&](int p){for(int k=0;k<7;k++)l.s.patterns[0][p][0].resetRow(0,p,k,false,originalSet);};
 mockOld(0);mockOld(1);mockOld(7);
 auto& mainPat=l.s.patterns[0][0][0];auto& drive=l.s.patterns[0][1][0];
 drive.grid[0][0].val[2]=608;
 auto oldState=[&](int magic){
  MemoryBlock old;MemoryOutputStream out(old,false);
  out.writeInt(magic);
  for(auto* x:{&l.s.guitar,&l.s.style,&l.s.base,&l.s.part,&l.s.bpm,&l.s.vol,&l.s.speed,&l.s.profile,&l.s.latch})out.writeInt(*x);
  for(auto& k:l.s.knob)out.writeInt(k);
  const bool wide=magic>=0x46534c34;
  for(auto& a:l.s.patterns)for(auto& parts:a)for(auto& pat:parts)for(auto& row:pat.grid)
   for(int i=0;i<32;i+=wide?1:2)for(int j=0;j<5;++j)out.writeShort(short(j==1&&!wide?9:row[i][j]));
  if(magic==0x46534c35)for(auto& p:l.s.patches)for(int j=0;j<oldControls;j++)out.writeShort(short(p[fromOld(j)]));
  out.flush();l.setStateInformation(old.getData(),int(old.getSize()));
 };
 oldState(0x46534c32);
 CHECK(mainPat.grid[3][28][3]&&!mainPat.grid[1][28][3]&&!mainPat.grid[3][26][3]);
 CHECK(drive.grid[0][0][2]==608&&drive.grid[1][28][3]&&drive.grid[3][26][3]);
 CHECK(l.s.patterns[0][7][0].grid[1][28][3]);
 drive.grid[1][30].val[3]=117;oldState(0x46534c33);
 CHECK(drive.grid[1][30][3]==117&&drive.grid[1][30][1]==760&&!drive.grid[1][31][3]);
 for(auto& a:l.s.patterns)for(auto& parts:a)for(auto& pat:parts)for(auto& row:pat.grid)
   for(int i=1;i<32;i+=2)CHECK(!row[i][3]);
 for(int k=0;k<7;k++){drive.resetRow(0,1,k,false,classicSet);l.s.patterns[0][7][0].resetRow(0,7,k,false,classicSet);}
 l.s.style=0;l.s.part=0;l.request=-1;l.panic=false;
 for(int i=0;i<32;i++)for(int k=0;k<7;k++)
   CHECK((mainPat.grid[k][i][3]>0)==(k==(i%16==0?0:i%16==6?1:i%16==12?3:-1)));
 std::cout<<"Delta Shuffle defaults and v0.2 state migration passed"<<std::endl;
 clk.info.setIsPlaying(true);
 int checks=0;
 for(int rate:{44100,48000})for(int bs:{127,512})for(double bpm:{75.,104.,137.})for(int speed:{0,1,2}){
  clk.info.setBpm(bpm);l.s.speed=speed;l.prepareToPlay(rate,bs);int64_t now=0;
  const double cell=rate*7.5/(bpm*(speed==0?.5:speed==1?1.:2.));
  AudioBuffer<float> audio(2,bs);MidiBuffer in;
  auto advance=[&](int64_t dst){
   while(now<dst){
    int count=int(std::min<int64_t>(bs,dst-now));audio.setSize(2,count,false,false,true);in.clear();
    if(now==0)for(int key:{36,57})in.addEvent(MidiMessage::noteOn(1,key,uint8(100)),0);
    clk.info.setPpqPosition(now*bpm/(60.*rate));clk.info.setTimeInSamples(now);
    l.processBlock(audio,in);now+=count;
   }
  };
  int events=0;
  for(int it=0;it<=32*5;it++){
   const int i=it%32;
   double offset=stepDelay(uint32_t(it),l.s.knob[2],false,l.s.knob[1],rate/cell)*cell;
   int64_t sample=std::llround(it*cell+offset);
   advance(sample);if(it)CHECK(l.cursor==(it-1)%32);
   advance(sample+1);CHECK(l.cursor==i);checks++;
   if(i%16==0||i%16==6||i%16==12)++events;
   CHECK(l.hits==events);
  }
 }
 std::cout<<checks<<" sample-accurate Delta step boundaries, 36 settings passed"<<std::endl;
 // Check that the delayed eighth and adjacent cells stay in order at extremes.
 for(bool sixteenths:{false,true})for(int swing:{0,50,100})for(uint32_t i=1;i<=32*400;i++)
   CHECK(1+stepDelay(i,swing,sixteenths,100,350.*16/60) > stepDelay(i-1,swing,sixteenths,100,350.*16/60));
 l.s.speed=1;clk.info.setBpm(120.);l.s.knob[1]=0;l.s.knob[2]=0;
 // Program all intermediate slots, including the last cell just before wrap.
 for(auto& row:mainPat.grid)for(auto& c:row)c.val[3]=0;
 for(int i=1;i<32;i+=2)mainPat.grid[1][i].val[3]=74;
 reset();run(3000,{36,57});CHECK(l.hits==0);
 for(int i=1;i<32;i+=2){run(1,{});CHECK(l.cursor==i&&l.hits==(i+1)/2);run(5999,{});}
 run(1,{});CHECK(l.hits==17&&l.cursor==1);
 CHECK(std::abs(l.getTailLengthSeconds()-8.9)<1.e-9);
 std::ofstream demo;
 if(argc>2)demo.open(argv[2],std::ios::binary);
 auto write=[&](AudioBuffer<float>& a){
  if(demo.is_open())for(int i=0;i<a.getNumSamples();++i)for(int ch=0;ch<2;++ch)
   demo.write((const char*)(a.getReadPointer(ch)+i),sizeof(float));
 };
 for(auto& row:mainPat.grid)for(auto& c:row)c.val[3]=0;
 l.s.latch=0;
 for(int g:{0,1,2})for(int k:{0,1,2,4})for(int mode:{0,1,2})for(int rate:{48000,44100}){
  auto& c=mainPat.grid[k][0];c.reset(k,108);l.s.guitar=g;
  c.val[1]=mode==2?5000:760;l.s.knob[3]=mode==1?100:60;
  l.prepareToPlay(rate,512);
  AudioBuffer<float> audio(2,rate*53/10);
  MidiBuffer midi;midi.addEvent(MidiMessage::noteOn(1,57,uint8(104)),0);midi.addEvent(MidiMessage::noteOff(1,57),512);
  clk.info.setPpqPosition(0.);l.processBlock(audio,midi);
  CHECK(l.hits==1&&l.activeGuitar==g);
  CHECK(audio.getMagnitude(0,0,rate/3)>.01);
  CHECK(audio.getMagnitude(0,rate*5+100,rate/5)<1.e-6);
  if(mode){
   CHECK(audio.getRMSLevel(0,rate*45/10,rate*3/10)>.00005f);
   CHECK(audio.getMagnitude(0,rate*49/10,rate/20)>1.e-6);
  }else{
   CHECK(audio.getMagnitude(0,rate*7/10,rate/10)>.0001);
   CHECK(audio.getMagnitude(0,rate*2,rate)<1.e-6);
  }
  if(k==0&&mode==1&&rate==48000)write(audio);
  c.reset(k,0);
 }
 std::cout<<"32nd-note hits, wrap, 72 decay renders and five-second tail checks passed"<<std::endl;
 // Audition the same pocket before and after adding quiet 32nd strokes.
 if(argc>3){
  demo.close();demo.open(argv[3],std::ios::binary);CHECK(demo.is_open());
  l.s.style=10;l.s.guitar=2;l.s.latch=1;l.s.knob[3]=60;l.s.knob[2]=14;l.s.knob[1]=12;
  auto& pocket=l.s.patterns[10][0][0];
  reset();
  for(int bar=0;bar<4;bar++){
   if(bar==2){
    pocket.grid[1][3].reset(1,51);pocket.grid[2][9].reset(2,62);
    pocket.grid[1][19].reset(1,55);pocket.grid[3][27].reset(3,66);
   }
   AudioBuffer<float> audio(2,96000);MidiBuffer midi;
   if(!bar)for(int n:{36,57,61,64,67})midi.addEvent(MidiMessage::noteOn(1,n,uint8(103)),0);
   clk.info.setPpqPosition(bar*4.);clk.info.setTimeInSamples(bar*96000);
   const int before=l.hits;l.processBlock(audio,midi);
   CHECK(l.hits-before==(bar<2?10:14));CHECK(audio.getMagnitude(0,96000)<.99);write(audio);
  }
  for(int k=0;k<7;++k)pocket.resetRow(10,0,k,false,classicSet);
  l.s.style=0;
 }
 for(int k=0;k<7;++k)mainPat.resetRow(0,0,k,false,classicSet);
 l.s.latch=1;l.s.guitar=0;
 for(int j=0;j<8;++j)l.s.knob[j]=initKnob[j];
#include "ModelChecks.inc"
 for(int j=0;j<8;++j)l.s.knob[j]=initKnob[j]; clk.info.setIsPlaying(false);reset();run(1800,{36,57,60,64});

 std::unique_ptr<AudioProcessorEditor> ui(l.createEditorIfNeeded());CHECK(ui!=nullptr);
 if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(argv[1]));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
#include "EditorChecks.inc"
#include "ContactChecks.inc"
#include "LibraryChecks.inc"
#include "HandChecks.inc"
#include "StyleChecks.inc"
#include "SoundChecks.inc"
#include "RegisterChecks.inc"
#include "ManualChecks.inc"
 l.view=Live::synthPage; if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Synthesis_040.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));} l.setPlayHead(nullptr);return 0;
}






