{// How hard each string of a stroke is struck, in the order the pick meets them.
 auto s=std::make_unique<Settings>();s->profile=0;s->patches[1].value[Reach]=100;
 auto player=std::make_unique<dsp::Player>();player->prepare(1,s->patches[1],48000);
 auto pattern=std::make_unique<Pattern>();CHECK(pattern->isEven());
 // The levels by place in the stroke, over many strokes, as chance plays a part.
 auto levels=[&](int k,const std::atomic<int16_t>* shares){
  std::vector<double> sum;
  for(uint32_t n=0;n<400;n++){
   for(auto& x:player->strings)x.stop();
   Cell c;c.reset(k,95);player->strike({0,0},k,0,n,c,0,*s,-1,-1,false,shares);
   std::vector<double> now;for(auto& x:player->strings)if(x.wait>=0)now.push_back(x.next.amp);
   if(k==1)std::reverse(now.begin(),now.end());
   sum.resize(std::max(sum.size(),now.size()));for(size_t i=0;i<now.size();i++)sum[i]+=now[i]/400;
  }
  return sum;
 };
 auto energy=[](const std::vector<double>& x){double e=0;for(double v:x)e+=v*v;return e;};
 for(int k=0;k<strums;k++){
  pattern->even();const auto none=levels(k,nullptr),even=levels(k,pattern->strength[k]);CHECK(none.size()==5&&none==even);
  pattern->fall();CHECK(!pattern->isEven(k));const auto fall=levels(k,pattern->strength[k]);CHECK(fall.size()==5);
  for(size_t i=1;i<4;i++)CHECK(fall[i]<fall[i-1]);
  const double drop=20*std::log10(fall[3]/fall[0]),whole=10*std::log10(energy(fall)/energy(even));
  std::cout<<role[k]<<": the fourth string is "<<-drop<<" dB below the first, the whole stroke "<<whole<<" dB louder than with all alike"<<std::endl;
  CHECK(drop<-1&&drop>-9&&std::abs(whole)<1.5);
  // At 0 a string is left out, and all of them at a half are a softer stroke.
  for(int i=0;i<places;i++)pattern->strength[k][i]=i%2?0:100;CHECK(levels(k,pattern->strength[k]).size()==2);
  for(auto& x:pattern->strength[k])x=50;CHECK(energy(levels(k,pattern->strength[k]))<.5*energy(even));
  for(auto& x:pattern->strength[k])x=0;CHECK(levels(k,pattern->strength[k]).empty());
 }
 {// Built-in Parts come with them, their fills use those of the Part, and older sets have none.
  auto p=std::make_unique<Pattern>();
  for(int id:{0,29,31,54}){for(int f=0;f<2;f++){p->restore(id,2,f!=0);CHECK(p->isEven()==(f!=0));}p->restore(id,2,false);for(int k=0;k<strums;k++)for(int i=0;i<places;i++)CHECK(p->strength[k][i]==strumFall[k][i]);p->restore(id,2,false,loudSet);CHECK(p->isEven());}
 }
 auto kind=[](const MemoryBlock& m){int k=0;m.copyTo(&k,0,4);return k;};
 {// Projects. A new one has the latest kind, one with all strings alike an older one.
  Rig a(2),b(2);MemoryBlock data,again;a.l.s.patterns[4][2][0].strength[1][3]=7;a.l.s.select(31);a.l.s.forStyle(31,6)[0].strength[4][0]=0;a.l.getStateInformation(data);CHECK(kind(data)==0x46534c42);
  b.l.setStateInformation(data.getData(),int(data.getSize()));b.l.getStateInformation(again);
  CHECK(data==again&&b.l.s.patterns[4][2][0].sameStrengths(a.l.s.patterns[4][2][0])&&b.l.s.forStyle(31,6)[0].strength[4][0]==0&&b.l.s.forStyle(31,5)[0].strength[0][1]==strumFall[0][1]);
  Rig old(2);old.l.s.even(0);old.l.s.patterns[9][1][0].grid[0][3].reset(0,71);old.l.s.even(9);old.l.getStateInformation(data);CHECK(kind(data)<0x46534c42);
  Rig c(2);c.l.setStateInformation(data.getData(),int(data.getSize()));c.l.getStateInformation(again);CHECK(data==again);
  for(int p=0;p<7;p++)CHECK(c.l.s.patterns[0][p][0].isEven()&&c.l.s.patterns[9][p][0].isEven()&&!c.l.s.patterns[4][p][0].isEven());
  // Reset Part brings the new ones.
  c.l.s.restorePart(0,0,0);CHECK(!c.l.s.patterns[0][0][0].isEven()&&c.l.s.patterns[0][1][0].isEven());c.l.getStateInformation(again);CHECK(kind(again)==0x46534c42);
  a.l.getStateInformation(data);Random random(3);
  for(int n=0;n<300;n++){auto bad=data;for(int j=0;j<4;j++)bad[random.nextInt(int(bad.getSize()))]=char(random.nextInt(256));b.l.setStateInformation(bad.getData(),int(bad.getSize()));
   for(int id=0;id<30;id++)for(auto& row:b.l.s.patterns[id][2][0].strength)for(auto& x:row)CHECK(x>=0&&x<=evenly);}
 }
 {// Files of Parts and styles.
  auto t=std::make_unique<Settings>();s->patterns[3][1][0].strength[0][2]=33;auto file=PartFile::encode(*s,3,1);CHECK(kind(file)==PartFile::strengthMagic&&PartFile::apply(*t,8,4,file)&&t->patterns[8][4][0].sameHits(s->patterns[3][1][0]));
  for(size_t n=0;n<file.getSize();n+=n<64?1:17){auto cut=file;cut.setSize(n);CHECK(!PartFile::apply(*t,8,4,cut));}
  s->even(3);file=PartFile::encode(*s,3,1);CHECK(kind(file)<PartFile::strengthMagic&&PartFile::apply(*t,8,4,file)&&t->patterns[8][4][0].isEven());
  Settings::Own o;o.name="One";o.used=true;Meter m;auto page=std::make_unique<Settings::Extra>(Library::ownFirst);
  for(int id:{3,8}){const auto style=StyleFile::encode(*s,id,o);CHECK(kind(style)==(id==3?StyleFile::magic:StyleFile::strengthMagic));const auto other=StyleFile::rename(style,o,"Two");CHECK(kind(other)==kind(style)&&StyleFile::read(other,o,m,page.get())&&o.name=="Two");o.name="One";
   for(int p=0;p<7;p++)CHECK(page->part[p][0].sameHits(s->patterns[id][p][0]));}
 }
 {// In the plugin: another sound at the same loudness, for a Part of its own, and heard in its fill.
  auto play=[&](bool even,bool fill){Rig r(2);if(even)r.l.s.even(0);r.l.fillButton=fill;r.on({48,52,55});return r.run(96000*2);};
  for(bool fill:{false,true}){const auto a=play(true,fill),b=play(false,fill);const double more=20*std::log10(rms(b)/rms(a));std::cout<<(fill?"Fill: ":"Part: ")<<more<<" dB"<<std::endl;CHECK(a!=b&&std::abs(more)<2);}
 }
 std::cout<<"Strengths of the strings passed"<<std::endl;
}
