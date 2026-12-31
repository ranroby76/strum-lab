{// The guitars that come with the styles.
 // They are made from StyleSounds.h here. PresetChecks.inc looks at the files.
 const auto& lib=library();const File presets=Presets::elsewhere;Presets::elsewhere=Defaults::elsewhere.getSiblingFile("StrumLiveNoPresets");StyleSound::folder().deleteRecursively();StyleFile::folder().deleteRecursively();
 auto same=[](const Settings& s,const MemoryBlock& data){return SoundFile::whole(s)==data;};
 {// Every built-in style has one, with values that exist, and a file name of its own.
  auto held=std::make_unique<Settings>();auto& s=*held;std::vector<String> names;int kinds[scenes::sceneCount]{};
  for(int i=0;i<SoundFile::stageCount;i++){const auto r=SoundFile::range(i);CHECK(r.least<=r.usual&&r.usual<=r.most&&SoundFile::on(s,i)==r.usual);}
  CHECK(&SoundFile::on(s,SoundFile::place(OnKnobs,KnWidth))==&s.knob[7]&&&SoundFile::on(s,SoundFile::place(OnKnobs,KnTiming))==&s.knob[1]&&&SoundFile::on(s,SoundFile::place(OnReverb,RvMix))==&s.reverb.value[RvMix]
   &&&SoundFile::on(s,SoundFile::place(OnDelay,DlTime))==&s.delay.value[DlTime]&&&SoundFile::on(s,SoundFile::place(OnMod,WaDepth))==&s.mod.value[WaDepth]&&&SoundFile::on(s,SoundFile::place(OnCab,CbLevel))==&s.cab.value[CbLevel]);
  for(int id=0;id<lib.size();id++){
   if(!lib.has(id))continue;
   int found=0;for(auto& x:scenes::styleGuitars)if(x.style==id){++found;++kinds[x.scene];}CHECK(found==1);
   const auto data=StyleSound::original(id);SoundFile::Content c;CHECK(SoundFile::check(data,c)&&c.whole&&c.guitar==styleGuitar(id).guitar&&StyleSound::guitar(s,id)==c.guitar&&StyleSound::stored(s,id)==data);
   const String name=StyleSound::file(s,id).getFileName().toLowerCase();CHECK(name.length()>7&&std::find(names.begin(),names.end(),name)==names.end());names.push_back(name);
  }
  for(int i=0;i<scenes::sceneCount;i++)CHECK(kinds[i]>0||!lib.has(128));
 }
 {// Every built-in style has its level, and it is part of its guitar.
  std::vector<int> met;int louder=0,softer=0;
  for(auto& x:styleTrims){CHECK(x.style>=0&&x.style<Library::capacity&&x.level>=-8&&x.level<=Settings::mostLevel&&std::abs(x.presence)<=40);
   CHECK(std::find(met.begin(),met.end(),x.style)==met.end());met.push_back(x.style);louder+=x.level>0;softer+=x.level<0;}
  CHECK(met.size()==size_t(Library::capacity)&&louder>20&&softer>20);
  int id=-1;for(auto& x:styleTrims)if(library().has(x.style)&&x.level>=3)id=x.style;CHECK(id>=0);const int trim=styleTrim(id).level;
  auto a=std::make_unique<Live>(),b=std::make_unique<Live>();StyleSound::choose(a->s,id);CHECK(a->s.level==trim);
  // With 0 it is a file of the kind before, otherwise a new one. Both come back as they were.
  int kind=0;auto data=SoundFile::whole(a->s);data.copyTo(&kind,0,4);CHECK(kind==SoundFile::levelMagic&&SoundFile::apply(b->s,data)&&b->s.level==trim&&same(b->s,data));
  for(size_t n=data.getSize()-6;n<data.getSize();n++){SoundFile::Content c;CHECK(!SoundFile::check(MemoryBlock(data.getData(),n),c));}
  a->s.level=0;data=SoundFile::whole(a->s);data.copyTo(&kind,0,4);CHECK(kind==SoundFile::wholeMagic&&SoundFile::apply(b->s,data)&&b->s.level==0);
  // An instrument alone leaves the level as it is.
  b->s.level=-5;CHECK(SoundFile::apply(b->s,SoundFile::encode(b->s,9))&&b->s.level==-5);
  // It is kept in the project, below 0 as well. One from before has none.
  for(int n:{-12,-1,0,7,12})for(int even:{0,1,2}){MemoryBlock state,again;a->s.level=n;a->s.balance=even;a->getStateInformation(state);b->s.level=3;b->setStateInformation(state.getData(),int(state.getSize()));
   CHECK(b->s.level==n&&b->s.balance==even);b->getStateInformation(again);CHECK(again==state);}
  for(auto& p:a->s.patches)p.value[RingShape]=0;
  {MemoryBlock state;a->s.level=0;a->s.balance=0;a->getStateInformation(state);const auto bare=state;
   {MemoryOutputStream more(state,true);more.writeInt(0x324c4142);more.writeByte(1);more.writeByte(-4);}
   b->setStateInformation(state.getData(),int(state.getSize()));CHECK(b->s.level==-4&&b->s.balance==1&&b->s.patches[3][RingShape]==0);state=bare;MemoryOutputStream more(state,true);more.writeInt(0x314c4142);more.writeByte(2);more.flush();
   b->s.level=4;b->setStateInformation(state.getData(),int(state.getSize()));CHECK(b->s.level==0&&b->s.balance==2&&b->s.patches[3][RingShape]==0);}
  // A level that was changed and not saved waits in the instance like the rest of the guitar.
  auto c=std::make_unique<Live>();StyleSound::choose(c->s,id);c->s.level=-7;StyleSound::choose(c->s,5);CHECK(c->s.level==styleTrim(5).level);StyleSound::choose(c->s,id);CHECK(c->s.level==-7);
 }
 {// Per-guitar aggression, both preset forms, old presets and DAW recall.
  auto a=std::make_unique<Live>(),b=std::make_unique<Live>();auto& s=a->s;const int g=s.guitar;
  auto& v=s.patches[g].value;const auto old=SoundFile::whole(s);
  for(int edge:{-100,-30,1,100})for(int shape:{0,71,100}){
   v[Aggression]=edge;v[RingShape]=shape;
   for(auto data:{SoundFile::encode(s,g),SoundFile::whole(s)}){
    CHECK(SoundFile::apply(b->s,data));auto& p=b->s.patches[g];
    CHECK(p[Aggression]==edge&&p[RingShape]==shape);
    // 0 is never written this way, and nothing lies beyond the ends of the two.
    SoundFile::Content c;for(int bad:{100,201}){auto wrong=data;wrong[wrong.getSize()-1]=char(bad);CHECK(!SoundFile::check(wrong,c));}
    data[data.getSize()-2]=char(101);CHECK(!SoundFile::check(data,c));
   }
  }
  CHECK(SoundFile::apply(b->s,old)&&b->s.patches[g][Aggression]==0&&SoundFile::whole(b->s)==old);
  for(int i=0;i<modelCount;i++)s.patches[i].value[Aggression]=i*200/(modelCount-1)-100;
  MemoryBlock data,second;a->getStateInformation(data);b->setStateInformation(data.getData(),int(data.getSize()));
  for(int i=0;i<modelCount;i++)CHECK(s.patches[i][Aggression]==b->s.patches[i][Aggression]);
  b->getStateInformation(second);CHECK(data==second);
  for(auto& p:s.patches)p.value[Aggression]=0;
  a->getStateInformation(data);b->setStateInformation(data.getData(),int(data.getSize()));
  for(auto& p:b->s.patches)CHECK(p[Aggression]==0);
  std::cout<<"Aggression preset and project recall passed"<<std::endl;
 }
 {// What Aggression does to a string: the pick only, on every instrument. The rest of the
  // note comes out sample by sample as without it. The limits were measured, with room.
  constexpr int rate=48000,early=rate/50,half=rate/2,late=rate*65/100,all=rate*7/10;
  struct Heard{std::vector<double> x;double highs=0,sum=0;};
  auto voice=std::make_unique<live::dsp::StringVoice>();
  double least[2]{99,99},most[2]{-99,-99};
  for(int g=0;g<modelCount;g++){
   const auto& m=instruments[g];Patch patch;patch.reset(g);
   for(int top:{0,1}){
    const int string=top?m.count()-1:0;
    live::dsp::Pluck h;h.string=string;h.note=m.tuning[size_t(string)];h.life=3*rate;h.release=480;h.amp=1;h.attack=.0017*rate;h.force=.8;h.hold=1;h.seed=12345;
    auto play=[&](int edge){
     patch.value[Aggression]=edge;Params p;p.read(patch);voice->start(h,p,m,rate);
     Heard y;double a=0,b=0;const double k=1-std::exp(-live::dsp::twoPi*2000/rate);
     for(int i=0;i<all;i++){
      live::dsp::Stereo z;voice->tick(z);y.x.push_back(z.l);
      a+=k*(z.l-a);b+=k*(z.l-a-b);const double high=z.l-a-b;
      if(i<early)y.highs+=high*high;
      if(i<half)y.sum+=z.l*z.l;
     }
     return y;
    };
    const Heard none=play(0);double before=-99;
    for(int edge:{-100,-50,0,50,100}){
     const Heard now=play(edge);const double sharper=10*std::log10(now.highs/none.highs),louder=10*std::log10(now.sum/none.sum);
     // Always further in the same direction, and hardly louder or softer as a whole.
     CHECK(sharper>before+.8&&std::abs(louder)<2.5);before=sharper;
     CHECK(edge?now.x!=none.x:now.x==none.x);
     CHECK(std::equal(now.x.begin()+late,now.x.end(),none.x.begin()+late));
     if(edge==-100){CHECK(sharper<(top?-2.:-4.)&&sharper>(top?-7.:-13.));least[top]=std::min(least[top],sharper);}
     if(edge==100){CHECK(sharper>(top?2.:4.)&&sharper<(top?6.5:11.));most[top]=std::max(most[top],sharper);}
     // A sampled pick follows it with its level.
     Params p;p.read(patch);auto course=std::make_unique<live::dsp::Course>();course->next=h;course->queued.level=.5;course->wait=0;live::dsp::Stereo z;course->tick(z,m,p,rate,1);
     CHECK(std::abs(course->contact.level-.5*(1+.006*edge*(top?.72:1.)))<1.e-9);
    }
   }
  }
  std::cout<<"Aggression, first 20 ms above 2 kHz: lowest string "<<least[0]<<" to "<<most[0]<<" dB, highest "<<least[1]<<" to "<<most[1]<<" dB"<<std::endl;
  // In the whole instrument: a strum with the knob moved and put back, or moved while the
  // strings ring, is the one without it. The next strum has the new setting.
  for(int g:{1,7,15}){
   auto strum=[&](int first,int then,int again){
    auto a=std::make_unique<Live>();a->s.guitar=g;a->s.sync=0;a->s.patches[g].value[Aggression]=first;a->prepareToPlay(rate,480);std::vector<float> x;
    for(int n=0;n<150;n++){
     if(n==1)a->s.patches[g].value[Aggression]=then;
     if(n==2||n==100)a->preview=6;
     if(n==50)a->s.patches[g].value[Aggression]=again;
     AudioBuffer<float> b(2,480);MidiBuffer none;a->processBlock(b,none);x.insert(x.end(),b.getReadPointer(0),b.getReadPointer(0)+480);
    }
    return x;
   };
   const auto usual=strum(0,0,0),back=strum(80,0,0),later=strum(0,0,100),sharp=strum(0,100,100);const auto second=std::ptrdiff_t(100*480);
   CHECK(*std::max_element(usual.begin(),usual.end())>.001f&&back==usual);
   CHECK(std::equal(usual.begin(),usual.begin()+second,later.begin())&&!std::equal(usual.begin()+second,usual.end(),later.begin()+second));
   CHECK(!std::equal(usual.begin(),usual.begin()+second,sharp.begin()));
  }
  std::cout<<"Aggression changes the pick and nothing else"<<std::endl;
 }
 {// The release shape: straight in a new instance and in every file without one, kept with each sound.
  auto a=std::make_unique<Live>(),b=std::make_unique<Live>();const int g=a->s.guitar;auto& mine=a->s.patches[g].value[RingShape];auto& other=b->s.patches[g].value[RingShape];SoundFile::Content c;
  mine=100;const auto plain=SoundFile::encode(a->s,g),wide=SoundFile::whole(a->s);other=20;CHECK(SoundFile::apply(b->s,plain)&&other==100);
  for(int level:{0,5})for(int n:{0,37,99}){a->s.level=level;mine=n;
   for(const auto& data:{SoundFile::encode(a->s,g),SoundFile::whole(a->s)}){other=100;CHECK(SoundFile::apply(b->s,data)&&other==n);auto bad=data;bad[bad.getSize()-2]=char(100);bad[bad.getSize()-1]=0;CHECK(!SoundFile::check(bad,c));
    for(size_t cut:{size_t(1),size_t(2),size_t(3)})CHECK(!SoundFile::check(MemoryBlock(data.getData(),data.getSize()-cut),c));CHECK(SoundFile::check(MemoryBlock(data.getData(),data.getSize()-4),c)&&c.values[RingShape]==100);}}
  a->s.level=0;CHECK(SoundFile::encode(a->s,g).getSize()==plain.getSize()+4&&SoundFile::whole(a->s).getSize()==wide.getSize()+4);
  // Every instrument has its own in the project.
  for(int k=0;k<modelCount;k++)a->s.patches[k].value[RingShape]=k*100/(modelCount-1);MemoryBlock state,again;a->getStateInformation(state);b->setStateInformation(state.getData(),int(state.getSize()));
  for(int k=0;k<modelCount;k++)CHECK(b->s.patches[k][RingShape]==k*100/(modelCount-1));b->getStateInformation(again);CHECK(again==state);
  std::cout<<"Release shapes saved and opened"<<std::endl;
 }
 {// Six dB are twice the signal, and nothing else changes. Half the volume keeps it below the soft limit.
  auto play=[](int level){auto a=std::make_unique<Live>();a->s.sync=0;a->s.latch=1;a->s.vol=34;a->s.level=level;for(auto* x:{&a->s.reverb.value[RvOn],&a->s.delay.value[DlOn]})*x=0;a->prepareToPlay(48000,512);double sum=0;
   for(int n=0;n<200;n++){AudioBuffer<float> block(2,512);MidiBuffer m;if(!n)for(int k:{60,64,67})m.addEvent(MidiMessage::noteOn(1,k,uint8(100)),0);a->processBlock(block,m);for(int j=0;j<512;j++)sum+=block.getSample(0,j)*block.getSample(0,j);}return 10*std::log10(sum);};
  const double usual=play(0);CHECK(std::abs(play(6)-usual-6)<.02&&std::abs(play(-12)-usual+12)<.02);std::cout<<"Levels of the styles passed"<<std::endl;
 }
 {// Choosing a style brings its guitar. A new instance opens with the default one, and
  // changes are waiting where they were made.
  auto a=std::make_unique<Live>();auto& s=a->s;const auto start=SoundFile::whole(s);StyleSound::choose(s,42);
  CHECK(s.guitar==9&&s.reverb[RvOn]&&s.bpm==152&&s.guitars.empty()&&same(s,StyleSound::original(42)));
  StyleSound::choose(s,40);CHECK(s.guitar==9&&s.delay[DlOn]&&s.delay[DlFeedback]==42);StyleSound::choose(s,54);CHECK(s.guitar==5&&!s.delay[DlOn]&&s.delay[DlFeedback]==delayDefault(DlFeedback)&&s.guitars.empty());
  StyleSound::choose(s,0);CHECK(s.guitars.empty()&&s.guitar==0&&!s.reverb[RvOn]&&SoundFile::whole(s)!=start);
  StyleSound::choose(s,42);s.guitar=26;s.patches[26].value[Drive]=44;s.knob[KnBody]=71;s.mod.value[ChOn]=1;const auto mine=SoundFile::whole(s);
  StyleSound::choose(s,42);CHECK(same(s,mine));StyleSound::choose(s,5);CHECK(s.guitar==1&&s.knob[KnBody]==54&&!s.mod[ChOn]&&s.guitars.size()==1&&s.guitars.count(42));
  // They travel with the project. Without any it stays a project of the kind before.
  a->s.even(5);MemoryBlock data,again,plain;int kind=0;a->getStateInformation(data);data.copyTo(&kind,0,4);CHECK(kind==0x46534c41);
  auto b=std::make_unique<Live>();b->setStateInformation(data.getData(),int(data.getSize()));b->getStateInformation(again);CHECK(again==data&&b->s.guitar==1&&b->s.style==5);
  StyleSound::choose(b->s,42);CHECK(same(b->s,mine)&&b->s.guitars.empty());
  auto c=std::make_unique<Live>();c->s.even(0);c->getStateInformation(plain);plain.copyTo(&kind,0,4);CHECK(kind<0x46534c40);b->setStateInformation(data.getData(),int(data.getSize()));CHECK(b->s.guitars.size()==1);
  b->setStateInformation(plain.getData(),int(plain.getSize()));CHECK(b->s.guitars.empty());
  // Without the note balance, the level and the release shapes at its end it is complete, so that cut is left out.
  for(size_t n=data.getSize()-40;n<data.getSize();n++)if(n+6+modelCount!=data.getSize()){CHECK(b->s.guitars.empty());b->setStateInformation(data.getData(),int(n));CHECK(b->s.guitars.empty());}
  Random random(11);for(int n=0;n<300;n++){auto bad=data;for(int j=0;j<3;j++)bad[int(bad.getSize())-1-random.nextInt(900)]=char(random.nextInt(256));b->setStateInformation(bad.getData(),int(bad.getSize()));
   for(auto& [id,sound]:b->s.guitars){SoundFile::Content got;CHECK(id>=0&&id<Library::idCount&&SoundFile::check(sound,got));}}
  // A changed start is not lost either.
  c->s.knob[KnWidth]=9;const auto touched=SoundFile::whole(c->s);StyleSound::choose(c->s,42);StyleSound::choose(c->s,0);CHECK(same(c->s,touched));
  // Kept for a built-in style, it is there in every new instance. The original needs no file.
  StyleSound::choose(s,42);CHECK(same(s,mine)&&StyleSound::keep(s)&&StyleSound::file(s,42).existsAsFile()&&StyleSound::guitar(s,42)==26);
  auto d=std::make_unique<Live>();StyleSound::choose(d->s,42);CHECK(same(d->s,mine)&&StyleSound::original(42)!=mine);
  CHECK(SoundFile::apply(d->s,StyleSound::original(42))&&StyleSound::keep(d->s)&&!StyleSound::file(s,42).existsAsFile()&&StyleSound::guitar(s,42)==9);
  // A damaged file is as good as none.
  CHECK(StyleSound::file(s,42).replaceWithText("damaged"));CHECK(StyleSound::stored(s,42)==StyleSound::original(42)&&StyleSound::guitar(s,42)==9);StyleSound::file(s,42).deleteFile();
 }
 {// The user's default for an instrument is what the built-in styles with it build on.
  auto a=std::make_unique<Live>();a->s.patches[9].value[Drive]=37;a->s.reverb.value[RvMix]=77;CHECK(Defaults::save(a->s,9));
  auto b=std::make_unique<Live>();CHECK(b->s.guitar==9&&b->s.reverb[RvMix]==reverbDefault(RvMix));StyleSound::choose(b->s,42);CHECK(b->s.patches[9][Drive]==37&&b->s.reverb[RvMix]==12&&b->s.reverb[RvOn]);
  Defaults::sound(9).deleteFile();Defaults::first().deleteFile();
 }
 {// Own styles: two files with one name, saved and loaded together.
  auto a=std::make_unique<Live>();auto& s=a->s;StyleSound::choose(s,42);s.guitar=12;s.patches[12].value[Tone]=33;s.picks[12].side=1;s.cab.value[CbGain]=61;const auto mine=SoundFile::whole(s);
  const int id=StyleFile::saveAs(s,42,"Night Train");CHECK(id>=0);s.select(id);MemoryBlock style,guitar;
  CHECK(StyleFile::file("Night Train").loadFileAsData(style)&&StyleFile::sound("Night Train").loadFileAsData(guitar)&&guitar==mine&&s.guitars.empty());
  // The built-in style has its own guitar again.
  StyleSound::choose(s,42);CHECK(same(s,StyleSound::original(42)));StyleSound::choose(s,id);CHECK(same(s,mine)&&s.guitars.empty());
  auto b=std::make_unique<Live>();auto& t=b->s;const int there=StyleFile::named(t,"Night Train");CHECK(there>=0&&StyleSound::guitar(t,there)==12);StyleSound::choose(t,there);CHECK(same(t,mine));
  // Save writes both again. A change that was not saved waits, also in the project.
  t.cab.value[CbGain]=20;CHECK(StyleFile::save(t,there)==there);guitar.reset();CHECK(StyleFile::sound("Night Train").loadFileAsData(guitar)&&same(t,guitar)&&guitar!=mine);
  t.cab.value[CbGain]=30;const auto changed=SoundFile::whole(t);StyleSound::choose(t,3);MemoryBlock data;b->getStateInformation(data);
  auto c=std::make_unique<Live>();c->setStateInformation(data.getData(),int(data.getSize()));CHECK(c->s.style==3);StyleSound::choose(c->s,StyleFile::named(c->s,"Night Train"));CHECK(same(c->s,changed));
  // Under a new name the change goes there, and the first one is as it was saved.
  const int second=StyleFile::saveAs(c->s,c->s.style,"Second");CHECK(second>=0);c->s.select(second);CHECK(same(c->s,changed));StyleSound::choose(c->s,StyleFile::named(c->s,"Night Train"));CHECK(same(c->s,guitar));
  // Load: the same pair again, the rhythm with another guitar, and one without any.
  CHECK(StyleFile::bring(t,style,guitar)==there&&StyleFile::bring(t,style)==there);const int other=StyleFile::bring(t,style,mine);CHECK(other>=0&&other!=there&&t.nameOf(other)=="Night Train 2");StyleSound::choose(t,other);CHECK(same(t,mine));
  StyleSound::forget(t,there);CHECK(StyleFile::sound("Night Train").deleteFile()&&StyleSound::guitar(t,there)<0);StyleSound::choose(t,42);StyleSound::choose(t,there);CHECK(same(t,StyleSound::original(42)));
  // The two kinds are in folders of their own, and either file leads to the other.
  CHECK(StyleFile::file("Second").getParentDirectory()!=StyleFile::sound("Second").getParentDirectory()&&StyleFile::partner(StyleFile::file("Second"))==StyleFile::sound("Second"));
  // An own style that is kept in a project brings its guitar to another computer.
  auto e=std::make_unique<Live>();const int kept=StyleFile::named(e->s,"Second");StyleSound::choose(e->s,kept);e->s.forStyle(kept,0)[0].grid[2][2].reset(2,51);StyleSound::choose(e->s,7);e->getStateInformation(data);
  StyleFile::folder().deleteRecursively();auto f=std::make_unique<Live>();f->setStateInformation(data.getData(),int(data.getSize()));const int far=StyleFile::named(f->s,"Second");CHECK(far>=0&&!f->s.own(far).filed);
  StyleSound::choose(f->s,far);CHECK(same(f->s,changed)&&f->s.forStyle(far,0)[0].grid[2][2][Velocity]==51);
  // An empty style starts with the guitar in use, and a slot that is used again forgets the old one.
  const int blank=StyleFile::blank(f->s);CHECK(blank>=0&&blank!=far&&!f->s.guitars.count(blank)&&f->s.forStyle(far,0)[0].grid[2][2][Velocity]==51);
 }
 {// Save writes a built-in style in its place, rhythm and guitar. Nothing goes to the User genre.
  const auto styles=StyleFile::folder().getSiblingFile("Styles");styles.deleteRecursively();StyleFile::folder().deleteRecursively();StyleSound::folder().deleteRecursively();
  auto factory=std::make_unique<Pattern>();MemoryBlock old,fresh,data;
  for(int id:{0,6,31,54}){
   // A project from before, with the style as it came.
   auto before=std::make_unique<Live>();StyleSound::choose(before->s,id);before->getStateInformation(old);
   auto a=std::make_unique<Live>();auto& s=a->s;StyleSound::choose(s,id);CHECK(s.untouched(id)&&!s.hasSaved(id));
   CHECK(StyleFile::keep(s)&&!StyleFile::builtIn(id).existsAsFile()&&!StyleSound::file(s,id).existsAsFile());
   s.forStyle(id,2)[0].grid[1][3].reset(1,33);s.forStyle(id,3)[1].add({4,60,77,8});s.bpm=133;s.knob[2]=11;s.knob[KnWidth]=12;s.setMeter(id,{3,8});const auto mine=SoundFile::whole(s);
   CHECK(StyleFile::keep(s)&&s.hasSaved(id)&&s.style==id&&s.ownList().empty()&&!StyleFile::folder().exists()&&StyleFile::builtIn(id).existsAsFile()&&StyleSound::file(s,id).existsAsFile());
   CHECK(StyleFile::partner(StyleFile::builtIn(id))==StyleSound::file(s,id)&&s.guitars.empty());
   auto has=[&](const Settings& t){return t.forStyle(id,2)[0].grid[1][3][Velocity]==33&&t.forStyle(id,3)[1].hasTones()&&(t.meter(id)==Meter{3,8});};
   // A new instance has it when the style is chosen, and the list shows its tempo and time signature.
   auto b=std::make_unique<Live>();auto& t=b->s;CHECK(t.bpmOf(id)==133&&(t.timeOf(id)==Meter{3,8}));
   // The style a new instance opens with is complete at once.
   if(id==t.style)CHECK(has(t)&&t.bpm==133&&same(t,mine));
   StyleSound::choose(t,id==0?5:0);StyleSound::choose(t,id);
   CHECK(has(t)&&t.bpm==133&&t.knob[2]==11&&same(t,mine));
   // Reset Part goes back to it.
   t.forStyle(id,2)[0].grid[1][3].reset(1,90);t.restorePart(id,2,0);CHECK(has(t));t.forStyle(id,2)[0].grid[1][3].reset(1,90);t.restoreRow(id,2,1,0,0);CHECK(has(t));
   // A project with it brings it along, also where the file is missing.
   b->getStateInformation(fresh);const File f=StyleFile::builtIn(id),kept=f.getSiblingFile("kept");CHECK(f.moveFileTo(kept));
   {auto c=std::make_unique<Live>();CHECK(!c->s.hasSaved(id));c->setStateInformation(fresh.getData(),int(fresh.getSize()));CHECK(has(c->s)&&c->s.bpm==133);}
   CHECK(kept.moveFileTo(f));
   // The older project keeps what it had, also after a look at another style. Saving there replaces the file.
   auto d=std::make_unique<Live>();d->setStateInformation(old.getData(),int(old.getSize()));CHECK(d->s.untouched(id)&&d->s.hasSaved(id));
   d->getStateInformation(data);CHECK(data==old);StyleSound::choose(d->s,id==0?5:0);StyleSound::choose(d->s,id);CHECK(d->s.untouched(id)&&d->s.bpm==lib[id].bpm);
   // The original comes back, and both files go.
   CHECK(StyleFile::revert(t)&&t.untouched(id)&&!t.hasSaved(id)&&t.bpm==lib[id].bpm&&same(t,StyleSound::original(id))&&!f.existsAsFile()&&!StyleSound::file(t,id).existsAsFile());
   CHECK(!StyleFile::builtIn(id).existsAsFile());
  }
  // Two instances that are open together: a rhythm never comes with the guitar of another version.
  for(int id:{6,31}){
   auto a=std::make_unique<Live>(),b=std::make_unique<Live>();auto& s=a->s;auto& t=b->s;const int other=0;
   auto hit=[&](Settings& x)->Cell&{return x.forStyle(id,2)[0].grid[1][3];};
   auto save=[&](int velocity,int bpm,int width){hit(s).reset(1,velocity);s.bpm=bpm;s.knob[KnWidth]=width;return StyleFile::keep(s);};
   auto look=[&](Settings& x){StyleSound::choose(x,other);StyleSound::choose(x,id);};
   StyleSound::choose(s,id);StyleSound::choose(t,id);StyleSound::choose(t,other);
   CHECK(save(33,133,12));StyleSound::choose(t,id);CHECK(hit(t)[Velocity]==33&&t.bpm==133&&same(t,SoundFile::whole(s)));StyleSound::choose(t,other);
   CHECK(save(44,140,13));StyleSound::choose(t,id);CHECK(hit(t)[Velocity]==44&&t.bpm==140&&same(t,SoundFile::whole(s)));
   // A rhythm that was changed here stays.
   t.forStyle(id,2)[0].grid[2][5].reset(2,51);StyleSound::choose(t,other);CHECK(save(55,140,13));StyleSound::choose(t,id);
   CHECK(hit(t)[Velocity]==44&&t.forStyle(id,2)[0].grid[2][5][Velocity]==51);
   // So does the style in use while the other one saves, with the guitar it has.
   auto c=std::make_unique<Live>();StyleSound::choose(c->s,id);CHECK(hit(c->s)[Velocity]==55);CHECK(save(66,140,14));look(c->s);CHECK(hit(c->s)[Velocity]==55&&c->s.knob[KnWidth]==13);
   // The original comes back everywhere.
   auto d=std::make_unique<Live>();StyleSound::choose(d->s,id);CHECK(hit(d->s)[Velocity]==66);StyleSound::choose(d->s,other);
   CHECK(StyleFile::revert(s));StyleSound::choose(d->s,id);CHECK(d->s.untouched(id)&&d->s.bpm==lib[id].bpm&&same(d->s,StyleSound::original(id)));
   // One that had the program's version in use keeps both parts of it.
   CHECK(save(77,150,15));look(d->s);CHECK(d->s.untouched(id)&&d->s.bpm==lib[id].bpm&&same(d->s,StyleSound::original(id)));CHECK(StyleFile::revert(s));
  }
  {// A guitar that was saved alone for the opening style comes with it as well.
   auto a=std::make_unique<Live>();const int first=a->s.style;StyleSound::choose(a->s,first);a->s.knob[KnWidth]=12;const auto mine=SoundFile::whole(a->s);CHECK(StyleSound::keep(a->s));
   auto b=std::make_unique<Live>();CHECK(b->s.style==first&&same(b->s,mine)&&b->s.untouched(first));CHECK(StyleSound::file(b->s,first).deleteFile());
  }
  // Damaged files and those in the wrong place are left alone.
  auto a=std::make_unique<Live>();StyleSound::choose(a->s,3);a->s.bpm=77;CHECK(StyleFile::keep(a->s));const File f=StyleFile::builtIn(3);CHECK(f.copyFileTo(StyleFile::builtIn(4))&&StyleFile::builtIn(7).replaceWithText("nothing"));
  {auto b=std::make_unique<Live>();CHECK(b->s.saved.size()==1&&b->s.hasSaved(3));}
  // Save as still makes a style of the user.
  const int copy=StyleFile::saveAs(a->s,3,"Mine");CHECK(copy>=0&&Settings::isOwn(copy)&&StyleFile::file("Mine").existsAsFile());
  styles.deleteRecursively();StyleFile::folder().deleteRecursively();StyleSound::folder().deleteRecursively();
 }
 {// Files of sounds: cut and damaged ones are refused, or hold only values that exist.
  auto s=std::make_unique<Settings>();s->guitar=4;s->picks[4].side=1;s->picks[4].bank[0].hand.choose(3);const auto good=SoundFile::whole(*s);SoundFile::Content c;CHECK(SoundFile::check(good,c)&&good.getSize()<=size_t(SoundFile::bytes));
  for(size_t n=0;n<good.getSize();n++)CHECK(!SoundFile::check(MemoryBlock(good.getData(),n),c));auto longer=good;longer.append("xx",2);CHECK(!SoundFile::check(longer,c));
  // An instrument alone leaves the effects and the knobs as they are.
  s->reverb.value[RvOn]=1;s->knob[KnPick]=3;CHECK(SoundFile::apply(*s,SoundFile::encode(*s,17))&&s->guitar==17&&s->reverb[RvOn]&&s->knob[KnPick]==3);CHECK(SoundFile::apply(*s,good)&&s->guitar==4&&!s->reverb[RvOn]&&s->knob[KnPick]==initKnob[KnPick]&&s->picks[4].side==1);
  Random random(3);for(int n=0;n<2000;n++){auto bad=good;for(int j=0;j<2;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));if(SoundFile::apply(*s,bad))for(int i=0;i<SoundFile::stageCount;i++){const auto r=SoundFile::range(i);const int v=SoundFile::on(*s,i);CHECK(v>=r.least&&v<=r.most);}}
 }
 {// On the screen a click on a style brings its guitar as well.
  auto tick=[&]{dynamic_cast<Timer*>(ui.get())->timerCallback();};l.view=Live::playPage;StyleSound::choose(l.s,20);tick();gesture(1600,274+85*2);CHECK(l.s.style==22&&l.s.guitar==5&&l.s.reverb[RvOn]);
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Style_guitar.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  StyleSound::choose(l.s,0);l.s.guitars.clear();tick();
 }
 {// How loud every style is with its guitar, over two bars of a held chord.
  auto a=std::make_unique<Live>();auto& s=a->s;s.sync=0;s.latch=1;s.layout=2;std::vector<std::pair<float,int>> peaks;
  for(int id=0;id<lib.size();id++){
   if(!lib.has(id))continue;
   StyleSound::choose(s,id);a->prepareToPlay(44100,1024);MidiBuffer m;for(int n:{48,52,55})m.addEvent(MidiMessage::noteOn(1,n,uint8(100)),0);
   float peak=0;const int blocks=int(2*60./s.bpm*s.meter(id).quarters()*44100/1024)+1;
   for(int i=0;i<blocks;i++){AudioBuffer<float> b(2,1024);a->processBlock(b,m);m.clear();for(int k=0;k<2;k++)for(int j=0;j<1024;j++)CHECK(std::isfinite(b.getSample(k,j)));peak=std::max(peak,b.getMagnitude(0,1024));}
   CHECK(peak>.001f&&peak<=1.f);peaks.push_back({Decibels::gainToDecibels(peak),id});
  }
  CHECK(s.guitars.empty());std::sort(peaks.begin(),peaks.end());
  std::cout<<"Styles with their guitars: middle "<<peaks[peaks.size()/2].first<<" dB. Softest:";for(int i=0;i<5;i++)std::cout<<" "<<lib[peaks[size_t(i)].second].name<<" "<<peaks[size_t(i)].first;
  std::cout<<". Loudest:";for(int i=1;i<6;i++)std::cout<<" "<<lib[peaks[peaks.size()-size_t(i)].second].name<<" "<<peaks[peaks.size()-size_t(i)].first;std::cout<<std::endl;
 }
 Presets::elsewhere=presets;std::cout<<"Guitars of the styles passed"<<std::endl;
}
