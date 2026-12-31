{
 auto owner=std::make_unique<Live>();auto& inst=*owner;auto& settings=inst.s;
 const int g=21;settings.guitar=g;auto& pp=settings.picks[g];pp.reset();
 auto& hand=pp.bank[0].hand;
 MemoryBlock oldSound=SoundFile::encode(settings,g);
 auto oldPart=PartFile::encode(settings,0,0);
 MemoryBlock oldState;inst.getStateInformation(oldState);
 hand.choose(4);pp.bank[1].hand.choose(6);
 auto sound=SoundFile::encode(settings,g);
 CHECK(sound.getSize()<=SoundFile::bytes&&SoundFile::apply(settings,oldSound)&&!pp.hasHand());
 CHECK(SoundFile::apply(settings,sound)&&hand[HKind]==4&&pp.bank[1].hand[HKind]==6);
 CHECK(SoundFile::encode(settings,g)==sound);
 auto shortSound=sound;shortSound.setSize(shortSound.getSize()-1);
 CHECK(!SoundFile::apply(settings,shortSound)&&SoundFile::encode(settings,g)==sound);
 auto& pair=settings.forStyle(0,0);pair[0].resize(8);
 auto& c=pair[0].grid[0][spot(7,9)];c.reset(0,95);c.val[Impact]=45;c.val[Damp]=66;c.val[TapOnly]=1;
 pair[1].grid[2][4].reset(2,73);pair[1].grid[2][4].val[Impact]=0;
 auto partData=PartFile::encode(settings,0,0);
 CHECK(PartFile::apply(settings,0,0,oldPart));CHECK(pair[0].grid[0][0][Impact]==100&&pair[0].grid[0][0][Damp]==0);
 CHECK(PartFile::apply(settings,0,0,partData)&&c[Impact]==45&&c[Damp]==66&&c[TapOnly]==1&&pair[1].grid[2][4][Impact]==0);
 MemoryBlock state;inst.getStateInformation(state);
 inst.setStateInformation(oldState.getData(),int(oldState.getSize()));CHECK(!pp.hasHand()&&!pair[0].hasHand());
 inst.setStateInformation(state.getData(),int(state.getSize()));CHECK(pp.hasHand()&&c[Impact]==45&&c[Damp]==66&&c[TapOnly]==1);
 CHECK(SoundFile::encode(settings,g)==sound&&PartFile::encode(settings,0,0)==partData);
 inst.setStateInformation(state.getData(),int(state.getSize()-1));
 MemoryBlock after;inst.getStateInformation(after);CHECK(after==state);
 pp.reset();
 auto pl=std::make_unique<live::dsp::Player>();
 auto stroke=[&](int impact,int damp,bool only=false){
  pl->reset();pl->prepare(g,settings.patches[g],48000);
  Cell hit;hit.reset(4,113);hit.val[Impact]=int16_t(impact);hit.val[Damp]=int16_t(damp);
  pl->strike({0,0},4,0,38,hit,1,settings,6,-1,only);
  std::vector<double> a(14000);for(double& v:a)v=pl->tick().l;return a;
 };
 const auto clean=stroke(100,0);hand.choose(0);
 CHECK(clean==stroke(0,0));CHECK(clean!=stroke(100,0));CHECK(stroke(100,0)==stroke(100,0));
 auto energy=[](const auto& a,int first){double sum=0;for(int i=first;i<int(a.size());i++)sum+=a[i]*a[i];return sum;};
 CHECK(energy(stroke(0,100),6000)<.05*energy(clean,6000));
 std::vector<std::vector<double>> examples;
 for(int k=0;k<8;k++){
  hand.choose(k);auto a=stroke(100,0,true);CHECK(energy(a,0)>.000001);
  for(auto& b:examples)CHECK(a!=b);examples.push_back(a);
 }
 // A tap with no damping preserves the sounding string voices.
 hand.choose(5);hand.value[HTap]=1;
 auto ring=[&](int damp,bool single=false){
  pl->reset();pl->prepare(g,settings.patches[g],48000);Cell hit;hit.reset(4,110);
  hand.value[HTap]=0;pl->strike({0,0},4,0,31,hit,0,settings,6);
  for(int i=0;i<3000;i++)pl->tick();
  hand.value[HTap]=single?0:1;hit.val[TapOnly]=single?1:0;hit.val[Damp]=int16_t(damp);pl->strike({0,0},4,0,32,hit,0,settings,6);
  double sum=0;for(int i=0;i<14000;i++){auto x=pl->tick().l;if(i>9000)sum+=x*x;}return sum;
 };
 CHECK(ring(0,true)==ring(0));CHECK(ring(0)>1.e-5&&ring(100)<.05*ring(0));
 {// A first note stands on a bend that is already held, with the hand as without it.
  hand.choose(0);hand.value[HTap]=0;
  for(int impact:{0,100})for(bool tap:{false,true}){
   pl->reset();pl->prepare(g,settings.patches[g],48000);pl->bend=2;
   Cell hit;hit.reset(4,110);hit.val[Impact]=int16_t(impact);hit.val[TapOnly]=tap;pl->strike({0,0},4,0,33,hit,0,settings,6);
   CHECK(pl->bent==2);
  }
  pl->bend=0;pl->reset();
 }
 {// The attack is as loud at every sample rate: 2 to 6 kHz, mean of 60 hits.
  Params params;params.read(settings.patches[1]);live::Hand h;
  for(int k=0;k<8;k++){
   h.choose(k);double usual=0;
   for(double rate:{48000.,44100.,88200.,96000.,192000.}){
    const double low=1-std::exp(-live::dsp::twoPi*2000/rate),high=1-std::exp(-live::dsp::twoPi*6000/rate);double sum=0;
    for(uint32_t i=1;i<=60;i++){
     live::dsp::HandVoice v;v.start(h,instruments[1],params,rate,.85,h[HImpact]*.01,i*977);double a=0,b=0,c=0,d=0;
     while(v.left){const double x=v.tick();a+=low*(x-a);const double y=x-a;b+=low*(y-b);c+=high*(y-b-c);d+=high*(c-d);sum+=d*d/rate;}
    }
    if(usual==0)usual=sum;const double db=10*std::log10(sum/usual);
    if(std::abs(db)>=2)std::cerr<<gestures[k]<<" at "<<rate<<" Hz: "<<db<<" dB"<<std::endl;CHECK(std::abs(db)<2);
   }
  }
 }
 for(int model=0;model<modelCount;model++)for(double rate:{44100.,48000.,96000.,192000.}){
  auto& h=settings.picks[model].current().hand;
  for(int k=0;k<8;k++){
   h.choose(k);h.value[HImpact]=100;pl->reset();pl->prepare(model,settings.patches[model],rate);
   Cell a;a.reset(4,127);pl->strike({0,0},4,0,42,a,0,settings,6,-1,true);
   double peak=0;for(int j=0;j<rate*.11;j++){const auto z=pl->tick();CHECK(std::isfinite(z.l)&&std::isfinite(z.r));peak=std::max(peak,std::abs(z.l));}
   CHECK(peak>1.e-5&&peak<1.);
  }
 }
 l.s.select(30);l.s.guitar=21;l.s.part=0;l.activePart=0;l.filling=false;l.s.picks[21].reset();
 l.view=Live::synthPage;section(Live::handTab);gesture(730,470);
 auto& screen=l.s.picks[21].current().hand;
 CHECK(screen[HImpact]==recipes[0][0]&&l.handPreview.exchange(-1)==43);
 gesture(1250,292,-20);CHECK(screen[HImpact]==recipes[0][0]+10);
 gesture(1260,662);CHECK(screen[HTap]==1);gesture(1140,668);CHECK(screen[HTap]==0);
 gesture(1150,800);CHECK(l.handPreview.exchange(-1)==42);
 auto snapHand=[&](String filename){
  if(argc<=1)return true;
  auto im=ui->createComponentSnapshot(ui->getLocalBounds());
  FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/"+filename));
  out.setPosition(0);out.truncate();return PNGImageFormat().writeImageToStream(im,out);
 };
 CHECK(snapHand("Hand.png"));
 section(Live::stringsTab);l.view=Live::playPage;dynamic_cast<Timer*>(ui.get())->timerCallback();
 gesture(1305,790);
 auto& first=l.s.forStyle(30,0)[0].grid[0][0];first.reset(0,103);
 gesture(131,1018);gesture(784,790);gesture(229,1104);CHECK(std::abs(first[Impact]-49)<=2);
 gesture(847,790);gesture(229,1117);CHECK(std::abs(first[Damp]-31)<=2);
 gesture(784,790);
 {
  Point<float> pos(229*ui->getWidth()/wide,(1104+drop)*ui->getHeight()/high);auto now=Time::getCurrentTime();
  MouseEvent click(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::rightButtonModifier,1,0,0,0,0,ui.get(),ui.get(),now,pos,now,1,false);
  ui->mouseDown(click);ui->mouseUp(click);CHECK(first[TapOnly]==1&&std::abs(first[Impact]-49)<=2);
  CHECK(snapHand("HandRoll.png"));ui->mouseDown(click);ui->mouseUp(click);CHECK(!first[TapOnly]);
 }
 l.s.guitar=0;l.s.select(0);
 std::cout<<"Hand settings, lanes, UI, migration, taps sample rates and 960 gesture renders passed"<<std::endl;
}
