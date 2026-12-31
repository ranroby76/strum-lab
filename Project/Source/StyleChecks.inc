{// The hardest stroke of every style, the limiter, and the styles of the user.
 const auto& lib=library();
 auto apart=[](const Settings& x,int a,const Settings& y,int b){for(int p=0;p<7;p++)for(int f=0;f<2;f++)if(!x.forStyle(a,p)[f].sameHits(y.forStyle(b,p)[f]))return true;return false;};
 {// Nothing above 95. Soft strokes stay, and a stroke that was harder than another still is.
  auto loud=std::make_unique<Pattern>(),now=std::make_unique<Pattern>();int softer=0,most=0,moved=0,asSaved=0;
  // A rhythm that ships as the user saved it is not the one in the program. presets.cjs writes the list.
  StringArray saved;if(const auto path=SystemStats::getEnvironmentVariable("FANAN_SAVED",{});path.isNotEmpty()){CHECK(File(path).existsAsFile());File(path).readLines(saved);saved.removeEmptyStrings();}
  for(int id=0;id<lib.size();id++){
   int top=0,was=0;
   if(lib[id].filed&&saved.contains(lib[id].name)){
    for(int p=0;p<7;p++)for(int f=0;f<2;f++){now->restore(id,p,f!=0);for(auto& row:now->grid)for(auto& c:row)CHECK(c[Velocity]<=hardest);for(unsigned t:now->score())CHECK(RollNote::unpack(t).velocity<=hardest);}
    ++asSaved;std::cout<<"A rhythm as saved: "<<lib[id].name<<std::endl;continue;
   }
   for(int p=0;p<7;p++)for(int f=0;f<2;f++){
    // A Part with a new text is measured against that text, and has nothing to compare.
    if(Pattern::rewritten(id,p,f!=0)){now->restore(id,p,f!=0);for(auto& row:now->grid)for(auto& c:row)CHECK(c[Velocity]<=hardest);continue;}
    loud->restore(id,p,f!=0,loudSet);now->restore(id,p,f!=0);CHECK(loud->length==now->length&&loud->feel==now->feel);
    for(int k=0;k<7;k++)for(int i=0;i<cellCount;i++){
     auto &a=loud->grid[k][i],&b=now->grid[k][i];const int x=a[Velocity],y=b[Velocity];
     // A stroke of an arpeggio is a note now, just as hard.
     if(x&&!y){CHECK(pickedStroke(k,a[Strings])&&now->hasTones());bool there=false;for(unsigned t:now->score()){const auto n=RollNote::unpack(t);there=there||(n.at==i&&n.pitch==stringTone(id,a[Strings])&&n.velocity<=hardest);}CHECK(there);was=std::max(was,x);++moved;continue;}
     CHECK((x>0)==(y>0)&&y<=hardest&&y<=x&&(x>60||x==y)&&y==Pattern::gentle(x,Pattern::strongest(id)));top=std::max(top,y);was=std::max(was,x);
     for(int j=0;j<laneCount;j++)if(j!=Velocity&&a[j]!=b[j]){std::cerr<<lib[id].name<<", "<<parts[p]<<(f?" fill":"")<<std::endl;CHECK(false);}
    }
   }
   CHECK(was<=Pattern::strongest(id)&&top<=hardest);softer+=was>hardest;most=std::max(most,was);
  }
  if(std::any_of(lib.entries.begin(),lib.entries.end(),[](const auto& e){return e.filed;}))CHECK(asSaved==saved.size());
  for(int top=96;top<128;top++)for(int v=1;v<=top;v++)CHECK(Pattern::gentle(v,top)>=Pattern::gentle(v-1,top)&&Pattern::gentle(top,top)==hardest);
  std::cout<<"No velocity above "<<hardest<<". "<<softer<<" of "<<lib.size()<<" styles reached up to "<<most<<", "<<moved<<" strokes became notes"<<std::endl;
 }
 {// A project from before keeps its velocities, in every style it uses.
  for(int id:{3,31,33}){
   auto a=std::make_unique<Live>(),b=std::make_unique<Live>();a->s.select(id);MemoryBlock data;a->getStateInformation(data);int set=0;data.copyTo(&set,4,4);CHECK(set==currentSet);
   set=loudSet;data.copyFrom(&set,4,4);b->setStateInformation(data.getData(),int(data.getSize()));CHECK(b->s.style==id);
   auto want=std::make_unique<Pattern>();
   for(int again=0;again<2;again++){
    for(int p=0;p<7;p++)for(int f=0;f<2;f++){want->restore(id,p,f!=0,loudSet);CHECK(b->s.forStyle(id,p)[f].sameHits(*want));}
    MemoryBlock saved;b->getStateInformation(saved);b=std::make_unique<Live>();b->setStateInformation(saved.getData(),int(saved.getSize()));
   }
   // Reset Part brings the new ones.
   b->s.restorePart(id,0,0);want->restore(id,0,false);CHECK(b->s.forStyle(id,0)[0].sameHits(*want));
  }
 }
 auto play=[](int on,int limit,int velocity){
  auto a=std::make_unique<Live>();a->s.sync=0;a->s.latch=1;a->s.layout=2;a->s.guitar=1;a->s.limitOn=on;a->s.limit=limit;a->prepareToPlay(48000,512);
  std::vector<float> all;MidiBuffer m;for(int n:{48,52,55})m.addEvent(MidiMessage::noteOn(1,n,uint8(velocity)),0);
  for(int i=0;i<100;i++){AudioBuffer<float> b(2,480);a->processBlock(b,m);m.clear();all.insert(all.end(),b.getReadPointer(0),b.getReadPointer(0)+480);}
  return all;
 };
 auto energy=[](const std::vector<float>& x){double e=0;for(float v:x)e+=double(v)*v;return e;};
 {// The limiter: off or at 127 it changes nothing, and hard playing comes no louder than it says.
  const auto free=play(0,30,100),wide=play(1,127,100),low=play(1,30,100),hard=play(1,30,127),bare=play(0,30,127);
  CHECK(free==wide&&energy(low)<.5*energy(free)&&energy(low)>0&&energy(bare)>energy(free)&&energy(hard)<.5*energy(free));
  auto a=std::make_unique<Live>(),b=std::make_unique<Live>();CHECK(!a->s.limitOn&&a->s.limit==Settings::usualLimit);
  MemoryBlock plain,data,again;a->s.even(0);a->getStateInformation(plain);int kind=0;plain.copyTo(&kind,0,4);CHECK(kind<0x46534c40);
  a->s.limitOn=1;a->s.limit=41;a->getStateInformation(data);data.copyTo(&kind,0,4);CHECK(kind==0x46534c40);
  b->setStateInformation(data.getData(),int(data.getSize()));CHECK(b->s.limitOn==1&&b->s.limit==41);b->getStateInformation(again);CHECK(again==data);
  b->setStateInformation(plain.getData(),int(plain.getSize()));CHECK(!b->s.limitOn&&b->s.limit==Settings::usualLimit);
 }
 StyleFile::folder().deleteRecursively();
 {// Save as, from a built-in style that was changed. New windows find it in the User genre.
  auto a=std::make_unique<Live>();auto& s=a->s;CHECK(s.ownList().empty());
  s.choose(31);s.bpm=91;s.setMeter(31,{6,8});s.forStyle(31,2)[0].grid[2][3].reset(2,77);s.forStyle(31,2)[0].line[BendLine][5]=50;
  CHECK(StyleFile::save(s,31)<0&&StyleFile::saveAs(s,31," : ")<0&&StyleFile::tidy(" My: first . ")=="My first");
  const int id=StyleFile::saveAs(s,31," My: first . ");CHECK(Settings::isOwn(id)&&s.nameOf(id)=="My first"&&StyleFile::file("My first").existsAsFile()&&s.ownList().size()==1);
  s.select(id);CHECK((s.meter(id)==Meter{6,8})&&!apart(s,id,s,31)&&s.own(id).filed);
  MemoryBlock file;CHECK(StyleFile::file("My first").loadFileAsData(file));
  auto b=std::make_unique<Live>();auto& t=b->s;CHECK(t.ownList().size()==1);const int same=StyleFile::named(t,"MY FIRST");CHECK(same>=0);
  t.choose(same);CHECK(t.bpm==91&&!apart(t,same,s,id)&&(t.meter(same)==Meter{6,8}));
  // Changes belong to the project until they are saved, and travel with it even without the file.
  auto& cell=t.forStyle(same,2)[0].grid[2][3];cell.val[Velocity]=66;MemoryBlock data,again,now;b->getStateInformation(data);
  CHECK(StyleFile::file("My first").loadFileAsData(now)&&now==file);
  for(int gone=0;gone<2;gone++){
   if(gone)StyleFile::folder().deleteRecursively();
   auto c=std::make_unique<Live>();c->setStateInformation(data.getData(),int(data.getSize()));const int there=c->s.style;
   CHECK(Settings::isOwn(there)&&c->s.nameOf(there)=="My first"&&c->s.own(there).filed==!gone&&!apart(c->s,there,t,same)&&c->s.bpm==91);
   c->getStateInformation(again);CHECK(again==data);
   // Another project after it knows nothing of them.
   auto plain=std::make_unique<Live>();MemoryBlock other;plain->getStateInformation(other);c->setStateInformation(other.getData(),int(other.getSize()));
   CHECK(!Settings::isOwn(c->s.style)&&int(c->s.ownList().size())==1-gone);
   if(!gone)CHECK(c->s.forStyle(there,2)[0].grid[2][3][Velocity]==77);
  }
  // Reset Part goes back to what was saved, for the whole Part or a row.
  t.restoreRow(same,2,2,0,0);CHECK(cell[Velocity]==77);cell.val[Velocity]=66;t.restorePart(same,2,0);CHECK(cell[Velocity]==77&&!apart(t,same,s,id));
  now.reset();cell.val[Velocity]=66;CHECK(StyleFile::save(t,same)==same&&StyleFile::file("My first").loadFileAsData(now)&&now!=file);
  // Under another name the first one is as it was saved.
  cell.val[Velocity]=55;const int second=StyleFile::saveAs(t,same,"Second");CHECK(second>=0&&second!=same&&cell[Velocity]==66&&t.forStyle(same,2)[0].grid[2][3][Velocity]==66);
  t.select(second);CHECK(t.forStyle(second,2)[0].grid[2][3][Velocity]==55&&t.ownList().size()==2&&t.nameOf(t.ownList()[1])=="Second");
  // Load: the same one again, and another with a name that is taken.
  CHECK(StyleFile::bring(t,now)==same);const int copy=StyleFile::bring(t,file);CHECK(copy>=0&&copy!=same&&t.nameOf(copy)=="My first 2"&&t.forStyle(copy,2)[0].grid[2][3][Velocity]==77&&StyleFile::file("My first 2").existsAsFile());
  // Clear leaves the style alone and starts an empty one, once.
  t.choose(20);auto& kept=t.forStyle(20,0)[0];kept.grid[1][1].reset(1,44);const int blank=StyleFile::blank(t);CHECK(Settings::isOwn(blank)&&blank!=copy&&kept.grid[1][1][Velocity]==44);
  const int tempo=t.bpm;t.choose(blank);CHECK(t.bpm==tempo&&!t.own(blank).filed&&t.extras[blank-styleCount].load()->empty()&&t.nameOf(blank)=="New Style"&&(t.meter(blank)==t.meter(20)));
  t.select(20);CHECK(StyleFile::blank(t)==blank);t.select(same);CHECK(StyleFile::blank(t)==blank&&t.forStyle(same,2)[0].grid[2][3][Velocity]==66);
  t.select(blank);t.forStyle(blank,0)[0].grid[0][0].reset(0,90);t.select(20);const int next=StyleFile::blank(t);CHECK(next!=blank&&t.nameOf(next)=="New Style 2");
  t.select(blank);CHECK(StyleFile::blank(t)==blank&&t.forStyle(blank,0)[0].empty(0));
  t.forStyle(blank,0)[0].grid[0][0].reset(0,90);CHECK(StyleFile::saveAs(t,blank,"Third")==blank&&t.nameOf(blank)=="Third"&&t.own(blank).filed&&StyleFile::file("Third").existsAsFile());
  // Damaged files are refused.
  for(size_t n=0;n<file.getSize();n+=n<200?1:61){MemoryBlock cut(file.getData(),n);Settings::Own o;Meter m;CHECK(!StyleFile::read(cut,o,m));}
  Random random(5);for(int n=0;n<400;n++){auto bad=file;for(int j=0;j<3;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));Settings::Own o;Meter m;auto e=std::make_unique<Settings::Extra>(Library::ownFirst);
   if(StyleFile::read(bad,o,m,e.get()))for(auto& pair:e->part)for(auto& pat:pair)for(int k=0;k<7;k++)for(auto& c:pat.grid[k])for(int j=0;j<laneCount;j++)CHECK(c[j]>=0&&c[j]<=laneMax(k,j));}
  for(int n=0;n<150;n++){auto bad=data;for(int j=0;j<3;j++)bad[int(bad.getSize())-1-random.nextInt(4000)]=char(random.nextInt(256));b->setStateInformation(bad.getData(),int(bad.getSize()));CHECK(t.style<Library::idCount&&t.limit>=1&&t.limit<=127);b->prepareToPlay(48000,512);}
  // There is an end to the room, and it is no accident.
  auto full=std::make_unique<Live>();int made=0;for(int n=0;n<Library::ownMost+3;n++){const int at=StyleFile::blank(full->s);if(at<0)break;full->s.select(at);full->s.forStyle(at,0)[0].grid[0][0].reset(0,90);full->s.select(0);++made;}
  CHECK(made+4==Library::ownMost&&int(full->s.ownList().size())==Library::ownMost);
 }
 {// The User genre on the screen.
  auto tick=[&]{dynamic_cast<Timer*>(ui.get())->timerCallback();};l.view=Live::playPage;StyleFile::scan(l.s);
  const auto mine=l.s.ownList();CHECK(mine.size()==4);const int before=l.s.style;l.s.choose(mine[1]);tick();gesture(1600,274);CHECK(l.s.style==mine[0]);gesture(1600,274+85*2);CHECK(l.s.style==mine[2]);
  // An empty place of the list does nothing. The genre after it is the first one.
  gesture(1600,614);CHECK(l.s.style==mine[2]);l.s.limitOn=1;
  if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/User.png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}
  l.s.limitOn=0;gesture(1847,184);gesture(1600,274);CHECK(l.s.style==0);gesture(1456,185);gesture(1600,274);CHECK(l.s.style==mine[0]);
  StyleFile::folder().deleteRecursively();l.s.select(before);StyleFile::scan(l.s);tick();CHECK(l.s.ownList().empty());
 }
 std::cout<<"Velocities, limiter and the user's own styles passed"<<std::endl;
}
