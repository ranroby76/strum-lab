// The picking roll, in the place of the strum roll. It holds single notes over a C chord,
// which move along with the chord that is played. A second guitar plays them.
bool notes=false;
static constexpr int rollX=46,rollStep=116,rollW=112,noteTop=847,noteHigh=13,noteRows=18,noteEnd=noteTop+noteRows*noteHigh,laneTop=noteEnd+4,laneEnd=1143;
static constexpr int noteLeft=217,noteWide=1648,sayX=290,sayEnd=1000;
// The lowest row in sight, the length of a new note, and the note that was touched last. A
// new note is as long as the last one that was drawn or picked up.
int noteLow=homeTone-1,noteLength=2,noteSel=-1;Pattern* noteOf=nullptr;
// 1 moves a note, 2 its end, 3 is the velocity lane.
int noteDrag=0,noteX=0,noteY=0,noteAdded=-1;RollNote noteWas;
static String noteName(int n){return String(roots[n%12])+String(n/12-1);}
static String noteRole(int n){switch(n%12){case 0:return "root";case 3:case 4:return "3rd";case 7:return "5th";case 10:case 11:return "7th";default:return {};}}
// The left edge of a step, and the step under a place.
static int stepLeft(int i,int size){return noteLeft+(i*noteWide+size-1)/size;}
static int stepUnder(int x,int size){return jlimit(0,size-1,(x-noteLeft)*size/noteWide);}
int noteUnder(int y)const{return noteLow+noteRows-1-(y-noteTop)/noteHigh;}
void scrollNotes(int rows){noteLow=jlimit(lowTone,highTone-noteRows+1,noteLow+rows);repaint();}
// The step a note starts at, counted from the bar on display. Below 0 if it began before that bar.
int noteFrom(const Pattern& pat,const RollNote& t){return (pat.barAt(t.at)-bar())*meter().steps()+stepOf(t.at,pat.length);}
// The note that covers a step of the bar on display. Of several it is the one that starts last.
int noteAt(const Pattern& pat,int step,int pitch){
 const int size=meter().steps();int best=-1,start=-10000;
 for(int i=0;i<Pattern::mostTones;i++){
  const auto t=RollNote::unpack(pat.tones[i]);if(!t.velocity||t.pitch!=pitch||pat.barAt(t.at)>=pat.length||stepOf(t.at,pat.length)>=size)continue;
  const int from=noteFrom(pat,t);if(step>=from&&step<from+t.length&&from>start){best=i;start=from;}
 }
 return best;
}
// Whether a place on a note is at its right end, where the mouse changes the length.
bool atEnd(const Pattern& pat,const RollNote& t,int x){
 const int size=meter().steps(),from=noteFrom(pat,t),start=stepLeft(std::max(0,from),size),end=stepLeft(std::min(size,from+t.length),size);
 return x>=end-std::min(14,(end-start)/3);
}
// The mouse pointer shows where that is.
bool overEnd(int x,int y){
 if(!notes||l.view!=Live::playPage||x<noteLeft||x>=noteLeft+noteWide||y<noteTop||y>=noteEnd)return false;
 const auto& pat=pattern();const int i=noteAt(pat,stepUnder(x,meter().steps()),noteUnder(y));return i>=0&&atEnd(pat,RollNote::unpack(pat.tones[i]),x);
}
// A length as a fraction of a whole note.
static String lengthName(int steps){const int part=std::gcd(steps,32);return String(steps/part)+"/"+String(32/part);}
bool selected(const Pattern& pat){return noteOf==&pat&&noteSel>=0&&pat.tones[noteSel]!=0;}
void hear(const RollNote& t){l.tonePreview=t.pitch+128*t.velocity;}
static bool hasStrokes(const Pattern& pat){for(int b=0;b<pat.length;b++)for(auto& r:pat.grid)for(int i=0;i<pat.slot();i++)if(r[spot(b,i)][Velocity])return true;return false;}
// A Part that has only notes, or only strokes, opens in the roll that holds them. After
// that the switch belongs to the user, until another Part comes up. "rollOf" is the
// pattern that was looked at last, null for one that has new contents.
const Pattern* rollOf=nullptr;
void followRoll(){
 const auto& pat=pattern();if(rollOf==&pat||isMouseButtonDown())return;
 rollOf=&pat;const bool tones=pat.hasTones();
 if(tones!=hasStrokes(pat)&&notes!=tones){notes=tones;noteSel=-1;gridOf=nullptr;}
 if(!notes||!tones)return;
 // All of its notes come into sight, if there is room for them.
 int low=highTone,top=lowTone;for(auto& x:pat.tones)if(const auto t=RollNote::unpack(x);t.velocity){low=std::min(low,t.pitch);top=std::max(top,t.pitch);}
 if(top-low<noteRows)noteLow=jlimit(lowTone,highTone-noteRows+1,std::clamp(noteLow,top-noteRows+1,low));
}
void drawRollButtons(Graphics& g){
 auto& pat=pattern();const bool hits=hasStrokes(pat);
 // The title in the picture behind says Strum Roll. The switch takes its place.
 g.setColour(dark);g.fillRoundedRectangle(rollX-2.f,768.f,rollStep+rollW+4.f,45.f,6.f);
 for(int k=0;k<2;k++){
  const bool on=notes==(k==1);const float x=float(rollX+k*rollStep);
  g.setGradientFill(ColourGradient(on?Colour(0xffffdfa9):Colour(0xff484b4e),0,770,on?Colour(0xffc4914e):Colour(0xff212328),0,810,false));g.fillRoundedRectangle(x,770,float(rollW),40,5);
  g.setFont(Font(FontOptions(16.f,Font::bold)));g.setColour(on?dark:whiteC);g.drawFittedText(k?"Picking roll":"Strum roll",int(x),770,rollW,40,Justification::centred,1,.7f);
  // A dot shows which of the two has anything in it.
  if(k?pat.hasTones():hits){g.setColour(on?dark:pink);g.fillEllipse(x+rollW-11,775,5,5);}
 }
}
void drawNotes(Graphics& g){
 auto box=[&](int x,int y,int w,int h,Colour c,float r=0){g.setColour(c);g.fillRoundedRectangle(float(x),float(y),float(w),float(h),r);};
 auto lab=[&](const String& t,int x,int y,int w,int h,Colour c,float size,int a=Justification::centred){g.setFont(Font(FontOptions(size,Font::bold)));g.setColour(c);g.drawFittedText(t,x,y,w,h,a,1,.66f);};
 auto button=[&](const String& t,int x,int y,int w,int h,bool on,float size){
  box(x-1,y-1,w+2,h+3,dark,5);g.setGradientFill(ColourGradient(on?Colour(0xffffdfa9):Colour(0xff484b4e),0,float(y),on?Colour(0xffc4914e):Colour(0xff212328),0,float(y+h),false));
  g.fillRoundedRectangle(float(x),float(y),float(w),float(h),5);lab(t,x,y,w,h,on?dark:whiteC,size);
 };
 auto& pat=pattern();const Meter time=meter();const int shown=bar(),size=time.steps(),cell=fineGrid()?1:2,beat=time.beat(),written=time.note(),now=l.cursor;
 const bool some=selected(pat);const auto sel=some?RollNote::unpack(pat.tones[noteSel]):RollNote{};
 lab(some?noteName(sel.pitch)+"  "+noteRole(sel.pitch)+"    /    length "+lengthName(sel.length)+"    /    velocity "+String(sel.velocity)
  :String("Written over C, follows every chord. Drag the right end of a note for its length"),sayX,770,sayEnd-sayX,40,some?gold:blue,16);
 for(int k=0;k<noteRows;k++){
  const int n=noteLow+k,y=noteEnd-(k+1)*noteHigh;const bool black=byKey[n%12]<0;const String place=noteRole(n);
  if(black)box(noteLeft,y,noteWide,noteHigh,Colour(0xff050f15));
  if(n%12==0)box(noteLeft,y,noteWide,noteHigh,gold.withAlpha(.10f));else if(n%12==4||n%12==7)box(noteLeft,y,noteWide,noteHigh,blue.withAlpha(.07f));
  box(rollX,y,171,noteHigh-1,Colour(0xffd6dade));if(black)box(rollX,y,104,noteHigh-1,Colour(0xff17191c),2);
  lab(noteName(n),rollX+8,y-1,60,noteHigh,black?blue:dark,11.5f,Justification::centredLeft);
  if(place.isNotEmpty()&&!black)lab(place,rollX+112,y-1,52,noteHigh,dark,11.5f,Justification::centredRight);
  box(noteLeft,y+noteHigh-1,noteWide,1,whiteC.withAlpha(n%12==0?.26f:.08f));
 }
 for(int i=0;i<size;i+=cell){
  const int x=stepLeft(i,size),w=stepLeft(i+cell,size)-x;
  if(now>=i&&now<i+cell&&(onFill()||l.cursorBar==shown))box(x,820,w,322,blue.withAlpha(.19f));
  box(x,820,1,324,blue.withAlpha(i%beat==0?.58f:i%written==0?.36f:i%2?.10f:.22f));lab(count(time,i),x,820,w,26,i%beat?blue:gold,17);
 }
 box(rollX,noteEnd+1,1824,2,whiteC.withAlpha(.20f));
 const int here=shown*size;
 for(int i=0;i<Pattern::mostTones;i++){
  const auto t=RollNote::unpack(pat.tones[i]);const int in=stepOf(t.at,pat.length),home=pat.barAt(t.at);
  if(!t.velocity||home>=pat.length||in>=size)continue;
  const int from=home*size+in,a=std::max(from,here),b=std::min(from+t.length,here+size);if(a>=b)continue;
  const bool chosenOne=some&&i==noteSel,own=home==shown;const int x=stepLeft(a-here,size),w=stepLeft(b-here,size)-x,k=t.pitch-noteLow;
  const Colour c=(chosenOne?pink:gold).withAlpha((.36f+.64f*t.velocity/127.f)*(own?1.f:.5f));
  if(k>=0&&k<noteRows){const int y=noteEnd-(k+1)*noteHigh;box(x+1,y+1,std::max(3,w-2),noteHigh-3,c,3);}
  // Out of sight above or below, it leaves a mark at the edge.
  else box(x+1,k<0?noteEnd-2:noteTop,std::max(3,w-2),2,c);
  if(own){const int tall=std::max(2,t.velocity*(laneEnd-laneTop)/127);box(x+4,laneEnd-tall,chosenOne?10:7,tall,chosenOne?pink:gold.withAlpha(.8f),1);}
 }
 lab("Velocity",rollX+4,laneTop,84,laneEnd-laneTop,pink,17);
 for(int k=0;k<2;k++){
  const int x=rollX+92+k*38,y=laneTop+13;button({},x,y,34,30,false,14);
  Path arrow;const float ax=x+17.f,ay=y+15.f;if(k)arrow.addTriangle(ax-7,ay-4,ax+7,ay-4,ax,ay+6);else arrow.addTriangle(ax-7,ay+4,ax+7,ay+4,ax,ay-6);g.setColour(gold);g.fillPath(arrow);
 }
}
// The parts of the lower window that belong to the picking roll. False for all others.
bool notesDown(int x,int y,const MouseEvent& e){
 if(y>=765&&y<818&&x>=rollX&&x<rollX+2*rollStep){if((x-rollX)%rollStep<rollW){notes=x>=rollX+rollStep;noteSel=-1;gridOf=nullptr;}return true;}
 if(!notes)return false;
 auto& pat=pattern();const int size=meter().steps(),cell=fineGrid()?1:2,shown=bar();
 if(y>=765&&y<818){
  if(x>=sayX&&x<sayEnd)return true;
  if(x>=tools[0]&&x<tools[1]){pat.clearTones(shown);noteSel=-1;return true;}
  noteSel=-1;return false;
 }
 if(y<noteTop||y>1145||x<rollX||x>=noteLeft+noteWide)return false;
 if(x<noteLeft){
  if(y<noteEnd)hear({0,noteUnder(y),95,8});
  else if(y>=laneTop+13&&y<laneTop+43&&x>=rollX+92&&x<rollX+164)scrollNotes(x<rollX+130?12:-12);
  return true;
 }
 noteOf=&pat;noteX=x;noteY=y;const int step=stepUnder(x,size);
 if(y>=laneTop){noteDrag=3;noteAdded=-1;notesMove(e);return true;}
 if(y>=noteEnd)return true;
 const int pitch=noteUnder(y),i=noteAt(pat,step,pitch);const bool twice=e.getNumberOfClicks()==2;
 if(i>=0){
  // The second click of a double-click keeps the note that the first one made.
  if(e.mods.isRightButtonDown()||(twice&&i!=noteAdded)){pat.tones[i]=0;noteSel=noteAdded=-1;gridOf=nullptr;return true;}
  noteSel=i;noteAdded=-1;noteWas=RollNote::unpack(pat.tones[i]);noteLength=noteWas.length;
  // One that began in a bar before can only be made longer or shorter here.
  noteDrag=atEnd(pat,noteWas,x)?2:noteFrom(pat,noteWas)<0?0:1;hear(noteWas);
 }else if(!e.mods.isRightButtonDown()&&!twice){
  const RollNote t{spot(shown,step/cell*cell),pitch,90,noteLength};noteSel=noteAdded=pat.add(t);
  if(noteSel>=0){noteWas=t;noteDrag=2;hear(t);}
 }else noteSel=noteAdded=-1;
 return true;
}
void notesMove(const MouseEvent& e){
 auto& pat=*noteOf;const int size=meter().steps(),cell=fineNow?1:2,shown=bar();
 const int x=roundToInt(e.position.x*wide/getWidth()),y=roundToInt(e.position.y*high/getHeight())-drop;
 if(noteDrag==3){
  // All notes that start in this cell, or only the selected one if it does.
  const int step=stepUnder(noteX,size)/cell*cell,v=jlimit(1,127,(laneEnd-y)*127/(laneEnd-laneTop));
  auto starts=[&](const RollNote& t){const int in=stepOf(t.at,pat.length);return t.velocity&&pat.barAt(t.at)==shown&&in>=step&&in<step+cell;};
  const bool one=selected(pat)&&starts(RollNote::unpack(pat.tones[noteSel]));
  for(int i=0;i<Pattern::mostTones;i++){auto t=RollNote::unpack(pat.tones[i]);if(!starts(t)||(one&&i!=noteSel))continue;t.velocity=v;pat.tones[i]=t.pack();}
  return;
 }
 if(!selected(pat))return;
 auto t=noteWas;const int from=noteFrom(pat,t),moved=(x-noteX)*size/noteWide/cell*cell;
 if(noteDrag==2){
  // A new note keeps the length of the last one until the mouse has moved a little.
  if(std::abs(x-noteX)<5)return;
  const int to=(jmax(x,noteLeft)-noteLeft)*size/noteWide/cell*cell+cell;t.length=jlimit(cell,int(RollNote::longest),noteAdded>=0||noteWas.length>=cell?to-from:noteWas.length+moved);
  noteLength=t.length;
 }else{
  // Off the top or the bottom the roll follows.
  if(y<noteTop)scrollNotes(1);else if(y>=noteEnd)scrollNotes(-1);
  t.at=spot(shown,jlimit(0,size-1,from+moved));t.pitch=jlimit(lowTone,highTone,noteUnder(jlimit(noteTop,noteEnd-1,y)));
  if(t.pitch!=RollNote::unpack(pat.tones[noteSel]).pitch)hear(t);
 }
 pat.tones[noteSel]=t.pack();
}
// Of two notes with the same start and height the one that was moved there stays.
void notesUp(){
 if(noteDrag&&noteDrag<3&&noteOf&&selected(*noteOf)){
  const auto t=RollNote::unpack(noteOf->tones[noteSel]);
  for(int i=0;i<Pattern::mostTones;i++)if(const auto o=RollNote::unpack(noteOf->tones[i]);i!=noteSel&&o.velocity&&o.at==t.at&&o.pitch==t.pitch)noteOf->tones[i]=0;
 }
 noteDrag=0;
}
