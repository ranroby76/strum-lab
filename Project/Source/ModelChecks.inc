 // Legacy 0.3 data ends after the roll and has no synthesis patches.
 {
  l.s.patches[1].value[Wave]=100;l.s.patches[21].value[lane(2,Tune)]=-3;
  oldState(0x46534c34);
  CHECK(l.s.patches[1][Wave]==factory(1,Wave));
  l.s.patches[1].value[Wave]=76;l.s.patches[21].value[lane(2,Tune)]=-3;
  oldState(0x46534c35);CHECK(l.s.patches[1][Wave]==76&&l.s.patches[21][lane(2,Tune)]==-3);
  MemoryBlock v4;l.getStateInformation(v4);l.s.patches[1].reset(1);l.s.patches[21].reset(21);
  l.setStateInformation(v4.getData(),int(v4.getSize()));
  CHECK(l.s.patches[1][Wave]==76&&l.s.patches[21][lane(2,Tune)]==-3);
  auto sound=SoundFile::encode(l.s,21);l.s.patches[21].reset(21);
  CHECK(SoundFile::apply(l.s,sound)&&l.s.guitar==21&&l.s.patches[21][lane(2,Tune)]==-3);
  sound[8]=255;CHECK(!SoundFile::apply(l.s,sound)&&l.s.patches[21][Wave]==factory(21,Wave));
  oldState(0x46534c34);
  CHECK(l.s.patches[21][lane(2,Tune)]==0);
 }
 // Validate open tuning, note membership and routing on every instrument.
 for(int g=0;g<modelCount;++g){
  Params params;params.read(l.s.patches[g]);auto& model=instruments[g];
  for(int q=0;q<34;q++)for(int r=0;r<12;r++){
   auto notes=live::dsp::fingering(model,params,{r,q});unsigned bits=0;
   for(int n:notes)if(n>=0)bits|=1u<<((n+120-r)%12);
   CHECK(bits&&!(bits&~shapes[q]));
   if(q==0||q==8||q==2||q==19||q==32){
    // Everything but the fifth of a four-note chord has to be there.
    const unsigned need=std::popcount(shapes[q])>3?shapes[q]&~128u:shapes[q];
    CHECK(bits&1);CHECK(std::popcount(bits&need)==std::min(model.count(),std::popcount(need)));
   }
  }
  l.s.guitar=g;reset();l.preview=6;CHECK(run(8192,{})>.001f);
  for(int i=0;i<model.count();i++)l.s.patches[g].value[lane(i,Mute)]=1;
  reset();l.preview=6;CHECK(run(8192,{})==0);
  for(int extreme:{0,1}){
   for(int i=0;i<controls;i++)l.s.patches[g].value[i]=extreme?maximum(i):minimum(i);
   for(int i=0;i<model.count();i++){
    l.s.patches[g].value[lane(i,Mute)]=0;l.s.patches[g].value[lane(i,Level)]=100;
   }
   l.prepareToPlay(extreme?96000.:44100.,128);
   l.preview=6;AudioBuffer<float> buffer(2,26000);MidiBuffer events;l.processBlock(buffer,events);
   for(int ch=0;ch<2;ch++)for(int j=0;j<26000;j++)CHECK(std::isfinite(buffer.getSample(ch,j)));
  }
  l.s.patches[g].reset(g);
 }
 using live::dsp::Engine;
 auto future=[]<Engine Kind>(){
  live::dsp::Layer<Kind> v;v.start({220,.6,1.,.72,.36,.1},48000);double energy=0;
  for(int i=0;i<2048;i++){live::dsp::Stereo z;v.tick(z);energy+=z.l*z.l;}
  return std::isfinite(energy)&&energy>.1;
 };
 CHECK(future.operator()<Engine::Modal>()&&future.operator()<Engine::Noise>());
 CHECK(future.operator()<Engine::FM>()&&future.operator()<Engine::Subtractive>());
 std::cout<<"30 models, 12240 grips, course mute, extremes, four hidden voices and 0.3 / 0.4 states passed"<<std::endl;
 l.s.guitar=1;l.s.style=5;l.s.part=0;l.request=-1;l.panic=false;l.s.knob[2]=4;l.s.knob[1]=17;
 if(argc>4){
  demo.close();demo.open(argv[4],std::ios::binary);CHECK(demo.is_open());
  clk.info.setBpm(120.);clk.info.setIsPlaying(true);
  for(int g:{1,0,2,15,21,17}){
   l.s.guitar=g;reset();float peak=0;
   int chord[3][3]={{55,59,62},{50,54,57},{52,55,59}};
   for(int i=0;i<288000;i+=256){
    AudioBuffer<float> a(2,256);MidiBuffer events;
    int bar=i/96000;
    if(i%96000==0)for(int key:chord[bar])events.addEvent(MidiMessage::noteOn(1,key,uint8(103)),0);
    if(i%96000==95744)for(int key:chord[bar])events.addEvent(MidiMessage::noteOff(1,key),0);
    clk.info.setPpqPosition(i/24000.);clk.info.setTimeInSamples(i);
    l.processBlock(a,events);
    if(i+256>283200)for(int j=0;j<256;j++)for(int ch=0;ch<2;ch++)
      a.setSample(ch,j,a.getSample(ch,j)*std::min(1.f,(287999-i-j)/4800.f));
    peak=std::max(peak,a.getMagnitude(0,256));write(a);
   }
   CHECK(peak>.01&&peak<.98&&l.hits==24);
   std::cout<<instruments[g].name<<" peak "<<peak<<std::endl;
  }
 }
 l.s.guitar=0;l.s.style=0;

