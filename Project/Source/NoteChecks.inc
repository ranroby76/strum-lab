{// The picking roll: single notes over a C chord, played by the second guitar.
 {// Where the notes go. Over C they stay, other chords take them along.
  auto is=[](Chord c,std::initializer_list<std::pair<int,int>> all){for(auto [from,to]:all)if(toneFor(from,c,40)!=to){std::cerr<<roots[c.root]<<names[c.q]<<": "<<from<<" went to "<<toneFor(from,c,40)<<", not "<<to<<std::endl;return false;}return true;};
  CHECK(is({0,0},{{40,40},{43,43},{48,48},{50,50},{52,52},{55,55},{57,57},{60,60},{64,64},{84,84},{59,60}}));
  CHECK(is({9,8},{{48,45},{52,48},{51,48},{55,52},{60,57},{64,60}}));
  CHECK(is({4,8},{{48,40},{52,43},{55,47},{60,52},{43,47}}));
  CHECK(is({7,19},{{48,43},{52,47},{55,50},{58,53},{59,53}}));CHECK(is({0,2},{{58,59},{59,59}}));
  CHECK(is({2,32},{{48,50},{52,55},{55,57}}));CHECK(is({11,17},{{48,47},{52,50},{55,53}}));
  CHECK(is({7,0,11},{{48,47},{60,55},{52,47}}));
 }
 {// Every note, chord and instrument finds a string, and notes that start together take one each.
  auto s=std::make_unique<Settings>();auto player=std::make_unique<dsp::Player>();int folded=0,all=0;
  for(int g=0;g<modelCount;g++){
   player->reset();player->prepare(g,s->patches[g],48000);const auto& m=instruments[g];
   const int lowest=*std::min_element(m.tuning.begin(),m.tuning.begin()+m.count());
   for(int root=0;root<12;root++)for(int q:{0,8,17,19,31,32})for(int n=lowTone;n<=highTone;n++){
    unsigned taken=0;const Chord chord{root,q};const int i=player->pluck(chord,n,90,.2,uint32_t(n),false,*s,taken);
    CHECK(i>=0&&i<m.count()&&taken==1u<<i);
    const int note=player->strings[i].next.note-12*player->patch.course(i,Octave),want=toneFor(n,chord,lowest),fret=note-player->tuned.open[i];
    CHECK(fret>=0&&fret<=dsp::Player::frets&&note<=want&&(want-note)%12==0);folded+=note!=want;++all;
    if(n%5==0){dsp::Stereo z;for(int k=0;k<64;k++)z=player->tick();CHECK(std::isfinite(z.l)&&std::isfinite(z.r));}
   }
   unsigned taken=0;int found=0;for(int n:{48,52,55,60,64,67})found+=player->pluck({0,0},n,90,.2,1,false,*s,taken)>=0;
   CHECK(found>=std::min(3,m.count())&&std::popcount(taken)==found);
  }
  std::cout<<all<<" notes on "<<modelCount<<" instruments, "<<folded<<" an octave or more lower for want of frets"<<std::endl;
  // The guitar has all the notes of the usual picking where they are written.
  player->reset();player->prepare(1,s->patches[1],48000);for(int n:{48,52,55,60,64,67,72,76}){unsigned taken=0;const int i=player->pluck({0,0},n,90,.2,1,false,*s,taken);CHECK(player->strings[i].next.note==n);}
  // The same note takes the same string again. Muted strings stay out, and with all of them muted nothing plays.
  unsigned a=0,b=0;player->pluck({0,0},60,90,1,1,false,*s,a);for(int k=0;k<4800;k++)player->tick();player->pluck({0,0},60,90,1,2,true,*s,b);CHECK(a==b);
  for(int i=0;i<6;i++)s->patches[1].value[lane(i,Mute)]=1;player->prepare(1,s->patches[1],48000);unsigned none=0;CHECK(player->pluck({0,0},60,90,1,3,false,*s,none)<0&&!none);
 }
 {// A note keeps its string until it has had its full length, whatever starts meanwhile.
  auto s=std::make_unique<Settings>();auto a=std::make_unique<dsp::Player>(),b=std::make_unique<dsp::Player>();
  auto both=[&](int g){for(auto* p:{a.get(),b.get()}){p->reset();p->prepare(g,s->patches[g],48000);}};auto run=[&](int n){for(int k=0;k<n;k++){a->tick();b->tick();}};
  auto play=[&](Chord c,int note,double seconds){static uint32_t at=0;unsigned taken=0;return a->pluck(c,note,90,seconds,++at,false,*s,taken,b.get());};
  auto busy=[&]{int n=0;for(auto* p:{a.get(),b.get()})for(int i=0;i<6;i++)n+=p->toGo(i)>0;return n;};
  for(int g:{1,2,3,10,16,26,31}){
   if(g>=modelCount)continue;const int strings=instruments[g].count();
   // A long note, and others that start while it sounds.
   both(g);const int first=play({0,0},60,2.);CHECK(first>=0&&busy()==1);run(2400);
   for(int n:{64,67}){CHECK(play({0,0},n,.1)>=0);run(480);}
   CHECK(a->toGo(first)>48000&&a->strings[first].note==a->heard(first,toneFor(60,{0,0},*std::min_element(instruments[g].tuning.begin(),instruments[g].tuning.begin()+strings))));
   // It ends when it should, and its string is free again.
   run(96000);CHECK(busy()==0);
  }
  // Ten long notes on six strings.
  both(1);{int n=0;for(int note:{48,52,55,60,64,67,72,76,50,57}){CHECK(play({0,0},note,2.)>=0);run(480);CHECK(busy()==++n);}}
  // Another chord does not cut it off, and the same note again, even a short one, does not end it early.
  both(1);const int i=play({0,0},60,2.);run(4800);CHECK(play({2,0},64,.2)>=0);run(4800);CHECK(a->toGo(i)>80000);
  both(1);CHECK(play({0,0},60,2.)==i);run(4800);CHECK(play({0,0},60,.1)==i);run(480);CHECK(a->toGo(i)>85000&&busy()==1);
  // The Sustain knob does not shorten it.
  s->knob[3]=0;both(1);CHECK(play({0,0},60,2.)==i&&a->toGo(i)>=96000);s->knob[3]=initKnob[3];
  // Longer than five seconds. Notes in a row share their string.
  both(1);CHECK(play({0,0},60,8.)==i);run(7*48000);CHECK(a->toGo(i)>40000);run(48000*3);CHECK(!busy());
  both(1);for(int n=0;n<4;n++){CHECK(play({0,0},n%2?62:60,.25)>=0);run(12000);}CHECK(!b->sounding());
 }
 bool placed=true;auto notes=[&](Pattern& p,std::initializer_list<RollNote> all){p.clearTones();for(auto& t:all)placed=placed&&p.add(t)>=0;};
 {// The list of a pattern.
  for(const RollNote t:{RollNote{0,lowTone,1,1},RollNote{255,highTone,127,256},RollNote{77,60,64,33}})CHECK(t.valid()&&RollNote::unpack(t.pack())==t);
  for(const RollNote t:{RollNote{256,60,90,1},RollNote{0,lowTone-1,90,1},RollNote{0,highTone+1,90,1},RollNote{0,60,0,1},RollNote{0,60,128,1},RollNote{0,60,90,0},RollNote{0,60,90,257}})CHECK(!t.valid()&&!t.pack());
  auto p=std::make_unique<Pattern>(),q=std::make_unique<Pattern>();p->blank();q->blank();CHECK(!p->hasTones()&&p->empty(0));
  notes(*p,{{8,60,90,2},{0,48,90,4},{0,52,80,4}});CHECK(p->hasTones()&&!p->empty(0)&&!p->sameHits(*q));
  notes(*q,{{0,52,80,4},{8,60,90,2},{0,48,90,4}});CHECK(p->sameHits(*q));CHECK(p->add({0,48,70,4})>=0&&p->score().size()==3&&!p->sameHits(*q));
  // More bars repeat them, as they do the strokes. Fewer keep them out of the way.
  p->resize(2);CHECK(p->score().size()==6);p->clearTones(1);CHECK(p->score().size()==3&&p->empty(1));p->resize(8);CHECK(p->score().size()==12);
  q->copy(*p);CHECK(q->score()==p->score());p->clearTones();CHECK(p->score().empty());
  for(int i=0;i<Pattern::mostTones;i++)CHECK(p->add({i,60,90,1})>=0);CHECK(p->add({0,61,90,1})<0&&p->add({0,60,30,1})>=0);
  p->restore(4,2,false);CHECK(!p->hasTones());
 }
 {// The arpeggios of the built-in styles. First what a single string plays over C, on every instrument.
  auto s=std::make_unique<Settings>();auto player=std::make_unique<dsp::Player>();const auto& lib=library();
  for(int g=0;g<modelCount;g++){
   s->patches[g].reset(g);player->reset();player->prepare(g,s->patches[g],48000);const auto& m=instruments[g];const int lowest=*std::min_element(m.tuning.begin(),m.tuning.begin()+m.count());
   for(int two=0;two<2;two++)for(int zone=firstPicked;zone<firstPicked+pickedZones;zone++){
    Chord c{0,0};c.power=two!=0;auto grip=player->hold(c);player->select(zone,grip,c);int note=-1,strings=0;for(int i=0;i<m.count();i++)if(grip[i]>=0){note=grip[i];++strings;}
    const int want=toneFor(stringTones[two][g][zone-firstPicked],c,lowest);if(strings!=1||note!=want)std::cerr<<m.name<<(two?" power":"")<<" "<<zones[zone]<<": "<<note<<", in the table "<<want<<std::endl;CHECK(strings==1&&note==want);
   }
  }
  // Then every Part of them: each stroke is a note, at the same place and as hard, and no two of a pitch overlap.
  auto old=std::make_unique<Pattern>(),now=std::make_unique<Pattern>();int parted=0,count=0;
  for(int id=0;id<lib.size();id++)for(int p=0;p<7;p++)for(int f=0;f<2;f++){
   old->restore(id,p,f!=0,strokeSet);now->restore(id,p,f!=0);CHECK(!old->hasTones());
   if(Pattern::rewritten(id,p,f!=0)){CHECK(!now->sameHits(*old)&&now->length==old->length&&now->hasTones()==Pattern::picked(id,p));if(!f)parted+=Pattern::picked(id,p);else count+=int(now->score().size());continue;}
   // A tune comes on top of the strokes, which are the same.
   if(Pattern::tuned(id,p,f!=0)){CHECK(!Pattern::picked(id,p)&&(f||now->hasTones()));count+=int(now->score().size());now->clearTones();CHECK(now->sameHits(*old));continue;}
   if(!Pattern::picked(id,p)){CHECK(now->sameHits(*old));continue;}
   parted+=!f;const auto score=now->score();CHECK((f||!score.empty())&&now->length==old->length&&now->feel==old->feel);std::set<std::pair<int,int>> places;
   for(int k=0;k<7;k++)for(int i=0;i<cellCount;i++){
    auto &a=old->grid[k][i],&b=now->grid[k][i];if(!a[Velocity]){CHECK(!b[Velocity]);continue;}
    if(!pickedStroke(k,a[Strings])){CHECK(f&&b[Velocity]==a[Velocity]&&b[Strings]==a[Strings]);continue;}
    CHECK(!b[Velocity]);const std::pair<int,int> at{i,stringTone(id,a[Strings])};places.insert(at);bool there=false;for(unsigned x:score){const auto t=RollNote::unpack(x);there=there||(t.at==at.first&&t.pitch==at.second);}CHECK(there);
   }
   CHECK(places.size()==score.size());count+=int(score.size());const int size=lib[id].time.steps(),whole=now->length*size;auto start=[&](const RollNote& t){return now->barAt(t.at)*size+stepOf(t.at,now->length);};
   for(unsigned x:score)for(unsigned y:score){const auto t=RollNote::unpack(x),o=RollNote::unpack(y);CHECK(t.valid()&&t.length<=whole);if(x!=y&&t.pitch==o.pitch)CHECK((start(o)-start(t)+whole)%whole>=t.length);}
  }
  std::cout<<parted<<" Parts of the styles stand in the picking roll, "<<count<<" notes with their fills"<<std::endl;CHECK(parted==(lib.has(128)?178:77));
  now->restore(31,0,false);std::vector<std::pair<int,int>> air;for(unsigned x:now->score())if(const auto t=RollNote::unpack(x);now->barAt(t.at)==0)air.push_back({t.at,t.pitch});
  CHECK((air==std::vector<std::pair<int,int>>{{0,48},{8,52},{12,60},{16,55},{20,60}}));
  // Guria Strings strums on the chonguri. Its Pulse is still picked, and older projects have what it was.
  for(int p:{0,1,6}){
   now->restore(33,p,false);old->restore(33,p,false,strokeSet);CHECK(!Pattern::picked(33,p)&&!now->hasTones());int strums=0,single=0;
   for(auto& row:now->grid)for(auto& c:row)if(c[Velocity])CHECK(c[Strings]==AllStrings&&c[Chance]==100&&++strums);
   for(auto& row:old->grid)for(auto& c:row)single+=c[Velocity]&&c[Strings]!=AllStrings;CHECK(strums>=5&&single>=5);
  }
  CHECK(Pattern::picked(33,4));
  // A project from before keeps the strokes in the style it plays and in those it changed. The others are new.
  for(int id:{1,31,33}){
   auto a=std::make_unique<Live>(),b=std::make_unique<Live>();a->s.select(id);a->s.patterns[6][3][0].grid[2][1].reset(2,51);MemoryBlock data;a->getStateInformation(data);int set=strokeSet;data.copyFrom(&set,4,4);
   b->setStateInformation(data.getData(),int(data.getSize()));
   for(int again=0;again<2;again++){
    CHECK(b->s.style==id);for(int p=0;p<7;p++)for(int f=0;f<2;f++){old->restore(id,p,f!=0,strokeSet);CHECK(b->s.forStyle(id,p)[f].sameHits(*old));}
    CHECK(!b->s.patterns[6][0][0].hasTones()&&!b->s.patterns[6][0][0].empty(0)&&b->s.patterns[6][3][0].grid[2][1][Velocity]==51&&b->s.patterns[16][0][0].hasTones());
    MemoryBlock saved;b->getStateInformation(saved);b=std::make_unique<Live>();b->setStateInformation(saved.getData(),int(saved.getSize()));
   }
   b->s.restorePart(id,0,0);now->restore(id,0,false);CHECK(now->hasTones()==(id!=33)&&b->s.forStyle(id,0)[0].sameHits(*now));
  }
 }
 auto kind=[](const MemoryBlock& m){int k=0;m.copyTo(&k,0,4);return k;};
 {// Projects. Notes alone are enough for the latest kind.
  Rig a(2),b(2);MemoryBlock data,again;a.l.s.even(0);a.l.getStateInformation(data);CHECK(kind(data)<0x46534c42);
  notes(a.l.s.patterns[0][1][0],{{0,48,90,8},{12,64,70,2}});a.l.getStateInformation(data);CHECK(kind(data)==0x46534c42);
  a.l.s.select(31);notes(a.l.s.patterns[4][2][1],{{6,55,90,8}});notes(a.l.s.forStyle(31,6)[0],{{31,84,1,256}});
  a.l.getStateInformation(data);CHECK(kind(data)==0x46534c42);b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);CHECK(data==again);
  for(auto [id,p,f]:{std::array{0,1,0},std::array{4,2,1},std::array{31,6,0}})CHECK(b.l.s.forStyle(id,p)[f].hasTones()&&b.l.s.forStyle(id,p)[f].score()==a.l.s.forStyle(id,p)[f].score());
  CHECK(!b.l.s.patterns[4][2][0].hasTones());b.l.s.restorePart(4,2,1);CHECK(!b.l.s.patterns[4][2][1].hasTones());
  Random random(8);for(int n=0;n<300;n++){auto bad=data;for(int j=0;j<4;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));b.l.setStateInformation(bad.getData(),int(bad.getSize()));
   for(int id=0;id<30;id++)for(int f=0;f<2;f++)for(unsigned x:b.l.s.patterns[id][2][f].score())CHECK(RollNote::unpack(x).valid());}
 }
 {// Files of Parts and styles.
  auto s=std::make_unique<Settings>(),t=std::make_unique<Settings>();s->even(3);notes(s->patterns[3][1][0],{{0,48,90,8},{3,64,70,2}});notes(s->patterns[3][1][1],{{5,50,33,1}});
  const auto file=PartFile::encode(*s,3,1);CHECK(kind(file)==PartFile::strengthMagic&&PartFile::apply(*t,8,4,file));for(int f=0;f<2;f++)CHECK(t->patterns[8][4][f].sameHits(s->patterns[3][1][f]));
  for(size_t n=0;n<file.getSize();n+=n<64?1:17){auto cut=file;cut.setSize(n);CHECK(!PartFile::apply(*t,8,4,cut));}
  Settings::Own o;o.name="Picked";o.used=true;Meter m;auto page=std::make_unique<Settings::Extra>(Library::ownFirst);
  const auto style=StyleFile::encode(*s,3,o);CHECK(kind(style)==StyleFile::strengthMagic&&StyleFile::read(style,o,m,page.get()));for(int p=0;p<7;p++)for(int f=0;f<2;f++)CHECK(page->part[p][f].sameHits(s->patterns[3][p][f]));
 }
 {// In the plugin. Strokes and notes together are the sum of both, so neither cuts off the other.
  bool counted=true;
  auto play=[&](bool strokes,bool picked,bool fill=false){
   Rig r(2);auto& part=r.l.s.patterns[r.l.s.style][0];if(!strokes)for(int f=0;f<2;f++)for(auto& row:part[f].grid)for(auto& c:row)c.val[Velocity]=0;
   if(picked)notes(part[fill],{{0,48,90,8},{4,55,80,4},{8,60,80,4},{12,64,80,4},{16,67,80,16}});
   r.l.s.vol=30;r.l.fillButton=fill;r.on({48,52,55});auto x=r.run(95000);counted=counted&&r.l.tones==(picked?5:0)&&(r.l.hits>0)==strokes;return x;
  };
  for(bool fill:{false,true}){
   const auto a=play(true,false,fill),b=play(false,true,fill),both=play(true,true,fill);auto sum=a;for(size_t i=0;i<sum.size();i++)sum[i]+=b[i];
   const double apart=difference(both.data(),sum.data(),int(sum.size()));std::cout<<(fill?"Fill: ":"Part: ")<<"strokes "<<20*std::log10(rms(a))<<" dB, notes "<<20*std::log10(rms(b))<<" dB, the sum differs by "<<apart<<" dB"<<std::endl;
   CHECK(rms(b)>.0005&&apart<-40&&both==play(true,true,fill));
  }
  CHECK(rms(play(false,false))<1.e-6);CHECK(counted&&placed);
 }
 {// The notes follow the chord, start on time, and end with the keys.
  Rig r(2);r.clear();notes(r.main(),{{0,48,100,4},{16,48,100,4}});r.l.s.latch=0;r.on({48,52,55});CHECK(r.l.tones==0||r.l.tones==1);
  r.run(24000);CHECK(r.l.tones==1);r.run(48000);CHECK(r.l.tones==2);r.off({48,52,55});r.run(96000*2);CHECK(r.l.tones==2&&rms(r.run(4800))<1.e-5);
  // A key of the roll can be heard without a chord.
  Rig q(2);q.clear();q.l.setPlayHead(nullptr);CHECK(rms(q.run(4800))<1.e-6);q.l.tonePreview=60+128*95;CHECK(rms(q.run(4800))>.0005&&q.l.tones==1&&q.l.tonePreview<0);
 }
 std::cout<<"Picking roll passed"<<std::endl;
}
