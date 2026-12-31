{
 const auto& lib=library();
 std::cout<<lib.bundled<<" bundled, "<<Library::capacity-Library::moreFirst<<" more, "<<lib.genres.size()<<" genres"<<std::endl;
 // The 101 from the MIDI library are only there with their bank or their files.
 const bool local=lib.has(128);CHECK(lib.bundled==55&&lib.size()==Library::capacity);for(int id=0;id<lib.size();id++)CHECK(lib.has(id)==(local||id<lib.bundled||id>=Library::moreFirst));CHECK(!lib.has(-1)&&!lib.has(lib.size()));
 CHECK(lib[30].name=="Panduri Run"&&lib[31].name=="Chonguri Air");
 // Every style stands in one genre, except the one that is a copy of another.
 std::vector<int> times(size_t(lib.size()),0);for(const auto& g:lib.genres){CHECK(!g.styles.empty());for(int id:g.styles)++times[size_t(id)];}
 for(int id=0;id<lib.size();id++){if(!lib.has(id)){CHECK(times[size_t(id)]==0);continue;}CHECK(times[size_t(id)]==(id==91?0:1));const auto [g,row]=lib.find(id);CHECK(lib.genres[size_t(g)].styles[size_t(row)]==(id==91?90:id));}
 if(local)for(int g=0;g<13;g++)CHECK(lib.genres[size_t(g)].styles.size()>=30);
 CHECK(lib.genres.back().name=="Electronic"&&lib.genres.back().styles.size()==5);
 auto tickStyles=[&]{dynamic_cast<Timer*>(ui.get())->timerCallback();};
 l.view=Live::playPage;l.s.layout=2;l.s.select(29);l.s.guitar=21;l.s.part=0;l.activePart=0;l.filling=false;tickStyles();
 gesture(180,833);gesture(1456,185);gesture(1600,274);tickStyles();
 CHECK(l.s.style==30&&l.s.guitar==21&&l.s.bpm==120);
 if(argc>1){
  Image im=ui->createComponentSnapshot(ui->getLocalBounds());
  FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Georgia.png"));
  out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));
 }
 gesture(1600,359);CHECK(l.s.style==31&&l.s.guitar==22&&l.s.bpm==84);
 {// An arpeggio opens in the picking roll and a strummed Part in the strum roll. After that the switch stays where it is put.
  tickStyles();auto& air=l.s.forStyle(31,0)[0];const auto tune=air.score();CHECK(tune.size()==10);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Arpeggio.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  gesture(639,1048);CHECK(air.score().size()==11);l.tonePreview=-1;auto& stroke=air.grid[0][2];
  gesture(100,790);tickStyles();gesture(388,1019,0,2);CHECK(stroke[Velocity]&&air.score().size()==11);
  gesture(1600,790);CHECK(air.score()==tune&&!stroke[Velocity]);tickStyles();gesture(639,1048);CHECK(air.score().size()==11);l.tonePreview=-1;l.s.restorePart(31,0,0);
  gesture(1600,274);tickStyles();auto& march=l.s.forStyle(30,0)[0];CHECK(l.s.style==30&&!march.hasTones()&&!march.grid[0][2][Velocity]);
  gesture(388,1019,0,2);CHECK(march.grid[0][2][Velocity]&&!march.hasTones());gesture(388,1019,0,2);CHECK(!march.grid[0][2][Velocity]);
 }
 gesture(1847,184);gesture(1600,614);CHECK(l.s.style==29);
 if(local){// Rock has more than five. The bar at the edge and the wheel move the list.
  gesture(1864,650);gesture(1600,614);CHECK(l.s.style==142);gesture(1864,240);gesture(1600,274);CHECK(l.s.style==25);
  // Its handle follows the mouse to both ends and beyond, and back to where it was taken. That chooses no style.
  {auto pull=[&](std::initializer_list<int> way){auto now=Time::getCurrentTime();const auto spot=[&](int y){return Point<float>(1864.f*ui->getWidth()/wide,(y+drop)*ui->getHeight()/high);};const auto down=spot(*way.begin());
    auto event=[&](int y,bool moved){return MouseEvent(Desktop::getInstance().getMainMouseSource(),spot(y),ModifierKeys::leftButtonModifier,1,0,0,0,0,ui.get(),ui.get(),now,down,now,1,moved);};
    ui->mouseDown(event(*way.begin(),false));for(auto y=way.begin()+1;y!=way.end();++y)ui->mouseDrag(event(*y,true));ui->mouseUp(event(*(way.end()-1),true));};
   const int style=l.s.style;pull({240,400,900});CHECK(l.s.style==style);gesture(1600,614);CHECK(l.s.style==142);
   pull({640,100});CHECK(l.s.style==142);gesture(1600,274);CHECK(l.s.style==25);
   pull({250,640,250});gesture(1600,274);CHECK(l.s.style==25);pull({250,251});gesture(1600,274);CHECK(l.s.style==25);
   // Halfway down stands the middle of the list, however long it is.
   const auto& rock=lib.genres[size_t(lib.find(25).first)].styles;const int many=int(rock.size()),rows=many-5;CHECK(rows>1);
   pull({240,240+(417-417*5/many)/2});gesture(1600,274);const int at=int(std::find(rock.begin(),rock.end(),l.s.style.load())-rock.begin());CHECK(at==rows/2||at==(rows+1)/2);}
  l.s.select(137);tickStyles();gesture(1600,232+2*85+40);CHECK(l.s.style==137);
  auto wheel=[&](float x,float y,float by){const Point<float> at(x*ui->getWidth()/wide,(y+drop)*ui->getHeight()/high);const auto now=Time::getCurrentTime();MouseWheelDetails d;d.deltaX=0;d.deltaY=by;d.isReversed=d.isSmooth=d.isInertial=false;
   ui->mouseWheelMove(MouseEvent(Desktop::getInstance().getMainMouseSource(),at,ModifierKeys(),1,0,0,0,0,ui.get(),ui.get(),now,at,now,0,false),d);};
  for(int i=0;i<20;i++)wheel(1600,400,.25f);gesture(1600,274);CHECK(l.s.style==25);wheel(700,400,-.25f);gesture(1600,274);CHECK(l.s.style==25);
  wheel(1600,400,-.15f);gesture(1600,274);CHECK(l.s.style==26);for(int i=0;i<20;i++)wheel(1600,400,-.25f);gesture(1600,614);CHECK(l.s.style==142);
  // A Part of eight bars, with the tab of the last one chosen.
  l.s.select(71);tickStyles();CHECK(l.s.forStyle(71,l.activePart)[0].length==8);gesture(1294+7*21+8,790);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Eight_bars.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
 }
 StyleSound::choose(l.s,0);l.s.guitars.clear();tickStyles();

 auto sample=std::make_unique<Live>();auto& processor=*sample;auto& settings=processor.s;
 settings.sync=0;settings.latch=1;settings.layout=2;
 int checked=0,emptyBars=0;
 for(int id=styleCount;id<lib.size();id++){
  if(!lib.has(id))continue;
  settings.select(id);settings.bpm=lib[id].bpm;
  if(!lib[id].text)for(int p=0;p<7;p++)for(int f=0;f<2;f++){
   auto& pat=settings.forStyle(id,p)[f];auto& src=lib[id].parts[p][f];
   CHECK(pat.length==src.bars&&(!src.hits.empty()||pat.hasTones()));
   for(int bar=0;bar<pat.length;bar++)if(pat.empty(bar))emptyBars++;
   for(const auto& hit:src.hits){
    if(Pattern::picked(id,p)&&pickedStroke(hit.row,hit.zone)){CHECK(!pat.grid[hit.row][hit.at][Velocity]&&pat.hasTones());checked++;continue;}
    auto& c=pat.grid[hit.row][hit.at];CHECK(c[Velocity]==Pattern::gentle(hit.velocity,Pattern::strongest(id))&&c[Strings]==hit.zone);
    CHECK(!rings(hit.row)||c[Decay]==hit.ms);checked++;
   }
  }
 }
 std::cout<<checked<<" Part and fill gestures checked, "<<emptyBars<<" rest bars"<<std::endl;
 {// The Georgian styles grow from one figure, a long stroke and four short ones.
  auto at=[&](int id,int part,int bar){std::vector<int> v;auto& pat=settings.forStyle(id,part)[0];for(int i=0;i<mostSteps;i++)for(int k=0;k<7;k++)if(pat.grid[k][spot(bar,i)][Velocity]){v.push_back(i);break;}for(unsigned x:pat.score())if(const int c=int(x&255);pat.barAt(c)==bar)v.push_back(stepOf(c,pat.length));std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());return v;};
  const std::vector<int> figure{0,8,12,16,20};
  for(int id=30;id<35;id++){const Meter want{3,4};CHECK(lib[id].text&&lib[id].time==want&&settings.meter(id)==want);CHECK(at(id,1,0)==figure&&at(id,4,0)==figure);
   // Every bar of the first Part is the figure, and none of its strokes is left out.
   auto& main=settings.forStyle(id,0)[0];for(int bar=0;bar<main.length;bar++)CHECK(at(id,0,bar)==figure);for(auto& row:main.grid)for(auto& c:row)CHECK(!c[Velocity]||c[Chance]==100);}
  // The other performances are strummed in sixteenths, by one hand.
  for(int id=35;id<lib.bundled;id++)for(auto& part:lib[id].parts)for(auto& c:part)for(auto& h:c.hits)CHECK(h.at%2==0&&(h.at%4==2?h.row!=0&&h.row!=4:h.row!=1));
  // A project from 0.9.6 with one of them plays what it always did. A state of that
  // kind is made from one with a fast tempo, by changing the number of the style.
  for(int id:{30,39,88,127}){
  if(id>=lib.size()||lib[id].before.empty())continue;
   auto a=std::make_unique<Live>(),b=std::make_unique<Live>();a->s.bpm=200;a->s.even(0);for(auto& p:a->s.picks)p.reset();MemoryBlock old,now;a->getStateInformation(old);int kind=0;old.copyTo(&kind,0,4);CHECK(kind==0x46534c3d);
   old.copyFrom(&id,12,4);b->setStateInformation(old.getData(),int(old.getSize()));CHECK(b->s.style==id&&(b->s.meter(id)==Meter{}));
   for(int again=0;again<2;again++){
    for(int p=0;p<7;p++)for(int f=0;f<2;f++){auto& src=lib[id].before[size_t(p*2+f)];auto& pat=b->s.forStyle(id,p)[f];int hits=0;for(auto& row:pat.grid)for(auto& c:row)hits+=c[Velocity]>0;
     CHECK(hits==int(src.hits.size())&&pat.length==src.bars);for(auto& h:src.hits)CHECK(pat.grid[h.row][h.at][Velocity]==h.velocity);}
    // Saved by this version it stays that way.
    b->getStateInformation(now);b=std::make_unique<Live>();b->setStateInformation(now.getData(),int(now.getSize()));CHECK(b->s.style==id&&(b->s.meter(id)==Meter{}));
   }
  }
 }
 const int last=lib.size()-1;
 if(local){
  auto bank=File(SystemStats::getEnvironmentVariable("FANAN_STYLE_BANK",File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Fanan/Strum Live/Styles/Local097.fbank").getFullPathName()));
  // The preset files bring the same styles without it.
  if(bank.existsAsFile()){
   MemoryBlock bytes;CHECK(bank.loadFileAsData(bytes));Library test;
   CHECK(!test.read(bytes.getData(),bytes.getSize()-1,101)&&test.size()==styleCount);
   bytes.append("!",1);CHECK(!test.read(bytes.getData(),bytes.getSize(),101)&&test.size()==styleCount);
  }else CHECK(Presets::root().isDirectory());
  settings.select(128);settings.forStyle(128,1)[1].grid[3][9].reset(3,63);
  settings.select(last);
 }
 auto& edited=settings.forStyle(last,6)[0];auto originalPart=PartFile::encode(settings,last,6);
 edited.grid[0][0].reset(0,87);edited.grid[0][0].val[PickAmount]=35;edited.line[0][2]=-47;
 MemoryBlock data;processor.getStateInformation(data);settings.select(0);
 CHECK(PartFile::apply(settings,last,6,originalPart));CHECK(edited.line[0][2]==0);
 processor.setStateInformation(data.getData(),int(data.getSize()));
 CHECK(settings.style==last&&settings.bpm==lib[last].bpm);
 if(local)CHECK(settings.forStyle(128,1)[1].grid[3][9][Velocity]==63);
 CHECK(edited.grid[0][0][Velocity]==87&&edited.grid[0][0][PickAmount]==35&&edited.line[0][2]==-47);
 edited.restore(last,6,false);CHECK(PartFile::encode(settings,last,6)==originalPart);
 // Exercise playback of each first Part in the new bank with a held key.
 settings.base=36;settings.part=0;settings.speed=1;
 for(int id=styleCount;id<lib.size();id++){
  if(!lib.has(id))continue;
  settings.select(id);settings.guitar=id==31?22:id<35?21:1;
  settings.bpm=lib[id].bpm;processor.prepareToPlay(44100,1024);
  AudioBuffer<float> buf(2,1024);MidiBuffer midi;midi.addEvent(MidiMessage::noteOn(1,57,uint8(95)),0);
  midi.addEvent(MidiMessage::noteOn(1,36,uint8(95)),0);
  float peak=0;
  for(int b=0;b<600;b++){
   processor.processBlock(buf,midi);midi.clear();
   peak=std::max(peak,buf.getMagnitude(0,1024));if(peak>.0001f)break;
  }
  if(!(peak>.0001f))std::cerr<<"No signal in style "<<id<<std::endl;
  CHECK(peak>.0001f&&peak<=1.f);
 }
 {// Numbers from 254 on take three bytes in a file, those below one, as ever.
  auto a=std::make_unique<Live>(),b=std::make_unique<Live>();auto& s=a->s;auto& t=b->s;const std::vector<int> ids{29,54,156,253,254,255,256,last};MemoryBlock state,again;
  for(int id:ids){StyleSound::choose(s,id);s.forStyle(id,2)[1].grid[1][2].reset(1,41);s.setMeter(id,{5,4});s.knob[KnWidth]=id%50;}
  StyleSound::choose(s,255);a->getStateInformation(state);b->setStateInformation(state.getData(),int(state.getSize()));b->getStateInformation(again);CHECK(state==again&&t.style==255&&t.knob[KnWidth]==5);
  for(int id:ids){CHECK(t.meter(id)==(Meter{5,4})&&t.forStyle(id,2)[1].sameHits(s.forStyle(id,2)[1])&&t.forStyle(id,2)[1].grid[1][2][Velocity]==41);if(id!=255){StyleSound::choose(t,id);CHECK(t.knob[KnWidth]==id%50);}}
  CHECK(t.meter(257)==lib[257].time);
  // Every style with another time signature: their count goes past one byte as well.
  for(int id=0;id<lib.size();id++)s.setMeter(id,{7,8});a->getStateInformation(state);b->setStateInformation(state.getData(),int(state.getSize()));for(int id=0;id<lib.size();id++)CHECK(t.meter(id)==(Meter{7,8}));
  Random random(12);for(int n=0;n<150;n++){auto bad=state;for(int j=0;j<3;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));b->setStateInformation(bad.getData(),int(bad.getSize()));CHECK(t.style>=0&&t.style<Library::idCount);}
  for(int id:ids){Settings::Own o,got;o.name="Number";o.number=id;o.used=true;Meter m;const auto data=StyleFile::encode(s,id,o);CHECK(StyleFile::read(data,got,m)&&got.number==id);
   for(size_t n=0;n<40;n++)CHECK(!StyleFile::read(MemoryBlock(data.getData(),n),got,m));
   const auto plain=StyleFile::rename(data,o,"Another");Settings::Own other;CHECK(StyleFile::read(plain,other,m)&&other.number<0&&other.name=="Another"&&plain.getSize()==data.getSize()+1-(id<254?1:3));}
 }
 std::cout<<"Style browser, reset, Part, DAW state and playback passed"<<std::endl;
}

