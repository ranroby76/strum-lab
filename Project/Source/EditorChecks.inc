 // Exercise the real hit-testing at the editor's default scaled size.
 // "exact" takes a place on the whole drawing surface, "gesture" one in the
 // coordinates of the source, where everything below the first header is moved down.
 constexpr int drop=90;constexpr float wide=2010,high=1440;
 auto exact=[&](int x,int y,int dy=0,int clicks=1){
  Point<float> down(x*ui->getWidth()/wide,y*ui->getHeight()/high);auto now=Time::getCurrentTime();
  auto event=[&](int delta){return MouseEvent(Desktop::getInstance().getMainMouseSource(),
    down.translated(0.f,float(delta)),ModifierKeys::leftButtonModifier,1,0,0,0,0,ui.get(),ui.get(),now,down,now,clicks,delta!=0);};
  ui->mouseDown(event(0));if(dy)ui->mouseDrag(event(dy));ui->mouseUp(event(dy));
 };
 auto gesture=[&](int x,int y,int dy=0,int clicks=1){exact(x,y<90?y:y+drop,dy,clicks);};
 {// Opens at 100 %, goes from half of that upwards, and comes back as it was left. A double-click on the size returns to 100 %.
  auto open=[&]{return std::unique_ptr<AudioProcessorEditor>(l.createEditor());};auto is=[](AudioProcessorEditor& e,int w,int h){return e.getWidth()==w&&e.getHeight()==h;};
  CHECK(!Defaults::loadSize()&&is(*ui,1340,960));auto* limits=ui->getConstrainer();CHECK(limits&&limits->getMinimumWidth()==670&&limits->getMinimumHeight()==480);
  open();CHECK(!Defaults::size().existsAsFile());
  {auto a=open();a->setSize(1005,720);}CHECK(Defaults::loadSize()==75&&is(*open(),1005,720));
  {auto a=open();a->setSize(670,480);}CHECK(Defaults::loadSize()==50&&is(*open(),670,480));
  Defaults::saveSize(9000);CHECK(is(*open(),1340,960));Defaults::size().deleteFile();
  ui->setSize(1005,720);exact(1760,50);CHECK(is(*ui,1005,720)&&!l.panic);exact(1760,50,0,2);CHECK(is(*ui,1340,960)&&!l.panic);
  exact(1620,50);CHECK(l.panic);l.panic=false;exact(1500,50);exact(1550,50);exact(1685,50);CHECK(!l.panic);
 }
 ui->setSize(1508,1080);
 auto section=[&](int i){gesture(700+i*159,131);};
 {// Three pages, eight sections. The other two buttons open windows and no page, see ManualChecks and RegisterChecks. Changing sections must not touch the sound.
  const int at[]={697,851,1005};for(int i=Live::pageCount;--i>=0;){gesture(at[i],48);CHECK(l.view==i);}
  gesture(at[1],48);CHECK(l.view==Live::synthPage&&l.section==Live::stringsTab);
  MemoryBlock original,after;l.getStateInformation(original);
  for(int width:{670,1340,1508}){
   ui->setSize(width,roundToInt(width*high/wide));
   for(int i=0;i<Live::sectionCount;i++){
    section(i);CHECK(l.section==i);
    if(width==1508&&argc>1){
     int old=l.s.guitar;l.s.guitar=2;
     Image im=ui->createComponentSnapshot(ui->getLocalBounds());
     FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Section"+String(i)+".png"));
     out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));l.s.guitar=old;
    }
   }
  }
  gesture(1005,48);gesture(909,48);CHECK(l.section==Live::outputTab);
  l.getStateInformation(after);CHECK(original==after);
  auto& p=l.s.patches[0];
  auto checkKnob=[&](int id,int x,int y){
   gesture(x,y,1000);if(p[id]!=minimum(id))return false;
   gesture(x,y,-1000);if(p[id]!=maximum(id))return false;
   gesture(x,y,0,2);for(int j=0;j<controls;j++)if(p[j]!=factory(0,j))return false;
   return true;
  };
  section(Live::stringsTab);
  for(int j=0;j<6;j++)CHECK(checkKnob(Wave+j,757+j*200,605));
  gesture(850,280);CHECK(l.preview.exchange(-1)==0);
  section(Live::bodyTab);for(int j=0;j<5;j++)CHECK(checkKnob(Size+j,857+j*200,605));
  section(Live::pickupsTab);gesture(705,324);CHECK(p[Tap]==0);gesture(1803,324);CHECK(p[Tap]==100);gesture(1280,324,0,2);CHECK(p[Tap]==factory(0,Tap));
  for(int j=0;j<2;j++)CHECK(checkKnob(Pickup+j,755+j*555,605));
  {// With Shift the pickup follows at a third of the way.
   auto at=[&](int x){return Point<float>(float(x*ui->getWidth())/wide,float((324+drop)*ui->getHeight())/high);};const auto now=Time::getCurrentTime();
   auto event=[&](int x,ModifierKeys keys,bool moved){return MouseEvent(Desktop::getInstance().getMainMouseSource(),at(x),keys,1,0,0,0,0,ui.get(),ui.get(),now,at(1254),now,1,moved);};
   const ModifierKeys plain(ModifierKeys::leftButtonModifier),fine(ModifierKeys::leftButtonModifier|ModifierKeys::shiftModifier);
   ui->mouseDown(event(1254,plain,false));CHECK(std::abs(p[Tap]-50)<=1);ui->mouseDrag(event(1583,fine,true));CHECK(std::abs(p[Tap]-60)<=1);ui->mouseUp(event(1583,fine,true));
   p.value[Tap]=factory(0,Tap);
  }
  {// The note balance goes from Half to Full, Off and back. Nothing else moves.
   section(Live::stringsTab);auto rest=[&]{std::vector<int> v{l.s.guitar,l.s.style,l.s.part,l.preview};for(int i=0;i<controls;i++)v.push_back(p[i]);return v;};const auto before=rest();CHECK(l.s.balance==0);l.s.balance=1;gesture(1480,788);CHECK(l.s.balance==2);gesture(1480,788);CHECK(l.s.balance==0);
   gesture(1480,788);CHECK(l.s.balance==1&&rest()==before);gesture(1640,788);CHECK(l.s.balance==1&&rest()==before);
  }
  {// Drive moves the curve of Output, and the sections show what is switched on.
   auto part=[&](int x,int y,int w,int h){return ui->createComponentSnapshot(Rectangle<int>(x*ui->getWidth()/wide,(y+drop)*ui->getHeight()/high,w*ui->getWidth()/wide,h*ui->getHeight()/high));};
   auto differ=[](const Image& a,const Image& b){int n=0;for(int y=0;y<a.getHeight();y++)for(int x=0;x<a.getWidth();x++)n+=a.getPixelAt(x,y)!=b.getPixelAt(x,y);return n;};
   section(Live::outputTab);
   for(int g:{0,1,8}){const int old=l.s.guitar;l.s.guitar=g;auto& q=l.s.patches[g];const int drive=q[Drive];q.value[Drive]=0;const auto low=part(735,275,1080,165);CHECK(!differ(low,part(735,275,1080,165)));q.value[Drive]=80;CHECK(differ(low,part(735,275,1080,165))>100);q.value[Drive]=drive;l.s.guitar=old;}
   const auto handOff=part(624+2*159+130,108,20,16),waveOff=part(624+6*159+130,108,20,16);
   auto& hand=l.s.picks[l.s.guitar].current().hand;hand.value[HImpact]=50;p.value[layerAt+WvOn]=1;
   CHECK(differ(handOff,part(624+2*159+130,108,20,16))>10&&differ(waveOff,part(624+6*159+130,108,20,16))>10);
   hand.reset();p.value[layerAt+WvOn]=factory(0,layerAt+WvOn);
  }
  section(Live::releaseTab);for(int j=0;j<3;j++)CHECK(checkKnob(j<2?live::Length+j:live::RingShape,730+j*390,605)&&p[live::RingShape]==100);
  section(Live::outputTab);for(int j=0;j<8;j++)CHECK(checkKnob(j<4?Drive+j:live::Filter+j-4,732+j*150,607));
  section(Live::handTab);CHECK(checkKnob(Palm,1250,544)&&checkKnob(Fret,1390,544));
  section(Live::pickingTab);for(int j=0;j<5;j++)CHECK(checkKnob(Hardness+j,1250+j*140,544));
  std::cout<<"Three pages, eight sections, 30 patch knobs and navigation state passed"<<std::endl;
  auto all=[&]{std::vector<int> v{l.s.guitar,l.s.style,l.s.part,l.s.swing16,l.s.profile,l.s.slash,l.s.limitOn,l.s.limit,l.preview,l.audition,l.request};for(auto& k:l.s.knob)v.push_back(k);for(int i=0;i<controls;i++)v.push_back(l.s.patches[l.s.guitar][i]);for(auto& c:l.s.reverb.value)v.push_back(c);return v;};
  const auto before=all();
#include "PickChecks.inc"
  // The instrument can be changed from here as well.
  gesture(550,421);CHECK(l.s.guitar==(before[0]+1)%modelCount);gesture(75,421);CHECK(l.s.guitar==before[0]);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/PickDesign.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
 }
 gesture(909,48);CHECK(l.view==Live::synthPage);
 section(Live::stringsTab);gesture(757,605,-32);CHECK(l.s.patches[0][Wave]==factory(0,Wave)+16);
 gesture(757,605,0,2);CHECK(l.s.patches[0][Wave]==factory(0,Wave));
 section(Live::releaseTab);gesture(730,605,-40);CHECK(l.s.patches[0][live::Length]==120);gesture(730,605,0,2);CHECK(l.s.patches[0][live::Length]==100);
 section(Live::outputTab);gesture(1482,607,20);CHECK(l.s.patches[0][Cutoff]==60);gesture(1482,607,0,2);CHECK(l.s.patches[0][Cutoff]==70);
 // The Filter knob walks through the types by itself.
 gesture(1332,607,-40);CHECK(l.s.patches[0][live::Filter]==4);gesture(1332,607,10);CHECK(l.s.patches[0][live::Filter]==3);
 gesture(1332,607,-900);CHECK(l.s.patches[0][live::Filter]==filterCount-1);gesture(1332,607,0,2);CHECK(l.s.patches[0][live::Filter]==0);
 {// The last knob of a row, and the wavetable layer beside it: switch, sixteen knobs, and gaps that do nothing.
  auto& p=l.s.patches[0];section(Live::stringsTab);gesture(1757,605,-20);CHECK(p[Bend]==factory(0,Bend)+10);gesture(1757,605,0,2);CHECK(p[Bend]==factory(0,Bend));
  section(Live::waveTab);gesture(1780,213);CHECK(p[layerAt+WvOn]==1);gesture(1780,213);CHECK(p[layerAt+WvOn]==0);
  for(int i=WvGain;i<wvCount;i++){
   const int n=i-WvGain,x=n%8<4?734+n%4*144+(n/8)*628:181+n%4*198+(n/8)*940,y=585+(n/4)%2*318,id=layerAt+i,usual=factory(0,id);
   gesture(x,y,900);CHECK(p[id]==minimum(id));gesture(x,y,-900);CHECK(p[id]==maximum(id));gesture(x,y,0,2);CHECK(p[id]==usual);
   for(int k=0;k<controls;k++)CHECK(p[k]==factory(0,k));
  }
  const int previousSpeed=l.s.speed;for(int x:{650,945,1886})for(int y:{246,485,585,815,903,1110})gesture(x,y,-40);CHECK(l.s.speed==previousSpeed);
  for(int i=0;i<controls;i++)CHECK(p[i]==factory(0,i));
  if(argc>1){// Off, and on with other tables and a filter.
   auto shot=[&](const char* name){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(name));out.setPosition(0);out.truncate();return PNGImageFormat().writeImageToStream(im,out);};
   CHECK(shot("outputs/Wavetable_off_093.png"));p.value[layerAt+WvOn]=1;p.value[layerAt+WvA]=18;p.value[layerAt+WvB]=13;p.value[layerAt+WvFilter]=1;p.value[layerAt+WvAmount]=45;p.value[layerAt+WvOctave]=1;CHECK(shot("outputs/Wavetable_on_093.png"));p.reset(0);
  }
 }
 {// A default sound is what the next instance starts with.
  // The others stay as they are, by the preset files or by the factory.
  const int other=std::make_unique<Live>()->s.patches[1][live::Fade];
  l.s.patches[0].value[live::Fade]=217;gesture(749,48);gesture(1008,162);auto next=std::make_unique<Live>();
  CHECK(next->s.guitar==0&&next->s.patches[0][live::Fade]==217&&next->s.patches[1][live::Fade]==other);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Default_090.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  l.s.patches[0].value[live::Fade]=100;Defaults::folder().deleteRecursively();CHECK(std::make_unique<Live>()->s.guitar==1);gesture(909,48);CHECK(l.view==Live::synthPage);
 }
 section(Live::stringsTab);gesture(500,873,-8);CHECK(l.s.patches[0][lane(0,Tune)]==4);
 gesture(1770,873);CHECK(l.s.patches[0][lane(0,Mute)]==1);
 // The octave beside it: two steps each way, back with a double-click, and nothing between the two.
 {auto& p=l.s.patches[0];gesture(1830,873,-14);CHECK(p[lane(0,Octave)]==1&&p[lane(0,Mute)]==1);gesture(1830,873,-900);CHECK(p[lane(0,Octave)]==2);gesture(1830,873,900);CHECK(p[lane(0,Octave)]==-2);
  gesture(1830,873,0,2);CHECK(p[lane(0,Octave)]==0);gesture(1800,873,-60);CHECK(p[lane(0,Octave)]==0&&p[lane(0,Mute)]==1);gesture(1830,921,-28);CHECK(p[lane(1,Octave)]==2&&p[lane(0,Octave)]==0&&p[lane(5,Mute)]==0);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Octave_093.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}}
 gesture(218,873);CHECK(l.preview==0);l.preview=-1;gesture(1500,790);gesture(1610,790);CHECK(l.preview==-1&&l.s.patches[0][lane(0,Tune)]==4);
 gesture(1732,790);CHECK(l.preview.exchange(-1)==6);
 // The buttons for the whole sound are in the Performance window.
 gesture(749,48);gesture(1220,162);CHECK(l.preview==-1);gesture(1150,162);CHECK(l.preview==6);
 gesture(1292,162);CHECK(l.s.patches[0][lane(0,Tune)]==0&&!l.s.patches[0][lane(0,Mute)]&&!l.s.patches[0][lane(1,Octave)]);gesture(909,48);CHECK(l.view==Live::synthPage);
 gesture(550,421);CHECK(l.s.guitar==1);gesture(75,421);CHECK(l.s.guitar==0);
 {// Every instrument has a picture of its own. They are black in the upper left corner, where the drawing for a missing one is coloured.
  const float scale=ui->getWidth()/wide;const Rectangle<int> frame(int(30*scale),int(196*scale),int(566*scale),int(280*scale));std::vector<std::vector<int>> seen;
  for(int g=0;g<modelCount;g++){
   l.s.guitar=g;Image im=ui->createComponentSnapshot(frame);std::vector<int> look;int corner=0;
   for(int i=0;i<10;i++)for(int k=0;k<10;k++)corner=std::max(corner,int(im.getPixelAt(i,k).getBrightness()*255));
   for(int y=0;y<im.getHeight();y+=12)for(int x=0;x<im.getWidth();x+=12)look.push_back(int(im.getPixelAt(x,y).getBrightness()*255));
   CHECK(corner<50);for(auto& other:seen){int far=0;for(size_t i=0;i<look.size();i++)far+=std::abs(look[i]-other[i])>30;CHECK(far>10);}
   seen.push_back(look);
   if(argc>1&&(g==17||g==20)){Image all=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Picture_"+String(g+1)+".png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(all,out));}
  }
  l.s.guitar=0;
 }
 {// The Effects page takes no clicks meant for the pages below it.
  gesture(1005,48);CHECK(l.view==Live::effectsPage);
  const int style=l.s.style,part=l.s.part,wave=l.s.patches[0][Wave],swing=l.s.swing16;
  l.preview=-1;gesture(1600,430);gesture(797,690);gesture(1136,424);gesture(1150,162);gesture(900,172,-32);CHECK(l.preview==-1);CHECK(l.s.style==style&&l.s.part==part&&l.s.patches[0][Wave]==wave&&l.s.swing16==swing);
  // The reverb: Mix was dragged just now. Then its switch, both types, and the last knob.
  auto& v=l.s.reverb;CHECK(v[RvMix]==38);gesture(950,152,0,2);CHECK(v[RvMix]==22);
  gesture(838,139);CHECK(v[RvOn]==1);gesture(824,189);CHECK(v[RvType]==1);gesture(712,189);CHECK(v[RvType]==0);gesture(824,189);
  gesture(1804,152,900);CHECK(v[RvEarly]==0);gesture(1804,152,0,2);CHECK(v[RvEarly]==reverbDefault(RvEarly));
  // The delay below it: the switch, the two buttons that step, and the note values.
  auto& w=l.s.delay;for(int i=0;i<delayCount;i++)CHECK(w[i]==delayDefault(i));
  gesture(838,267);CHECK(w[DlOn]==1&&v[RvOn]==1);gesture(712,317);CHECK(w[DlStyle]==1);gesture(824,317);CHECK(w[DlMode]==1&&v[RvType]==1);
  for(int i=0;i<4;i++)gesture(712,317);CHECK(w[DlStyle]==0);for(int i=0;i<2;i++)gesture(824,317);CHECK(w[DlMode]==0);
  gesture(1072,280,-28);CHECK(w[DlTime]==8);gesture(1072,280,900);CHECK(w[DlTime]==0);gesture(1072,280,0,2);CHECK(w[DlTime]==6);
  gesture(1316,280,40);CHECK(w[DlGroove]==-20);gesture(1316,280,0,2);CHECK(w[DlGroove]==0);
  // Chorus, phaser and wah: the switches, the two choruses, the first and the last knob of each, and nothing beside them.
  auto& m=l.s.mod;auto still=[&]{for(int i=0;i<modCount;i++)if(m[i]!=modDefault(i))return false;return true;};CHECK(still());
  gesture(838,395);CHECK(m[ChOn]==1&&!m[PhOn]&&!m[WaOn]);gesture(838,523);CHECK(m[PhOn]==1&&!m[WaOn]);gesture(838,651);CHECK(m[WaOn]==1&&w[DlOn]==1&&v[RvOn]==1);
  gesture(824,445);CHECK(m[ChType]==1);gesture(712,445);CHECK(!m[ChType]&&w[DlStyle]==0);
  gesture(1316,408,-28);CHECK(m[ChVoices]==8);gesture(1316,408,900);CHECK(m[ChVoices]==2);gesture(1316,408,0,2);CHECK(m[ChVoices]==6);
  for(auto [x,y,i]:std::vector<std::array<int,3>>{{950,408,ChMix},{1438,408,ChSpread},{950,536,PhMix},{1316,536,PhFeedback},{950,664,WaMix},{1560,664,WaDepth}}){
   gesture(x,y,900);CHECK(m[i]==modMin(i));gesture(x,y,-900);CHECK(m[i]==modMax(i));gesture(x,y,0,2);CHECK(m[i]==modDefault(i));}
  for(int i:{ChOn,PhOn,WaOn})m.value[i]=0;
  for(auto [x,y]:std::vector<std::array<int,2>>{{1560,408},{1804,408},{1438,536},{1682,664},{712,573},{824,573},{712,701},{824,701},{1072,740}})gesture(x,y,-40);CHECK(still());
  for(int i:{ChOn,PhOn,WaOn})m.value[i]=1;
  // The cabinet below: its switch, both types, the power chords, all eight knobs, and nothing beside them.
  auto& c=l.s.cab;auto calm=[&](int but=-1){for(int i=0;i<cabCount;i++)if(i!=but&&c[i]!=cabDefault(i))return false;return true;};CHECK(calm());
  for(auto [x,y]:std::vector<std::array<int,2>>{{550,846},{605,912},{550,880},{550,940},{860,856},{1030,950},{1030,1110},{1820,856},{250,953}})gesture(x,y,-40);CHECK(calm());
  gesture(675,912);CHECK(c[CbType]==1);gesture(535,912);CHECK(c[CbType]==0);gesture(605,967);CHECK(!c[CbPower]);gesture(605,967);CHECK(c[CbPower]==1);
  for(int j=0;j<8;j++){const int x=1030+j%4*218,y=856+j/4*168,i=CbGain+j;gesture(x,y,900);CHECK(c[i]==0);CHECK(calm(i));gesture(x,y,-900);CHECK(c[i]==100);gesture(x,y,0,2);CHECK(calm());}
  gesture(700,846);CHECK(c[CbOn]==1);CHECK(calm(CbOn));CHECK(m[WaOn]==1&&w[DlOn]==1&&v[RvOn]==1);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Effects_092.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
 }
 l.s.reverb.reset();l.s.delay.reset();l.s.mod.reset();l.s.cab.reset();gesture(749,45);CHECK(l.view==Live::playPage);
 {// Header, gate and keyboard.
  const int volume=l.s.vol,bpm=l.s.bpm;l.synced=false;
  {auto& a=l.s.patches[l.s.guitar].value[live::Aggression];
   CHECK(a==0);exact(1260,134,-32);CHECK(a==32);exact(1260,134,222);CHECK(a==-100);
   exact(1260,134,-222);CHECK(a==100);exact(1260,134,0,2);CHECK(a==0&&l.s.vol==volume);
  }
  {// The level beside it: eight dots for a dB, and a double click for none.
   l.s.level=0;exact(1500,134,-40);CHECK(l.s.level==5&&l.s.vol==volume);exact(1500,134,900);CHECK(l.s.level==-12);exact(1500,134,-900);CHECK(l.s.level==12);exact(1500,134,0,2);CHECK(l.s.level==0&&l.s.vol==volume);
   exact(1398,134,-40);exact(1630,134,-40);CHECK(l.s.level==0&&l.s.vol==volume);
  }
  exact(1760,134,-20);CHECK(l.s.vol==volume+10);l.s.vol=volume;exact(110,134,-20);CHECK(l.s.bpm==bpm+10);l.s.bpm=bpm;
  l.synced=true;exact(110,134,-20);CHECK(l.s.bpm==bpm);exact(262,134);CHECK(!l.s.sync);exact(262,134);CHECK(l.s.sync==1);
  l.panic=false;gesture(1620,50);CHECK(l.panic.exchange(false));
  // The meter stands right of Stop, and the style name between the knobs is no button.
  exact(1946,50);CHECK(!l.panic);
  {const int guitar=l.s.guitar;for(int x:{325,613,749,1006,1120,1500})exact(x,134,-20);CHECK(!l.panic&&l.view==Live::playPage&&l.s.guitar==guitar&&l.s.vol==volume&&l.s.bpm==bpm&&l.s.sync==1);}
  gesture(510,595);CHECK(!l.s.latch);gesture(510,622);gesture(510,690);CHECK(!l.s.latch);gesture(510,595);CHECK(l.s.latch==1);
  CHECK(!l.s.layout);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/OldKeys_090.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  // Seven Parts, and nothing below or above them where buttons used to be.
  {const int base=l.s.base,part=l.s.part;for(int x:{665,712,1136,1290})for(int y:{640,725})gesture(x,y);CHECK(l.s.base==base&&l.s.part==part&&!l.s.layout&&!l.fillButton);
   for(int i=0;i<7;i++){gesture(690+105*i,690);CHECK(l.s.part==i&&l.request==i);}l.s.part=part;l.request=part;}
  l.s.layout=2;
  auto* keys=dynamic_cast<MidiKeyboardComponent*>(ui->getChildComponent(0));CHECK(keys);ui->resized();
  CHECK(keys->getRangeStart()==35&&keys->getRangeEnd()==84&&std::abs(keys->getRectangleForKey(84).getRight()-float(keys->getWidth()))<1.f&&keys->getRectangleForKey(35).getX()==0.f);
  // A click plays, and notes from outside light the same keys.
  // Without a window on the screen JUCE takes no clicks, so this enters one step later.
  auto click=[&](int note,bool down){if(down)l.keyboard.noteOn(1,note,100/127.f);else l.keyboard.noteOff(1,note,0);};
  l.s.sync=0;l.panic=true;run(100,{});click(69,true);CHECK(run(2400,{})>0&&l.display==9*34);click(69,false);run(100,{});CHECK(l.keys.down==0);
  run(100,{38,62,66,69});CHECK(l.keyboard.isNoteOn(1,38)&&l.keyboard.isNoteOn(1,66));run(6000,{});CHECK(l.activePart==1&&l.display==2*34);
  CHECK(l.peak[0]>.001f&&l.peak[1]>.001f);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Keys_090.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  run(100,{-38,-62,-66,-69});CHECK(!l.keyboard.isNoteOn(1,38));
  run(100,{62});CHECK(l.keyboard.isNoteOn(1,62));l.panic=true;run(100,{});CHECK(!l.keyboard.isNoteOn(1,62));
  click(35,true);run(4800,{});CHECK(run(100,{})==0&&l.display==-1);click(35,false);run(100,{});
  l.s.sync=1;l.s.layout=0;l.request=0;run(400,{});l.s.part=0;l.panic=true;run(100,{});
 }
 {
  auto& pat=l.s.patterns[l.s.style][l.activePart][0];l.fillButton=false;
  const int swing=l.s.swing16,feel=l.s.knob[2],touch=l.s.touch,slash=l.s.slash;
  // Where Shuffle was there is the velocity limiter, with its lamp above.
  auto& most=l.s.limit;CHECK(!l.s.limitOn&&most==95);gesture(1100,238);CHECK(l.s.limitOn==1);gesture(1160,238);CHECK(l.s.limitOn==1);
  gesture(1100,322,-40);CHECK(most==115);gesture(1100,322,-900);CHECK(most==127);gesture(1100,370,900);CHECK(most==1);gesture(1100,322,0,2);CHECK(most==95&&l.s.limitOn==1);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Limiter.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  gesture(1100,238);CHECK(!l.s.limitOn);
  CHECK(l.s.swing16==swing&&l.s.knob[2]==feel);gesture(510,650);CHECK(l.s.touch==1-touch);
  // Footprint and Bass below the styles, and the gaps between them and the time signature.
  const int print=l.s.profile;gesture(1492,700);CHECK(l.s.profile==1-print&&l.s.slash==slash);gesture(1492,700);gesture(1640,700);CHECK(l.s.slash==1-slash&&l.s.profile==print);
  const Meter still=l.s.meter(l.s.style);for(int x:{1556,1728,1802})gesture(x,700);CHECK(l.s.profile==print&&l.s.slash==1-slash&&(l.s.meter(l.s.style)==still));
  gesture(510,650);gesture(1640,700);
  {// The roll shows the bars of the time signature, and a click finds the step under it.
   const int style=l.s.style;const Meter own=l.s.meter(style);gesture(180,833);gesture(1303,790);auto& cells=l.s.patterns[style][l.activePart][0];const int y=847+6*27+10;
   for(Meter m:{Meter{3,4},Meter{6,8},Meter{7,8},Meter{12,8},Meter{8,4},Meter{2,8},Meter{4,4}}){
    l.s.setMeter(style,m);const int size=m.steps();CHECK(m.valid()&&l.s.meter(style)==m);
    for(int i:{0,1,size/2,size-1}){auto& c=cells.grid[0][spot(0,i)];const int was=c[Velocity];const int x=217+(2*i+1)*1648/(2*size);
     gesture(x,y,0,2);CHECK((c[Velocity]!=0)==(was==0));gesture(x,y,0,2);CHECK((c[Velocity]!=0)==(was!=0));if(was)c.val[Velocity]=int16_t(was);}
    if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Meter_"+String(m.top)+"_"+String(m.bottom)+".png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
   }
   l.s.setMeter(style,own);cells.restore(style,l.activePart,false,classicSet);
   {// In sixteenths a click takes the first half of a cell, but still finds a hit in the other.
    const int part=l.activePart;auto press=[&](int i,int k){gesture(217+(2*i+1)*1648/(2*steps),847+(6-k)*27+10,0,2);};auto clear=[](Pattern& p){for(auto& row:p.grid)for(auto& c:row)c.val[Velocity]=0;};
    clear(cells);gesture(180,833);press(5,0);CHECK(cells.grid[0][4][Velocity]&&!cells.grid[0][5][Velocity]);press(4,0);CHECK(!cells.grid[0][4][Velocity]);
    cells.grid[0][5].reset(0,90);press(5,0);CHECK(!cells.grid[0][5][Velocity]&&!cells.grid[0][4][Velocity]);press(31,2);CHECK(cells.grid[2][30][Velocity]);
    // A pattern with a hit in between opens in 32nds by itself, others do not.
    const int next=(style+1)%30,third=(style+2)%30;auto &p=l.s.patterns[next][part][0],&q=l.s.patterns[third][part][0];clear(p);clear(q);p.grid[1][7].reset(1,90);p.length=1;q.length=1;q.grid[1][spot(1,7)].reset(1,90);
    l.s.style=next;press(5,0);CHECK(p.grid[0][5][Velocity]&&!p.grid[0][4][Velocity]);l.s.style=third;press(5,0);CHECK(q.grid[0][4][Velocity]&&!q.grid[0][5][Velocity]);
    for(int id:{next,third})l.s.patterns[id][part][0].restore(id,part,false,classicSet);
    l.s.style=style;cells.restore(style,part,false,classicSet);gesture(180,833);press(5,0);CHECK(cells.grid[0][5][Velocity]);cells.restore(style,part,false,classicSet);
   }
  }
  // The words above the roll change between the Part and its fill.
  gesture(1090,790);CHECK(l.fillButton);gesture(1250,790);CHECK(pat.length==1);gesture(1090,790);CHECK(!l.fillButton);
  gesture(1250,790);CHECK(pat.length==2&&pat.grid[0][32][Velocity]==pat.grid[0][0][Velocity]);
  gesture(1351,790);gesture(217+51*5+20,847+6*27+10,0,2);CHECK(pat.grid[0][32+5][Velocity]==90&&!pat.grid[0][5][Velocity]);
  {// The display follows the bar that plays, and a tab picked by hand waits for the next one.
   auto tick=[&]{dynamic_cast<Timer*>(ui.get())->timerCallback();};auto shows=[&](int bar){const int k=0,i=1;auto& c=pat.grid[k][bar*steps+i];const int was=c[Velocity];gesture(217+i*1648/steps+20,847+6*27+10,0,2);const bool hit=(c[Velocity]!=0)!=(was!=0);gesture(217+i*1648/steps+20,847+6*27+10,0,2);return hit;};
   tick();l.cursorBar=1;tick();CHECK(shows(1));gesture(1303,790);tick();CHECK(shows(0));l.cursorBar=0;tick();CHECK(shows(0));l.cursorBar=1;tick();CHECK(shows(1));l.cursorBar=0;tick();gesture(1351,790);CHECK(shows(1));
  }
  gesture(284+7*60+20,790);gesture(217+51*5+20,1139-36);CHECK(std::abs(pat.grid[0][32+5][PickAmount]-51)<=1);
  gesture(284+5*60+20,790);gesture(217+51*5+20,1139-36);CHECK(pat.grid[0][32+5][Strings]==5);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Sequencer_050.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  {// Draw a bend and a volume line in the second bar.
   auto stroke=[&](float x0,float y0,float x1,float y1,int keys){
    Point<float> from(x0*ui->getWidth()/wide,(y0+drop)*ui->getHeight()/high),to(x1*ui->getWidth()/wide,(y1+drop)*ui->getHeight()/high);auto now=Time::getCurrentTime();
    auto event=[&](Point<float> p){return MouseEvent(Desktop::getInstance().getMainMouseSource(),p,ModifierKeys(keys),1,0,0,0,0,ui.get(),ui.get(),now,from,now,1,p!=from);};
    ui->mouseDown(event(from));ui->mouseDrag(event(from+(to-from)*.5f));ui->mouseDrag(event(to));ui->mouseUp(event(to));
   };
   const int left=ModifierKeys::leftButtonModifier,right=ModifierKeys::rightButtonModifier,hits=pat.grid[0][32][Velocity];
   gesture(284+10*60+20,790);stroke(217,1090,1041,1040,left);
   CHECK(pat.flat(BendLine,0)&&pat.line[BendLine][128]==0&&std::abs(pat.line[BendLine][160]-100)<4&&pat.line[BendLine][192]==200&&pat.line[BendLine][200]==0);
   stroke(1041,1040,1453,1140,left|ModifierKeys::shiftModifier);CHECK(std::abs(pat.line[BendLine][208])<14&&pat.line[BendLine][224]==-200);
   if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Bend_080.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
   stroke(1041,1140,1453,1140,right);CHECK(pat.line[BendLine][210]==0&&pat.line[BendLine][191]>190);
   gesture(284+11*60+20,790);stroke(217,1140,1864,1040,left);
   CHECK(pat.line[VolumeLine][128]==0&&std::abs(pat.line[VolumeLine][192]-50)<3&&pat.line[VolumeLine][255]==100&&pat.flat(VolumeLine,0)&&pat.grid[0][32][Velocity]==hits);
   if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Volume_080.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
   gesture(1500,790);CHECK(pat.flat(VolumeLine)&&!pat.flat(BendLine)&&pat.grid[0][32][Velocity]==hits);
   gesture(284+10*60+20,790);gesture(1500,790);CHECK(pat.flat(BendLine));gesture(284+5*60+20,790);
  }
  gesture(1500,790);CHECK(!pat.grid[0][32+5][Velocity]&&pat.grid[0][32][Velocity]);
  gesture(1250,790);CHECK(pat.length==4);gesture(1250,790);CHECK(pat.length==8);
  // Eight bar tabs are narrower. Click the last one and set a hit there.
  gesture(1294+7*21+8,790);{auto& c=pat.grid[0][spot(7,5)];const int was=c[Velocity];gesture(217+51*5+20,847+6*27+10,0,2);CHECK((c[Velocity]!=0)!=(was!=0));}
  gesture(1250,790);CHECK(pat.length==1&&!pat.wide());
  gesture(1250,790);gesture(1600,790);Pattern factory;factory.restore(l.s.style,l.activePart,false);CHECK(pat.sameHits(factory));
  {// The strengths of the strings: a button beside each of the first five strokes, four sliders, and three buttons.
   const int button=847+5*27+12;auto& up=pat.strength[1];auto slider=[](int i){return 226+31+i*98+30;};
   gesture(slider(1),596);CHECK(pat.sameHits(factory));gesture(190,button);gesture(slider(1),596);CHECK(up[1]==50&&up[0]==100&&up[2]==strumFall[1][2]);
   if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Strengths.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
   gesture(slider(3),596,900);CHECK(up[3]==0);gesture(slider(3),596,-900);CHECK(up[3]==100);gesture(slider(3),596,0,2);CHECK(up[3]==strumFall[1][3]);
   gesture(438,733);CHECK(pat.isEven(1)&&!pat.isEven(0));l.audition=-1;gesture(300,733);CHECK(l.audition==1);l.audition=-1;gesture(570,733);CHECK(pat.sameHits(factory));
   // The cross, the same button and a click anywhere else close it. Another button opens another stroke.
   gesture(640,455);gesture(slider(1),596);CHECK(pat.sameHits(factory));for(int n=0;n<2;n++)gesture(190,button);gesture(slider(1),596);CHECK(pat.sameHits(factory));
   gesture(190,button);gesture(190,button+27);gesture(slider(0),596);CHECK(pat.strength[0][0]==50&&up[0]==100);gesture(1000,1175);gesture(slider(1),596);CHECK(pat.strength[0][1]==strumFall[0][1]);
   pat.fall();CHECK(l.audition<0);gesture(80,button);CHECK(l.audition==1);l.audition=-1;
   // Release and Transition have none, so a click there plays them.
   gesture(190,847+12);CHECK(l.audition==6);l.audition=-1;CHECK(pat.sameHits(factory));
  }
  {// Load sound and Save sound open a list each.
   for(int k=0;k<2;k++){
    auto& modal=*ModalComponentManager::getInstance();CHECK(modal.getNumModalComponents()==0);gesture(724+k*142,252-drop);
    CHECK(modal.getNumModalComponents()==1);auto* list=modal.getModalComponent(0);CHECK(list&&list->getWidth()>150&&list->getHeight()>40);
    if(argc>1){Image im=list->createComponentSnapshot(list->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(k?"outputs/Menu_save.png":"outputs/Menu_load.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
    PopupMenu::dismissAllActiveMenus();list->exitModalState(0);CHECK(pat.sameHits(factory));
   }
  }
  {// The picking roll in the same place. A step of 4/4 is 51.5 wide, and C3 is the second row from below.
   auto pull=[&](int x,int y,int dx,int dy){
    const float to=ui->getWidth()/wide;const Point<float> down(x*to,(y+drop)*to);const auto now=Time::getCurrentTime();
    auto event=[&](float share){return MouseEvent(Desktop::getInstance().getMainMouseSource(),down.translated(dx*to*share,dy*to*share),ModifierKeys::leftButtonModifier,1,0,0,0,0,ui.get(),ui.get(),now,down,now,1,share>0);};
    ui->mouseDown(event(0));ui->mouseDrag(event(.5f));ui->mouseDrag(event(1));ui->mouseUp(event(1));
   };
   auto only=[&]{const auto all=pat.score();return all.size()==1?RollNote::unpack(all[0]):RollNote{};};
   gesture(218,790);gesture(639,1061);CHECK((only()==RollNote{8,48,90,2})&&l.tonePreview==48+128*90);l.tonePreview=-1;
   pull(728,1061,206,0);CHECK((only()==RollNote{8,48,90,6}));pull(660,1061,110,-52);CHECK((only()==RollNote{10,52,90,6}));
   gesture(742,1114);{const auto t=only();CHECK(t.velocity>57&&t.velocity<70&&t.at==10);}pull(1035,1009,77,0);CHECK((only().at==10&&only().length==8));
   // The pointer tells where the length is changed.
   {auto over=[&](int x){const float to=ui->getWidth()/wide;const Point<float> at(x*to,(1009+drop)*to);const auto now=Time::getCurrentTime();ui->mouseMove(MouseEvent(Desktop::getInstance().getMainMouseSource(),at,{},1,0,0,0,0,ui.get(),ui.get(),now,at,now,0,false));return ui->getMouseCursor()==MouseCursor(MouseCursor::LeftRightResizeCursor);};
    CHECK(over(1138)&&!over(900)&&!over(1200));}
   // A double-click removes a note. On an empty place it leaves the one that its first click made.
   gesture(760,1009,0,2);CHECK(!pat.hasTones());gesture(760,1009);gesture(760,1009,0,2);CHECK(only().length==8);
   gesture(1510,790);CHECK(!pat.hasTones()&&pat.sameHits(factory));
   // An octave up and down, and a key to listen to.
   gesture(155,1108);gesture(639,1061);CHECK(only().pitch==60);gesture(193,1108);l.tonePreview=-1;gesture(80,1061);CHECK(l.tonePreview==48+128*95);l.tonePreview=-1;
   pat.clearTones();for(int i=0;i<16;i++)pat.add({i*2,std::array{48,55,60,64,67,64,60,55}[size_t(i%8)],i%4?74:96,i%8?2:12});
   gesture(900,1061);gesture(900,1061,0,2);
   if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Notes.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
   // Reset Part empties it, and the strum roll comes back as it was.
   gesture(1600,790);CHECK(!pat.hasTones()&&pat.sameHits(factory));gesture(100,790);gesture(190,847+5*27+12);gesture(1000,1175);CHECK(!pat.hasTones()&&pat.sameHits(factory));l.tonePreview=-1;l.audition=-1;
  }
 }
 if(argc>1){// The cabinet controls of an electric guitar.
  const int before=l.s.guitar;l.s.guitar=10;l.view=Live::synthPage;section(Live::bodyTab);Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Cabinet_070.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));l.view=Live::playPage;l.s.guitar=before;
 }
 {// Choosing a style brings its tempo and swing.
  // The list of genres follows a style that is chosen from outside.
  auto tick=[&]{dynamic_cast<Timer*>(ui.get())->timerCallback();};
  l.s.style=20;tick();gesture(1600,359);CHECK(l.s.style==21&&l.s.bpm==108&&l.s.knob[2]==0&&!l.s.swing16);
  l.s.patterns[21][l.activePart][0].restore(21,l.activePart,false);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Styles_060.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  l.s.style=11;tick();gesture(1600,274);CHECK(l.s.style==10&&l.s.knob[2]==20&&l.s.swing16);
  l.s.style=4;tick();gesture(1600,614);CHECK(l.s.style==4);gesture(1600,274);CHECK(l.s.style==0&&l.s.knob[2]==67&&!l.s.swing16);
 }
 std::cout<<"Tab, controls, course edits, mute, preview, reset and instrument switching passed"<<std::endl;
 if(argc>5){
  auto folder=File::getCurrentWorkingDirectory().getChildFile(argv[5]);CHECK(folder.createDirectory().wasOk());
  auto save=[&](int g,String name,std::initializer_list<std::pair<int,int>> changes){
   auto& p=l.s.patches[g];p.reset(g);
   for(auto [i,v]:changes)p.value[i]=v;
   auto data=SoundFile::encode(l.s,g);p.reset(g);
   auto file=folder.getChildFile(name+".fpluck");MemoryBlock read;
   bool ok=file.replaceWithData(data.getData(),data.getSize())&&file.loadFileAsData(read)&&SoundFile::apply(l.s,read);
   p.reset(g);return ok;
  };
  CHECK(save(1,"01 Cedar Fingerstyle",{{Wave,29},{Hardness,26},{Position,41},{Noise,13},{Reach,37},{Spread,71},{Tone,59},{Size,65},{Depth,79},{Ring,73}}));
  CHECK(save(0,"02 Delta Brass",{{Wave,25},{Bridge,73},{Resonance,67},{Palm,18},{Fret,30},{Hardness,65},{Drive,19},{Size,64},{Depth,83}}));
  CHECK(save(2,"03 Velvet 335",{{Pickup,94},{Tap,72},{Drive,22},{Palm,32},{Spread,21},{Ring,49},{Tone,41},{Reach,43},{Brightness,32}}));
  CHECK(save(15,"04 Aegean Doubles",{{Drift,63},{Spread,23},{Bridge,46},{Brightness,67},{Width,97},{Reach,68},{Sympathy,54}}));
  CHECK(save(21,"05 Mountain Trio",{{Hardness,48},{Spread,26},{Drift,29},{Reach,80},{Noise,27},{Ring,40},{Depth,72},{Size,59}}));
  CHECK(save(17,"06 Silk Oud",{{Position,39},{Hardness,31},{Spread,34},{Drift,29},{Wave,24},{Bridge,28},{Depth,81},{Fret,9},{Tone,54}}));
  l.s.guitar=0;
 }
