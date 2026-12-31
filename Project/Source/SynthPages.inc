// Section navigation and instrument-specific views. All parameters are the original
// Patch indices. Switching sections never copies or resets a sound.
const Colour mint{0xff9de2ca};
static constexpr int tabLeft=624,tabStride=159,tabWidth=153;
struct SectionLayout {
 const char* title;
 const char* heading;
 int first,count;
};
static constexpr SectionLayout sections[]={
 {"Strings","String construction",Wave,6},
 {"Picking","",Hardness,5},
 {"Hand","",Palm,1},
 {"Body","Body resonances",Size,5},
 {"Pickups","Magnetic pickup",Pickup,2},
 {"Release","String envelope",Length,2},
 {"Wavetable","",layerAt,0},
 {"Output","Output response",Drive,4}
};
static_assert(std::size(sections)==Live::sectionCount);
static constexpr int outputControls[]={Drive,Highpass,Tone,Width,Filter,Cutoff,Peak,Sweep};
// The two knobs of Pickups and the three of Release, with a text beside each.
static int pairX(int j){return 755+555*j;}
static constexpr int releaseControls[]={Length,Fade,RingShape};
static int releaseX(int j){return 730+390*j;}
static int knobX(int i,int n){return 1257+(2*i+1-n)*std::min(100,600/n);}
static constexpr int waveKnobX=734,wavePitch=144,waveKnobY=585;
static int waveCentre(int n){return (n%8<4)?waveKnobX+(n%4)*wavePitch+(n/8)*628:181+(n%4)*198+(n/8)*940;}
static int waveRow(int n){return waveKnobY+((n/4)%2)*318;}
void patchKnob(Graphics& g,int sel,int id,int x,int y,Colour tint,int room){
 const auto& p=s.patches[sel];
 const int v=p[id];
 static constexpr const char* cabNames[]={"Cab size","Cabinet","Cab bite","Cab punch"};
 String label=id==RingShape?"Release shape":instruments[sel].type==Mag&&id>=Size&&id<=Resonance?cabNames[id-Size]:labels[id];
 if(id==Spread)label+=" ms";
 if(id==Cutoff)label+=" Hz";
 if(id==Hardness)label="Pick edge";
 if(id>Filter&&id<=Sweep&&!p[Filter])tint=Colour(0xff778797);
 const auto f=cutoffHz(v);
 const String value=id==Filter?String(v?caymanflt::names[v-1]:"Off"):id==Cutoff?(f<1000?String(int(f)):String(f/1000,1)+"k")
    :(v>0&&id==Sweep?"+":"")+String(v)+(id==Spread?"":"%");
 drawKnob(g,x,y,float(v-minimum(id))/(maximum(id)-minimum(id)),tint,value,label,id==Filter?15:18,room);
}
// Measure a quiet impulse through a private copy of the selected body and,
// for Output, the drive of the strings and the post filter at rest. That drive is
// shown as the level and tone it gives a string at its usual level. Never feed the playing voices or FX.
struct CurveCache{
 int model=-1,section=-1;
 Params patch{};
 static constexpr int bins=384;
 std::array<float,bins+1> db{};
 void measure(int sel,int tab,const Params& p){
  if(model==sel&&tab==section&&!std::memcmp(patch.v,p.v,sizeof(p.v)))return;
  model=sel;section=tab;patch=p;
  constexpr int rate=48000;
  const auto& m=instruments[sel];
  auto body=std::make_unique<dsp::Body>();body->configure(m,p,rate);
  dsp::Filters filters;
  const bool filtered=tab==Live::outputTab&&p.v[Filter];
  if(filtered)filters.allocate(rate);
  dsp::Overdrive over;double low=0,high=0;
  if(tab==Live::outputTab)over.configure(dsp::stringDrive(sel,p),rate);
  std::array<double,2048> response{};
  double input[6]{};
  for(int j=0;j<int(response.size());j++){
   double sample=j==0?.001:0.;
   if(over.wet>0){low+=over.pre*(sample-low);high+=over.post*(low-high);sample=high*over.lift;}
   dsp::Stereo z{sample,sample};input[0]=sample;
   body->tick(z,m,p,1.,input,0.);
   if(filtered)filters.tick(z,p,rate);
   response[j]=(z.l+z.r)*500.*std::min(1.,(response.size()-j)/256.);
  }
  for(int i=0;i<=bins;i++){
   const double f=40.*std::pow(500.,double(i)/bins),k=2.*std::cos(dsp::twoPi*f/rate);
   double a=0,b=0;
   for(double sample:response){const double c=sample+k*a-b;b=a;a=c;}
   db[i]=float(10.*std::log10(std::max(1.e-10,a*a+b*b-k*a*b)));
  }
 }
} responseCurve;
bool movingPickup=false;double pickupAt=0;int pickupX=0;
static constexpr int poleLeft=705,poleWidth=1098;
// The pickup jumps to a click and then follows the mouse, with Shift at a third of its way.
void grabPickup(int x){movingPickup=true;pickupX=x;pickupAt=100.*(x-poleLeft)/poleWidth;movePickup(x,false);}
void movePickup(int x,bool finely){
 pickupAt+=100.*(x-pickupX)/poleWidth*(finely?1/3.:1.);pickupX=x;
 s.patches[editing].value[Tap]=jlimit(0,100,roundToInt(pickupAt));
}

void drawSynthesis(Graphics& g,int sel){
 auto& patch=s.patches[sel];auto& m=instruments[sel];
 auto draw=[&](String t,int x,int y,int w,int h,Colour color,int size=20,bool bold=true,int align=Justification::centred){
  g.setFont(Font(FontOptions(float(size),bold?Font::bold:Font::plain)));g.setColour(color);
  g.drawFittedText(t,x,y,w,h,align,1,.78f);
 };
 auto panel=[&](int x,int y,int w,int h,Colour top,Colour bottom,float r=9.f){
  Rectangle<float> a{float(x),float(y),float(w),float(h)};
  g.setGradientFill(ColourGradient(top,float(x),float(y),bottom,float(x),float(y+h),false));
  g.fillRoundedRectangle(a,r);g.setColour(whiteC.withAlpha(.14f));g.drawRoundedRectangle(a,r,1.f);
 };
 auto button2=[&](String name,int x,int y,int w,int h,bool active){
  panel(x,y,w,h,active?Colour(0xffffdfa9):Colour(0xff424951),active?Colour(0xffc18c49):Colour(0xff202327),5);
  draw(name,x,y,w,h,active?dark:whiteC,19);
 };
 const Colour ink{0xff0b141b},foil{0xff38414a},dim{0xffa8bac9},violet{0xffccb7ff};
 const int tab=l.section;
 const auto& spec=sections[tab];
 g.setColour(Colour(0xff151719));g.fillRect(620,100,1277,645);g.fillRect(22,751,1876,405);
 // A lamp on the sections that can be switched off, so that nothing plays along unseen.
 const auto& hand=s.picks[sel].current().hand;
 for(int i=0;i<Live::sectionCount;i++){
  const int x=tabLeft+i*tabStride;button2(sections[i].title,x,105,tabWidth,52,tab==i);
  if(i==Live::handTab?hand[HImpact]!=0||hand[HDamp]!=0:i==Live::waveTab&&patch[layerAt+WvOn]){g.setColour(tab==i?dark:blue);g.fillEllipse(float(x+tabWidth-17),112.f,8.f,8.f);}
 }
 if(tab==Live::pickingTab||tab==Live::handTab){drawPickDesign(g,sel,tab==Live::handTab);return;}
 const bool electric=m.type==Mag;
 auto line=[&](float x,float y,float u,float v,Colour c,float w=1.f){g.setColour(c);g.drawLine(x,y,u,v,w);};
 auto scope=[&](const Path& curve,Colour colour,float w=2.5f){
  g.setColour(colour.withAlpha(.09f));g.strokePath(curve,PathStrokeType(w+7));
  g.setColour(colour);g.strokePath(curve,PathStrokeType(w,PathStrokeType::curved,PathStrokeType::rounded));
 };
 if(tab==Live::waveTab){
  const bool on=patch[layerAt+WvOn]!=0;
  panel(624,174,1266,563,Colour(0xff222c33),ink);
  draw("Wavetable layer",655,186,368,53,whiteC,29,true,Justification::centredLeft);
  button2(on?"On":"Off",1710,188,142,47,on);
  button2("Strum open",1504,188,191,47,l.preview==6);
  draw("Morph   "+String(patch[layerAt+WvMorph])+"%",1040,190,423,44,on?gold:dim,20);
  for(int k=0;k<2;k++){
   const int x=waveListX+k*waveListStep,t=patch[layerAt+(k?WvB:WvA)];
   const auto lit=on?(k?blue:gold):dim;
   panel(x,waveListY,waveListW,waveListH,ink,Colour(0xff132433));
   panel(x,waveListY,waveListW,53,Colour(0xff424951),Colour(0xff202327),5);
   draw(k?"B":"A",x+12,258,47,50,lit,23);
   draw(waveTables[t].name,x+65,258,437,50,whiteC,23,true,Justification::centredLeft);
   Path arrow;arrow.addTriangle(x+540.f,278,x+558.f,278,x+549.f,288);g.setColour(lit);g.fillPath(arrow);
   for(int j=0;j<9;j++)line(x+20+j*68,326,x+20+j*68,450,foil);
   line(x+20,388,x+564,388,foil);
   const float* shape=dsp::waveBank().table(t,3);const int span=dsp::WaveBank::size/(waveTables[t].bell()?1:4);
   float high=1.e-6f;for(int i=0;i<span;i++)high=std::max(high,std::abs(shape[i]));
   Path path;for(int i=0;i<=544;i++){
    const float px=float(x+20+i),py=388-58*shape[i*span/544]/high;
    if(i)path.lineTo(px,py);else path.startNewSubPath(px,py);
   }
   scope(path,lit);
  }
  const Colour hue[]={gold,mint,blue,violet};
  const char* names[]={"Oscillator","Amplitude envelope","Filter","Filter envelope"};
  for(int row=0;row<4;row++){
   const int y=waveRow(row*4),x=(row%2==0?649:27)+(row/2)*(row%2==0?628:940);
   const auto tint=on?hue[row]:dim;
   if(row%2==0)panel(x,y-98,600,235,Colour(0xff323a43),Colour(0xff161c22));
   else panel(x,y-145,922,390,Colour(0xff232e38),ink);
   draw(names[row],x+23,y-(row%2?126:90),380,44,tint,22,true,Justification::centredLeft);
   if(row%2){
    const int base=row==1?WvAttack:WvFAttack;
    const double attack=layerTime(base,patch[layerAt+base]),decay=layerTime(base+1,patch[layerAt+base+1]),release=layerTime(base+3,patch[layerAt+base+3]);
    const float sustain=patch[layerAt+base+2]*.01f,unit=float(850./(attack+decay+release+450));
    const float first=x+31.f,peak=first+unit*attack,hold=peak+unit*decay,off=hold+unit*450;
    panel(x+17,996,888,137,ink,ink);
    for(int j=0;j<=10;j++)line(first+85*j,1011,first+85*j,1116,foil);
    // Trace the same rounded attack, bell-like decay and release shape as WaveEnvelope.
    Path path;path.startNewSubPath(first,1116);
    for(int j=1;j<=80;j++){
     const float t=j/80.f;
     path.lineTo(first+t*(peak-first),1116-95*1.5f*(1-std::exp(-1.0986f*t)));
    }
    auto fall=[&](float from,float to,float a,float b){
     for(int j=1;j<=120;j++){
      const float t=j/120.f;
      const auto q=(std::exp(-dsp::WaveEnvelope::bend*t)-dsp::WaveEnvelope::last)/(1.-dsp::WaveEnvelope::last);
      path.lineTo(from+t*(to-from),float(1116-95*(b+(a-b)*q)));
     }
    };
    fall(peak,hold,1,sustain);path.lineTo(off,1116-95*sustain);
    for(int j=1;j<=120;j++)path.lineTo(off+(first+850-off)*j/120.f,float(1116-95*sustain*dsp::WaveEnvelope::shape(j/120.,.01*patch[RingShape])));
    line(off,1009,off,1118,tint.withAlpha(.4f));
    scope(path,tint,2.4f);
   }
   for(int k=0;k<4;k++){
    const int n=row*4+k,i=WvGain+n,v=patch[layerAt+i],cx=waveCentre(n);
    Graphics::ScopedSaveState save(g);
    g.addTransform(AffineTransform::scale(1.16f,1.16f,float(cx),float(y)));
    drawKnob(g,cx,y,float(v-layerMin(i))/float(layerMax(i)-layerMin(i)),i<=WvFilter||patch[layerAt+WvFilter]?tint:dim.darker(.45f),waveText(i,v),waveNames[n],i==WvFilter?14:17,122);
   }
  }
  draw("Choose a waveform above each trace. Drag vertically to edit. Double-click to reset.",37,1158,1420,34,blue,18,false,Justification::centredLeft);
  draw("STRUM LAB   " JucePlugin_VersionString,1590,1159,275,32,gold,17,true,Justification::centredRight);
  return;
 }
 panel(624,174,1266,563,Colour(0xff2d353d),Colour(0xff161b20));
 panel(645,193,1224,318,Colour(0xff101e29),Colour(0xff080f15));
 const Colour tint=tab==Live::releaseTab?mint:tab==Live::pickupsTab?gold:tab==Live::outputTab?violet:blue;
 draw(tab==Live::bodyTab&&electric?"Amplifier & cabinet":spec.heading,670,204,498,44,whiteC,27,true,Justification::centredLeft);
 Params params;params.read(patch);
 String detail;
 if(tab==Live::stringsTab||tab==Live::pickupsTab){
  const bool pickup=tab==Live::pickupsTab;
  detail=pickup?"Drag the pickup between bridge and neck":"Click a string to audition the open note";
  const int left=poleLeft,right=poleLeft+poleWidth;
  g.setGradientFill(ColourGradient(Colour(0xff322622),0,264,Colour(0xff141213),0,453,false));g.fillRect(left,264,poleWidth,188);
  for(int j=0;j<110;j++)line(left+j*10,265,left+j*10+8,451,Colours::black.withAlpha(.13f),2);
  for(int j=0;j<=12;j++){
   if(pickup&&j!=0&&j!=12)continue;
   float x=left+poleWidth*(1.f-std::exp2(-j/12.f))*2;
   line(x,264,x,452,Colours::black,9);line(x,264,x,452,Colour(0xff838995),5);line(x-1,264,x-1,452,whiteC,1);
   if(!pickup&&(j==3||j==5||j==7||j==9)){g.setColour(dim.withAlpha(.48f));g.fillEllipse(x-55,351,14,14);}
  }
  const int at=left+roundToInt(poleWidth*params[Tap]);
  if(pickup){
   panel(at-44,256,88,203,Colour(0xff88919a),Colour(0xff323b42),9);
   panel(at-36,263,72,189,Colour(0xff12161b),Colours::black,5);
  }
  for(int i=0;i<m.count();i++){
   float y=264+(i+.5f)*188/m.count();
   const int note=m.tuning[i]+patch[lane(i,Tune)]+12*patch[lane(i,Octave)];
   const bool muted=patch[lane(i,Mute)]||!patch[lane(i,Level)];
   if(!pickup)draw(String(roots[note%12])+String(note/12-1),650,int(y)-14,52,28,muted?foil:tint,17);
   if(pickup)for(int dx:{-19,19}){g.setColour(dim);g.fillEllipse(at+dx-6.f,y-6,12,12);}
   for(int j=0;j<m.wires(i);j++){
    const float py=y+6*(j-.5f*(m.wires(i)-1)),width=4.4f-.48f*i;
    line(left,py+3,right,py+3,Colours::black.withAlpha(.66f),width+1);
    line(left,py,right,py,muted?foil:i<3?gold:dim,width);
    if(!muted)line(left,py-1,right,py-1,whiteC.withAlpha(.8f));
   }
  }
  if(pickup){
   draw("BRIDGE",673,463,153,35,gold,17,true,Justification::centredLeft);
   draw("NECK",1680,463,156,35,gold,17,true,Justification::centredRight);
   draw(String(100*(.045+.31*params[Tap]),1)+"% of string length from bridge",919,463,680,35,dim,19);
  }else{
   draw(String(m.count())+" courses",672,463,235,35,blue,18,true,Justification::centredLeft);
   draw("Modal   "+String(100-patch[Wave])+"%      /      Waveguide   "+String(patch[Wave])+"%",1250,463,584,35,dim,18,true,Justification::centredRight);
  }
 }else if(tab==Live::releaseTab){
  Cell stroke;stroke.reset(0,106);
  const double sustain=s.knob[3]*.01,extra=std::max(0.,(sustain-.6)/.4);
  const double d=std::min(5.,stroke[Decay]*.001*params[Length]);
  const double held=d*(1.+(std::min(1.,sustain/.6)-1.)*.88*(1-d/5.));
  const double rel=stroke[Release]*.001*params[Fade];
  const double end=std::min(5.,held+(5.-held)*extra*extra+rel+.015),fall=std::min(.012+rel,end/2);
  const float cut=706+1080*float(1.-fall/end);
  detail="Downstroke gate   /   Before palm and hand damping";
  for(int i=0;i<=10;i++)line(706+108*i,265,706+108*i,446,foil);
  for(int i=0;i<=4;i++)line(706,278+42*i,1786,278+42*i,foil);
  Path env;env.startNewSubPath(706,446);env.lineTo(710,278);env.lineTo(cut,278);env.lineTo(1786,446);
  scope(env,mint,3);env.closeSubPath();g.setColour(mint.withAlpha(.10f));g.fillPath(env);
  line(cut,267,cut,447,gold,2);
  draw("0 ms",675,458,111,38,dim,18);
  draw("Hold   "+String(roundToInt((end-fall)*1000))+" ms",885,458,330,38,mint,19);
  draw("Fade   "+String(roundToInt(fall*1000))+" ms",1260,458,320,38,gold,19);
  draw(String(end,2)+" s",1718,458,128,38,dim,18);
 }else{
  const bool output=tab==Live::outputTab;
  detail=output?"Strings + body + filter at rest   /   48 kHz":electric?"Internal cabinet path   /   48 kHz":"Acoustic path   /   48 kHz";
  responseCurve.measure(sel,tab,params);
  draw("dB",658,241,60,20,dim,14);draw("Hz",1800,487,48,21,dim,14);
  for(int db=-36;db<=18;db+=9){
   const float y=271+(18-db)*3.2f;
   line(728,y,1825,y,db==0?dim:foil);draw(String(db),654,int(y)-14,67,28,dim,16);
  }
  for(int f:{40,100,200,500,1000,2000,5000,10000,20000}){
   const float x=float(728+1097*std::log(f/40.)/std::log(500.));
   line(x,271,x,444,foil);draw(f<1000?String(f):String(f/1000)+"k",int(x)-42,453,84,38,dim,17);
  }
  Path path;
  for(int i=0;i<=CurveCache::bins;i++){
   const float y=271+(18-jlimit(-36.f,18.f,responseCurve.db[i]))*3.2f;
   if(i)path.lineTo(728.f+1097.f*i/CurveCache::bins,y);else path.startNewSubPath(728,y);
  }
  scope(path,tint);
 }
 draw(detail,1106,205,734,44,tint,19,true,Justification::centredRight);
 if(tab==Live::outputTab){
  for(int i=0;i<8;i++)patchKnob(g,sel,outputControls[i],knobX(i,8),607,i<4?gold:violet,146);
 }else if(tab==Live::releaseTab){
  for(int j=0;j<3;j++){
   const int x=releaseX(j);
   Graphics::ScopedSaveState save(g);
   g.addTransform(AffineTransform::scale(1.35f,1.35f,float(x),605.f));
   patchKnob(g,sel,releaseControls[j],x,605,j==0?tint:j==1?gold:violet,146);
  }
  const double ring=std::max(0.,4.4*(params[Fade]-1.));
  auto beside=[&](int j,const String& title,const String& one,const String& two,Colour c){
   const int x=releaseX(j)+100;draw(title,x,554,232,40,c,22,true,Justification::centredLeft);
   draw(one,x,596,232,28,whiteC,17,false,Justification::centredLeft);draw(two,x,624,232,28,whiteC,17,false,Justification::centredLeft);
  };
  beside(0,"Stroke duration","Scales the roll's decay","and the string sustain.",tint);
  if(s.latch)beside(1,"Key release","Latch keeps the pattern","running.",gold);
  else if(ring>0)beside(1,"Key release","Open strings ring up to",String(ring,2)+" s after key-up.",gold);
  else beside(1,"Key release","Raise above 100% for","extra ring on key-up.",gold);
  beside(2,"Bell to straight","","",violet);
  // The way down, from the moment of letting go to silence.
  const int left=releaseX(2)+100;line(left,650,left+226,650,foil);
  Path down;for(int i=0;i<=80;i++){const float x=left+226.f*i/80,y=float(650-50*dsp::WaveEnvelope::shape(i/80.,params[RingShape]));if(i)down.lineTo(x,y);else down.startNewSubPath(x,y);}
  scope(down,violet,2.4f);
 }else if(tab==Live::pickupsTab){
  for(int j=0;j<2;j++){
   const int x=pairX(j);
   Graphics::ScopedSaveState save(g);
   g.addTransform(AffineTransform::scale(1.35f,1.35f,float(x),605.f));
   patchKnob(g,sel,spec.first+j,x,605,j?gold:tint,146);
  }
  draw("Magnetic blend",869,554,348,44,tint,23,true,Justification::centredLeft);
  draw("Weights the sensed string harmonics.",869,600,349,49,whiteC,18,false,Justification::centredLeft);
  draw("Sensing position",1420,554,421,44,gold,23,true,Justification::centredLeft);
  draw("Move toward the bridge for more bite.",1420,600,422,49,whiteC,18,false,Justification::centredLeft);
 }else for(int j=0;j<spec.count;j++){
  const int x=knobX(j,spec.count);
  Graphics::ScopedSaveState save(g);
  g.addTransform(AffineTransform::scale(1.35f,1.35f,float(x),605.f));
  patchKnob(g,sel,spec.first+j,x,605,j<3?tint:gold,143);
 }
 drawStringSetup(g,sel,draw,panel,button2,ink,foil,dim);
}
template<class Label,class Surface,class Button>
void drawStringSetup(Graphics& g,int sel,Label& draw,Surface& panel,Button& button2,Colour ink,Colour foil,Colour dim){
 auto& patch=s.patches[sel];auto& m=instruments[sel];

 panel(27,756,1863,394,Colour(0xff222c33),Colour(0xff0b131b));
 draw("STRING SETUP",55,765,212,47,gold,22,true,Justification::centredLeft);
 int wires=0;for(int i=0;i<m.count();i++)wires+=m.wires(i);
 draw(String(m.count())+" courses   /   "+String(wires)+" strings",275,766,300,46,dim,19,false,Justification::centredLeft);
 draw("Click an open note to listen",580,766,315,46,blue,19,false);
 button2("Strum open",1650,766,203,44,l.preview==6);
 button2(String("Note balance: ")+(s.balance==0?"Off":s.balance==1?"Half":"Full"),1330,766,300,44,s.balance!=0);
 const char* titles[]={"Tune  /  st","Fine  /  ct","Level","Damping","Force","Pan"};
 draw("Course",46,817,112,30,dim,17);draw("Open",166,817,126,30,dim,17);
 draw("Pair",298,817,118,30,dim,17);
 for(int j=0;j<6;j++)draw(titles[j],430+218*j,817,201,30,dim,17);
 draw("Mute",muteX-10,817,square+20,30,dim,17);draw("Octave",octaveX-14,817,square+28,30,dim,17);
 int rowH=288/m.count();
 for(int i=0;i<m.count();i++){
  int y=849+i*rowH+(rowH-40)/2;
  const int octave=patch[lane(i,Octave)],note=m.tuning[i]+patch[lane(i,Tune)]+12*octave;
  g.setColour(whiteC.withAlpha(.07f));g.fillRect(48,y-4,1810,1);
  draw("0"+String(i+1),46,y,112,40,dim,18);
  button2(String(roots[note%12])+String(note/12-1),166,y,126,39,l.preview==i);
  char pair=m.pair(i);
  draw(pair=='0'?"Single":pair=='u'?"Unison":pair=='o'?"Octave":"Triple",298,y,118,40,blue,17,false);
  for(int j=0;j<6;j++){
   int id=lane(i,j),value=patch[id],x=430+j*218;
   double u=double(value-minimum(id))/(maximum(id)-minimum(id));
   panel(x,y,201,39,ink,Colour(0xff141d25),4);
   auto c=j<2?gold:j==5?pink:blue;
   g.setColour(foil);g.fillRect(x+12,y+18,111,4);g.setColour(c);
   g.fillRect(x+12,y+18,int(111*u),4);g.fillRoundedRectangle(float(x+9+111*u),float(y+11),6,18,2);
   draw((value>0&&minimum(id)<0?String("+"):String())+String(value),x+127,y,70,39,whiteC,18);
  }
  button2("M",muteX,y,square,square,patch[lane(i,Mute)]!=0);
  // The octave, with a lamp for each of its five places.
  panel(octaveX,y,square,square,Colour(0xff424951),Colour(0xff202327),5);
  draw((octave>0?"+":"")+String(octave),octaveX,y+2,square,25,octave?gold:whiteC,18);
  for(int k=-2;k<=2;k++){g.setColour(k==octave?gold:foil.brighter(.25f));g.fillRoundedRectangle(float(octaveX+4+(k+2)*7),float(y+29),4.f,4.f,2.f);}
 }
 draw("Drag vertically to adjust     /     Shift for fine control     /     Double-click to reset",38,1159,1540,32,blue,17,false,Justification::centredLeft);
 draw("STRUM LAB   " JucePlugin_VersionString,1590,1159,275,32,gold,17,true,Justification::centredRight);
}
void stringDown(int x,int y){
 auto& p=s.patches[editing];const int count=instruments[editing].count();
 if(x>=1650&&x<1853&&y>=766&&y<810)l.preview=6;
 if(x>=1330&&x<1630&&y>=766&&y<810)s.balance=(s.balance+1)%3;
 if(y>=849&&y<1137){
  int rowH=288/count,i=(y-849)/rowH;
  if(i>=count||std::abs((y-849)%rowH-rowH/2)>20)return;
  if(x>=166&&x<292)l.preview=i;
  else if(x>=muteX&&x<muteX+square)p.value[lane(i,Mute)]=1-p[lane(i,Mute)];
  else if(x>=octaveX&&x<octaveX+square)edit=lane(i,Octave);
  else if(x>=430&&x<1738&&(x-430)%218<201)edit=lane(i,(x-430)/218);
 }
}
void synthDown(int x,int y,const MouseEvent& e){
 const int tab=l.section;
 if(y>=105&&y<157&&x>=tabLeft&&x<tabLeft+tabStride*Live::sectionCount&&(x-tabLeft)%tabStride<tabWidth){
  l.section=(x-tabLeft)/tabStride;return;
 }
 if(y<174)return;
 editing=s.guitar;
 auto& p=s.patches[editing];
 const auto& spec=sections[tab];
 if(tab==Live::pickingTab||tab==Live::handTab)pickDown(x,y,e,tab==Live::handTab);
 else if(tab==Live::waveTab){
  if(y>=188&&y<235){
   if(x>=1710&&x<1852)p.value[layerAt+WvOn]=1-p[layerAt+WvOn];
   if(x>=1504&&x<1695)l.preview=6;
  }
  if(y>=waveListY&&y<waveListY+waveListH)for(int k=0;k<2;k++){
   const int left=waveListX+k*waveListStep;
   if(x>=left&&x<left+waveListW)tableMenu(k);
  }
  for(int i=WvGain;i<wvCount;i++){
   const int n=i-WvGain,dy=y-waveRow(n);
   if(std::abs(x-waveCentre(n))<65&&dy>=-51&&dy<=80)edit=layerAt+i;
  }
 }else if(y>=751)stringDown(x,y);
 else if(tab==Live::stringsTab&&x>=650&&x<=poleLeft+poleWidth&&y>=264&&y<452)
  l.preview=(y-264)*instruments[editing].count()/188;
 else if(tab==Live::pickupsTab&&x>=poleLeft-44&&x<poleLeft+poleWidth+44&&y>=256&&y<460){
  if(e.getNumberOfClicks()>=2)p.value[Tap]=factory(editing,Tap);
  else grabPickup(x);
 }else if(y>=540&&y<704){
  if(tab==Live::outputTab){
   for(int i=0;i<8;i++)if(std::abs(x-knobX(i,8))<69&&y>=561&&y<676)edit=outputControls[i];
  }else if(tab==Live::releaseTab){
   for(int j=0;j<3;j++)if(std::abs(x-releaseX(j))<87)edit=releaseControls[j];
  }else for(int j=0;j<spec.count;j++){
   const int cx=spec.count==2?pairX(j):knobX(j,spec.count);
   if(std::abs(x-cx)<87)edit=spec.first+j;
  }
 }
 if(edit>=0){
  if(e.getNumberOfClicks()>=2){p.value[edit]=factory(editing,edit);edit=-1;}
  else initial=p[edit];
 }
}
