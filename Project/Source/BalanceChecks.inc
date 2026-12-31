 {// The note balance. What it takes for the sound of the body is what the body does.
  using namespace dsp;double widest=0;
  for(int g:{0,1,3,7,15,18,19,26}){
   Patch patch;patch.reset(g);if(instruments[g].type==Mag)patch.value[Drive]=0;Params p;p.read(patch);const auto& m=instruments[g];
   auto body=std::make_unique<Body>();body->configure(m,p,48000);std::vector<double> out(48000);double strings[6]{};
   for(int i=0;i<int(out.size());i++){Stereo z{i?0.:1.e-4,i?0.:1.e-4};strings[0]=z.l;body->tick(z,m,p,1.,strings,0.);out[size_t(i)]=.5e4*(z.l+z.r);}
   for(double f:{110.,220.,440.,900.,1800.,3000.,4500.}){
    double a=0,b=0;const double k=2*std::cos(twoPi*f/48000);for(double x:out){const double c=x+k*a-b;b=a;a=c;}
    const double real=10*std::log10(a*a+b*b-k*a*b),taken=10*std::log10(body->powerAt(f,m,p,48000));widest=std::max(widest,std::abs(real-taken));
    if(std::abs(real-taken)>.6)std::cout<<m.name<<" at "<<f<<" Hz "<<real<<" dB, taken "<<taken<<std::endl;CHECK(std::abs(real-taken)<.6);
   }
  }
  // Every guitar, plain and with the knobs at their ends: within the limits, on both sides, and always the same.
  double slowest=0,note=0;int count=0;
  for(int g=0;g<modelCount;g++)for(int end=0;end<3;end++){
   Patch patch;patch.reset(g);if(end)for(int i=0;i<globalCount;i++)patch.value[i]=end==1?minimum(i):maximum(i);Params p;p.read(patch);const auto& m=instruments[g];
   auto body=std::make_unique<Body>();body->configure(m,p,48000);auto a=std::make_unique<NoteBalance>();
   auto t0=std::chrono::steady_clock::now();a->refresh(m,p,*body,48000);auto t1=std::chrono::steady_clock::now();
   slowest=std::max(slowest,std::chrono::duration<double,std::micro>(t1-t0).count());int up=0,down=0;
   for(int s=0;s<m.count();s++)for(int fret=0;fret<=20;fret++){
    const auto half=a->fix(m,p,s,m.tuning[s]+fret,.5),full=a->fix(m,p,s,m.tuning[s]+fret,1),none=a->fix(m,p,s,m.tuning[s]+fret,0),again=a->fix(m,p,s,m.tuning[s]+fret,1);
    CHECK(std::isfinite(full.level)&&std::isfinite(full.tilt)&&full.level>=.63&&full.level<=1.59&&std::abs(full.tilt)<=NoteBalance::mostTilt);
    CHECK(none.level==1&&none.tilt==0&&again.level==full.level&&again.tilt==full.tilt&&std::abs(half.tilt)<=std::abs(full.tilt)&&half.tilt*full.tilt>=0);
    up+=full.tilt>0;down+=full.tilt<0;++count;
   }
   note+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t1).count();CHECK(up&&down);
  }
  std::cout<<"Note balance: body within "<<widest<<" dB, a new guitar takes "<<slowest<<" us at most, a new note "<<note/count<<" us"<<std::endl;
 }
 {// It is kept in the project. One from before opens with it off.
  Rig a(2),b(2);CHECK(a.l.s.balance==1);MemoryBlock data,again,plain;
  for(int n:{2,1,0}){a.l.s.balance=n;a.l.getStateInformation(data);b.l.s.balance=2-n;b.l.setStateInformation(data.getData(),int(data.getSize()));CHECK(b.l.s.balance==n);b.l.getStateInformation(again);CHECK(again==data);}
  plain=data;b.l.s.balance=2;b.l.setStateInformation(plain.getData(),int(plain.getSize()));CHECK(b.l.s.balance==0);
  // Going to another style leaves it alone.
  b.l.s.balance=2;StyleSound::choose(b.l.s,5);CHECK(b.l.s.balance==2);
 }
 {// It evens a chord's strings without making the whole louder, and Off, Half and Full differ.
  double level[3]{};std::vector<float> heard[3];
  for(int n=0;n<3;n++){Rig r(2);r.l.s.balance=n;r.on({60,64,67});heard[n]=r.run(96000);level[n]=rms(heard[n]);CHECK(level[n]>.004);}
  CHECK(heard[0]!=heard[1]&&heard[1]!=heard[2]);for(int n:{1,2})CHECK(std::abs(20*std::log10(level[n]/level[0]))<2.5);
  std::cout<<"Note balance, saved and played, passed"<<std::endl;
 }
