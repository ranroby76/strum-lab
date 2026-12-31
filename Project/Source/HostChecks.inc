{// What the DAW sees: one preset, only changes that are changes, and a project with every setting in it.
 struct Ear:AudioProcessorListener{
  int heard=0;bool both=true;
  void audioProcessorParameterChanged(AudioProcessor*,int,float)override{}
  void audioProcessorChanged(AudioProcessor*,const ChangeDetails& d)override{++heard;both=both&&d.nonParameterStateChanged&&d.programChanged;}
 };
 auto state=[](Live& l){MemoryBlock x;l.getStateInformation(x);return x;};
 {// The preset has the name of the style. To choose or to rename it changes nothing.
  Rig r(2);auto& l=r.l;Ear ear;l.addListener(&ear);const auto plain=state(l);
  CHECK(l.getNumPrograms()==1&&l.getCurrentProgram()==0&&l.getProgramName(0)==l.s.nameOf(l.s.style)&&l.getProgramName(0).isNotEmpty()&&l.getProgramName(1).isEmpty());
  l.setCurrentProgram(0);l.changeProgramName(0,"Another");CHECK(state(l)==plain&&l.getProgramName(0)==l.s.nameOf(l.s.style));
  // A new instance is no change, nor is a look at another page.
  l.followHost();l.changed();l.view=Live::synthPage;l.changed();l.view=Live::playPage;l.followHost();CHECK(ear.heard==0);
  int heard=0;auto once=[&]{l.changed();const bool yes=ear.heard==++heard;l.changed();l.followHost();return yes&&ear.heard==heard;};
  const int guitar=l.s.guitar;l.s.guitar=(guitar+3)%modelCount;CHECK(once());
  l.s.patches[5].value[RingShape]=40;CHECK(once());l.s.patches[5].value[Aggression]=-30;CHECK(once());l.s.level=3;CHECK(once());
  auto& c=l.s.patterns[9][4][0].grid[1][3];const int was=c[Velocity];c.val[Velocity]=int16_t(was?0:77);CHECK(once());
  // Back to what it was is a change too, as the DAW may have saved in between.
  c.val[Velocity]=int16_t(was);CHECK(once());l.s.level=0;CHECK(once());
  for(int id:{0,20,33,40,200,440}){CHECK(library().has(id));if(id==l.s.style)continue;StyleSound::choose(l.s,id);CHECK(once()&&l.getProgramName(0)==library()[id].name);}
  StyleSound::leave(l.s);l.s.start.reset();const int own=StyleFile::blank(l.s);CHECK(own>=0);l.s.select(own);CHECK(once()&&l.getProgramName(0)==l.s.own(own).name&&l.getProgramName(0).isNotEmpty());
  CHECK(ear.both);l.removeListener(&ear);
 }
 {// Part and Latch from the keys: a change by hand is one, the keys of a song are none.
  Rig r(2);auto& l=r.l;r.clock.info.setIsPlaying(false);r.run(480);Ear ear;l.addListener(&ear);l.followHost();const int latch=l.s.latch;
  r.on({38});CHECK(l.s.part==1&&ear.heard==0);l.followHost();CHECK(ear.heard==1);r.off({38});
  r.on({38});l.followHost();CHECK(ear.heard==1);r.off({38});
  r.on({46});CHECK(l.s.latch==1-latch);l.followHost();CHECK(ear.heard==2);r.off({46});
  r.clock.info.setIsPlaying(true);r.on({40});CHECK(l.s.part==2);l.followHost();CHECK(ear.heard==2);r.off({40});
  // It is saved all the same, and counts with the next change.
  l.changed();CHECK(ear.heard==3&&ear.both);l.removeListener(&ear);
 }
 {// To open a project is no change. Before the timer had a look at it, a click is one, to be safe.
  Rig a(2);StyleSound::choose(a.l.s,21);a.l.s.vol=51;const auto data=state(a.l);
  Rig b(2);Ear ear;b.l.addListener(&ear);b.l.followHost();b.l.setStateInformation(data.getData(),int(data.getSize()));
  b.l.followHost();b.l.changed();CHECK(ear.heard==0&&state(b.l)==data&&b.l.getProgramName(0)==library()[21].name);
  b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.changed();CHECK(ear.heard==1);b.l.changed();CHECK(ear.heard==1);b.l.removeListener(&ear);
 }
 // Every setting with another value, saved, and opened in a new instance.
 int compared=0,wrong=0;Random random(24);
 for(int style:{3,33,40,200,440,-1}){
  Rig from(2),to(2);auto& s=from.l.s;auto& t=to.l.s;
  auto roll=[&](std::atomic<int>& x,int least,int most){const int was=x;int v=was;while(v==was)v=least+random.nextInt(most-least+1);x=v;};
  // A style that was left with another guitar than it came with.
  StyleSound::choose(s,21);{auto& v=s.patches[s.guitar].value[Spread];v=v==20?30:20;}
  if(style>=0)StyleSound::choose(s,style);else{StyleSound::leave(s);s.start.reset();const int id=StyleFile::blank(s);CHECK(id>=0);s.select(id);}
  CHECK(s.hasGuitar(21));
  s.setMeter(s.style,{7,8});s.setMeter(12,{3,4});
  {auto& pat=s.forStyle(s.style,2)[0];pat.grid[1][4].reset(1,71);pat.strength[0][1]=33;pat.line[BendLine][10]=50;s.patterns[11][1][1].grid[2][6].reset(2,44);}
  roll(s.guitar,0,modelCount-1);s.base=s.base==48?60:48;roll(s.part,0,6);roll(s.bpm,40,240);roll(s.vol,0,100);roll(s.speed,0,2);
  for(auto* x:{&s.profile,&s.latch,&s.swing16,&s.touch,&s.slash,&s.sync,&s.limitOn})roll(*x,0,1);
  roll(s.limit,1,127);roll(s.balance,0,2);roll(s.level,-Settings::mostLevel,Settings::mostLevel);for(auto& k:s.knob)roll(k,0,100);
  for(int i=0;i<reverbCount;i++)roll(s.reverb.value[i],0,reverbMax(i));
  for(int i=0;i<delayCount;i++)roll(s.delay.value[i],delayMin(i),delayMax(i));
  for(int i=0;i<modCount;i++)roll(s.mod.value[i],modMin(i),modMax(i));
  for(int i=0;i<cabCount;i++)roll(s.cab.value[i],0,cabMax(i));
  for(int g=0;g<modelCount;g++){
   for(int i=0;i<allControls;i++)roll(s.patches[g].value[i],minimum(i),maximum(i));
   roll(s.picks[g].side,0,1);
   for(auto& b:s.picks[g].bank){for(int i=0;i<contactParams;i++)if(i!=CLocked)roll(b.value[i],contactMin(i),contactMax[i]);for(int i=0;i<handCount;i++)roll(b.hand.value[i],handMin(i),handMax(i));}
  }
  {auto& slot=s.picks[4].bank[1].slots[3];for(int i=0;i<contactFrames;i++)slot.pcm[i]=int16_t(i*7-9000);slot.loaded=true;}
  const auto data=state(from.l);to.l.setStateInformation(data.getData(),int(data.getSize()));
  auto same=[&](const String& what,int x,int y){++compared;if(x==y)return;++wrong;std::cout<<"Style "<<style<<", "<<what<<": "<<x<<" came back as "<<y<<std::endl;};
  const std::pair<const char*,std::atomic<int> Settings::*> plain[]={{"guitar",&Settings::guitar},{"keyboard scale",&Settings::base},{"Part",&Settings::part},{"tempo",&Settings::bpm},{"volume",&Settings::vol},{"speed",&Settings::speed},{"footprint",&Settings::profile},{"latch",&Settings::latch},
   {"swing on sixteenths",&Settings::swing16},{"velocity",&Settings::touch},{"bass",&Settings::slash},{"sync",&Settings::sync},{"key layout",&Settings::layout},{"limiter",&Settings::limitOn},{"velocity limit",&Settings::limit},{"note balance",&Settings::balance},{"level",&Settings::level}};
  for(auto& [name,x]:plain)same(name,s.*x,t.*x);
  for(int i=0;i<8;i++)same("knob "+String(i),s.knob[i],t.knob[i]);
  for(int i=0;i<reverbCount;i++)same("reverb "+String(i),s.reverb[i],t.reverb[i]);
  for(int i=0;i<delayCount;i++)same("delay "+String(i),s.delay[i],t.delay[i]);
  for(int i=0;i<modCount;i++)same("modulation "+String(i),s.mod[i],t.mod[i]);
  for(int i=0;i<cabCount;i++)same("cabinet "+String(i),s.cab[i],t.cab[i]);
  for(int g=0;g<modelCount;g++){
   const String at=String(instruments[g].name)+" ";
   for(int i=0;i<allControls;i++)same(at+"control "+String(i),s.patches[g][i],t.patches[g][i]);
   same(at+"pick side",s.picks[g].side,t.picks[g].side);
   for(int k=0;k<2;k++){for(int i=0;i<contactParams;i++)same(at+"pick "+String(i),s.picks[g].bank[k][i],t.picks[g].bank[k][i]);for(int i=0;i<handCount;i++)same(at+"hand "+String(i),s.picks[g].bank[k].hand[i],t.picks[g].bank[k].hand[i]);}
  }
  {const auto &x=s.picks[4].bank[1].slots[3],&y=t.picks[4].bank[1].slots[3];same("pick recording",x.loaded,y.loaded);for(int i=0;i<contactFrames;i+=97)same("pick recording",x.pcm[i],y.pcm[i]);}
  CHECK(from.l.getProgramName(0)==to.l.getProgramName(0)&&s.meter(s.style)==t.meter(t.style)&&s.meter(12)==t.meter(12)&&t.hasGuitar(21));
  // With all patterns, lines and strengths, and saved again it is the same project to the last byte.
  for(int p=0;p<7;p++)for(int f=0;f<2;f++)CHECK(s.forStyle(s.style,p)[f].sameHits(t.forStyle(t.style,p)[f]));
  CHECK(wrong==0&&state(to.l)==data);
 }
 std::cout<<"One preset for the DAW passed, "<<compared<<" settings saved and opened"<<std::endl;
}
