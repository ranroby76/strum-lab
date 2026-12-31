// Isolated numerical tests. They never replace defaults or emit files.
{
 auto objA=std::make_unique<Live>(),objB=std::make_unique<Live>();
 auto& pa=objA->s.picks[1];auto& pb=objB->s.picks[1];
 pa.reset();pb.reset();objA->s.guitar=1;
 auto old=SoundFile::encode(objA->s,1);pa.side=1;
 auto& b=pa.current();
 CHECK(b[CSource]==Mixed);b.value[CMaterial]=2;b.value[CDisabled]=8;b.value[CLocked]=5;
 auto& slot=b.slots[4];// Round-trip one of the embedded public-domain attacks via the WAV importer.
 {
  TemporaryFile fixture(".wav");
  {
   FileOutputStream wav(fixture.getFile());CHECK(wav.openedOk());
   wav.write("RIFF",4);wav.writeInt(36+contactFrames*2);wav.write("WAVEfmt ",8);
   wav.writeInt(16);wav.writeShort(1);wav.writeShort(1);wav.writeInt(48000);wav.writeInt(96000);
   wav.writeShort(2);wav.writeShort(16);wav.write("data",4);wav.writeInt(contactFrames*2);
   wav.write(contactData(),contactFrames*2);
  }
  CHECK(PickFiles::importContact(fixture.getFile(),slot)&&slot.loaded);
  int maximum=0;for(auto& x:slot.pcm)maximum=std::max(maximum,std::abs(int(x.load())));
  CHECK(maximum>1000);
 }
 slot.pcm[300]=17289;slot.loaded=true;
 auto sound=SoundFile::encode(objA->s,1);
 CHECK(SoundFile::apply(objB->s,sound)&&pb.side==1&&pb.current().slots[4].pcm[300]==17289);
 CHECK(SoundFile::encode(objB->s,1)==sound);sound.setSize(sound.getSize()-2);
 CHECK(!SoundFile::apply(objB->s,sound)&&pb.side==1);
 CHECK(SoundFile::apply(objB->s,old)&&!pb.custom()&&pb.current()[CSource]==Original);
 auto& c=objA->s.patterns[1][1][0].grid[0][0];c.reset(0,102);c.val[PickAmount]=29;
 auto part=PartFile::encode(objA->s,1,1);CHECK(PartFile::apply(objB->s,1,1,part));
 CHECK(objB->s.patterns[1][1][0].grid[0][0][PickAmount]==29);
 MemoryBlock state,again;objA->getStateInformation(state);
 objB->setStateInformation(state.getData(),int(state.getSize()-15));CHECK(!pb.custom());
 objB->setStateInformation(state.getData(),int(state.getSize()));objB->getStateInformation(again);
 CHECK(state==again&&pb.current().slots[4].pcm[300]==17289&&pb.current()[CDisabled]==8);
 pa.reset();pa.side=1;b.value[CRobin]=100;b.value[CDisabled]=252;
 ContactVoice v;int previous=-1;
 for(int j=0;j<32;j++){
  int prev=previous;
  v.start(b,1,0,6,false,.8,.1,0,1,48000,j,previous);CHECK(v.index!=prev&&v.index<2);
 }
 b.value[CRobin]=0;int hold=previous;
 for(int j=0;j<16;j++){v.start(b,1,0,6,true,.9,.1,0,1,48000,j,previous);CHECK(v.index==hold);}
 pa.reset();pa.side=1;
 for(double sr:{44100.,48000.,96000.})for(int i=0;i<6;i++)for(int t=0;t<8;t++){
  v.start(b,1,i,6,false,.8,.1,0,1,sr,t,previous,t);double energy=0;
  for(int j=0;j<sr*.09;j++){double z=v.tick();CHECK(std::isfinite(z));energy+=z*z;}
  CHECK(energy>1.e-8&&v.level==0);
 }
 auto play=[&](int mode,int amount,int master=48){
  objA->s.knob[4]=master;b.value[CSource]=mode;c.val[PickAmount]=int16_t(amount);
  auto pl=std::make_unique<live::dsp::Player>();pl->prepare(1,objA->s.patches[1],48000);
  pl->strike({0,0},0,0,77,c,1,objA->s,2,0);
  std::vector<double> result(6000);for(auto& x:result)x=pl->tick().l;return result;
 };
 const auto off=play(NoContact,100),sampled=play(Sampled,100),mixed=play(Mixed,100),dry=play(Original,100);
 CHECK(play(Sampled,0)==off&&play(Mixed,0)==off&&play(Original,0)==off);
 CHECK(play(Sampled,100,0)==play(NoContact,100,0));
 CHECK(dry!=mixed&&sampled!=mixed&&sampled!=off&&mixed!=play(Resonant,100));
 double e=0,diff=0;for(int i=0;i<2000;i++){e+=dry[i]*dry[i];diff+=std::pow(mixed[i]-dry[i],2);}
 CHECK(e>0&&diff>1.e-9);
 std::cout<<"Hybrid change against Synthetic in first 42 ms: "<<10*std::log10(diff/e)<<" dB relative"<<std::endl;
 objA->prepareToPlay(48000,256);AudioBuffer<float> buf(2,256);MidiBuffer midi;
 objA->contactPreview=(1<<8)|128;float peak=0;
 for(int j=0;j<20;j++){objA->processBlock(buf,midi);peak=std::max(peak,buf.getMagnitude(0,256));}
 CHECK(peak>1.e-5f&&peak<1);
 std::cout<<"48 contacts x 3 rates, A/B, custom sample, Pick lane, modes, preview and state passed"<<std::endl;
}

