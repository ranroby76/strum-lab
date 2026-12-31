// Picking and Hand share contact banks. The upper panels leave room for section navigation.
int pickDrag=-1,pickG=0,pickSide=0,pickString=2,pickTake=0;
bool pickUp=false;
static constexpr int handDrag=contactParams+2;
Image picksArt[3];
static constexpr const char* pickSources[]={"Synthetic","Recorded","Hybrid","Hybrid + Body","Off"};
static constexpr const char* pickTypes[]={"Amber celluloid","Ocean nylon","Ruby jazz"};
static constexpr const char* pickNames[]={"Gain","Blend","Brightness","Length","Hardness","Variation","Robin","Velocity","Body feed","Width"};
static constexpr int plotX=81,plotW=1120;
// Places that Picking and Hand share, for drawing and for clicks.
struct Spot {int x,y,w,h;bool has(int a,int b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}};
static constexpr Spot bankA{1555,186,50,51},bankB{1614,186,50,51},bankCopy{1673,186,87,51},bankReset{1770,186,93,51},sourceList{1150,186,225,51};
// Three rows of five knobs: contact or strike, response, string.
static int bankX(int i){return 1250+i%5*140;}
static int bankY(int i){return i<5?292:i<10?418:544;}
static bool onBankKnob(int i,int x,int y){return Spot{bankX(i)-67,bankY(i)-46,134,115}.has(x,y);}
static int timeX(double ms){return plotX+roundToInt(ms*plotW/80.);}
void pickPreview(int which){
 const int g=s.guitar,i=which==2?6:std::min(pickString,instruments[g].count()-1);
 l.contactPreview=(g<<8)|(which==0?128:0)|(pickUp?64:0)|(i<<3)|pickTake;
}
void pickMenu(bool modes){
 PopupMenu list;const int g=s.guitar,side=s.picks[g].side,id=modes?CSource:CMaterial;
 const int value=s.picks[g].bank[side][id];
 for(int i=0;i<(modes?5:4);i++)list.addItem(i+1,modes?pickSources[i]:i?pickTypes[i-1]:"Auto",true,i==value);
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(modes?under(sourceList.x,sourceList.y+drop,sourceList.w,sourceList.h):under(647,551+drop,258,50),[self,g,side,id](int n){
  if(self&&n>0){self->s.picks[g].bank[side].value[id]=n-1;self->l.changed();self->repaint();}
 });
}
void chooseContact(){
 const int g=s.guitar,side=s.picks[g].side,take=pickTake;
 dialog=std::make_unique<FileChooser>("Replace take "+String(take+1)+" on all strings (first 80 ms)",File(),"*.wav");
 Component::SafePointer<Panel> self(this);
 dialog->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[self,g,side,take](const FileChooser& chooser){
  auto file=chooser.getResult();if(!self||file==File())return;
  auto& b=self->s.picks[g].bank[side];
  if(!PickFiles::importContact(file,b.slots[take])){
   AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Picking","Choose a mono or stereo WAV with a contact in the first 80 ms.");return;
  }
  b.value[CDisabled]=b[CDisabled]&~(1<<take);
  if(b[CSource]==Original||b[CSource]==NoContact)b.value[CSource]=Mixed;
  self->l.changed();self->repaint();
 });
}
// Imported WAVs cannot be brought back, so they are not replaced without a question.
void overImports(int g,int side,const String& what,std::function<void(Panel&)> act){
 if(!s.picks[g].bank[side].imported()){act(*this);return;}
 Component::SafePointer<Panel> self(this);
 AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Imported WAVs",what+" removes the WAVs you imported into bank "+(side?"B":"A")+". This cannot be undone.","Remove them","Cancel",this,
  ModalCallbackFunction::create([self,act](int yes){if(self==nullptr||!yes)return;act(*self);self->l.changed();self->repaint();}));
}
// The four buttons for the banks. Reset is for the page it is on.
bool bankDown(int x,int y,bool handView){
 const int g=pickG,from=pickSide,to=1-from;auto& p=s.picks[g];
 if(bankA.has(x,y))p.side=0;
 else if(bankB.has(x,y))p.side=1;
 else if(bankCopy.has(x,y))overImports(g,to,from?"B > A":"A > B",[g,from,to](Panel& a){auto& q=a.s.picks[g];q.bank[to].copy(q.bank[from]);q.side=to;});
 else if(!bankReset.has(x,y))return false;
 else if(handView)p.bank[from].hand.reset();
 else overImports(g,from,"Reset",[g,from](Panel& a){auto& b=a.s.picks[g].bank[from];b.resetContact();if(from)b.value[CSource]=Mixed;});
 return true;
}
void drawPickDesign(Graphics& g,int sel,bool handView){
 auto& patch=s.picks[sel];auto& b=patch.current();auto& m=instruments[sel];
 const int mat=b.material(sel),side=patch.side,n=m.count();
 pickString=std::min(pickString,n-1);PickShape env;env.read(b);
 if(!picksArt[0].isValid()){
  picksArt[0]=ImageFileFormat::loadFrom(BinaryData::AmberCelluloid_png,BinaryData::AmberCelluloid_pngSize);
  picksArt[1]=ImageFileFormat::loadFrom(BinaryData::OceanNylon_png,BinaryData::OceanNylon_pngSize);
  picksArt[2]=ImageFileFormat::loadFrom(BinaryData::RubyJazz_png,BinaryData::RubyJazz_pngSize);
  for(auto& im:picksArt)im=im.rescaled(480,480,Graphics::highResamplingQuality);
 }
 const Colour stroke(0xff4a5158),muted(0xffaebfc9),ink(0xff09141c),white=whiteC;
 auto box=[&](int x,int y,int w,int h,Colour top,Colour bot,int r=8){
  Rectangle<float> a{float(x),float(y),float(w),float(h)};
  g.setGradientFill(ColourGradient(top,0,float(y),bot,0,float(y+h),false));g.fillRoundedRectangle(a,float(r));
  g.setColour(stroke);g.drawRoundedRectangle(a,float(r),1);
 };
 auto text=[&](const String& t,int x,int y,int w,int h,Colour c,int size=18,int align=Justification::centred){
  g.setColour(c);g.setFont(Font(FontOptions(float(size),Font::bold)));g.drawFittedText(t,x,y,w,h,align,1,.77f);
 };
 auto line=[&](int x,int y,int u,int v,Colour c,float thickness=1.f){g.setColour(c);g.drawLine(float(x),float(y),float(u),float(v),thickness);};
 auto key=[&](String t,int x,int y,int w,int h,bool on=false,bool cool=false,int font=18){
  box(x,y,w,h,on?(cool?blue:Colour(0xffffe1b3)):Colour(0xff464b51),on?(cool?Colour(0xff76b6d7):Colour(0xffbd8543)):Colour(0xff222629),5);
  text(t,x,y,w,h,on?dark:white,font);
 };
 auto keyAt=[&](const String& t,const Spot& r,bool on=false){key(t,r.x,r.y,r.w,r.h,on);};
 auto bankKeys=[&]{
  text("Contact bank",1383,186,162,51,muted,18);keyAt("A",bankA,!side);keyAt("B",bankB,side!=0);
  keyAt(side?"B > A":"A > B",bankCopy);keyAt("Reset",bankReset);
 };
 auto title=[&](String t,int x,int y,int w,int end,Colour col){
  g.setColour(col);g.fillRect(x,y+6,5,18);text(t,x+16,y,w,30,col,16,Justification::centredLeft);
  line(x+w+22,y+15,end,y+15,stroke);
 };
 auto arrow=[&](int x,int y){Path p;p.addTriangle(float(x-7),float(y-4),float(x+7),float(y-4),float(x),float(y+5));g.setColour(gold);g.fillPath(p);};
 g.setColour(dark);g.fillRect(620,168,1277,577);g.fillRect(22,751,1876,405);
 box(624,174,396,563,Colours::black,Colour(0xff191b1e));
 box(1035,174,855,563,Colour(0xff303539),Colour(0xff191d21));
 box(27,756,1233,394,Colour(0xff202e37),Colour(0xff0b141c));
 box(1275,756,615,394,Colour(0xff303539),Colour(0xff191d21));
 if(handView){
#include "HandDesign.inc"
  return;
 }
 g.setColour(Colours::black);g.fillRect(626,182,392,270);
 g.drawImage(picksArt[mat],Rectangle<float>(696,189,252,252),RectanglePlacement::centred);
 text("<",630,257,40,120,muted,28);text(">",976,257,40,120,muted,28);
 text(pickTypes[mat],630,460,384,43,white,30);
 text(StringArray{"Medium   /   0.73 mm","Soft   /   0.46 mm","Hard   /   1.38 mm"}[mat],635,503,374,31,gold,18);
 key(StringArray{"Celluloid","Soft nylon","Jazz resin"}[mat],647,551,258,50);arrow(882,576);
 key("Auto",913,551,84,50,b[CMaterial]==0);
 for(int i=0;i<3;i++){
  int x=651+i*118;box(x,620,106,87,Colours::black,Colours::black);
  g.drawImage(picksArt[i],Rectangle<float>(float(x+19),629,68,68),RectanglePlacement::centred);
  if(i==mat){g.setColour(gold);g.drawRoundedRectangle(float(x),620,106,87,7,2.f);}
 }
 text("SOURCE",1053,186,90,51,muted,17);
 keyAt(pickSources[b[CSource]],sourceList);arrow(1353,211);bankKeys();
 title("C O N T A C T",1050,276,125,1178,gold);
 title("R E S P O N S E",1050,402,135,1188,blue);
 title("S T R I N G",1050,528,110,1178,mint);
 for(int i=0;i<10;i++){
  const int v=b[i];
  drawKnob(g,bankX(i),bankY(i),float(v-contactMin(i))/(contactMax[i]-contactMin(i)),i<5?gold:blue,
   String(v)+(i==CTime?" ms":"%"),pickNames[i],18,138);
 }
 for(int j=0;j<5;j++)patchKnob(g,sel,Hardness+j,bankX(10+j),bankY(10+j),mint,138);
 box(1062,637,800,61,ink,ink);text("Performance  /  Pick",1074,637,210,61,muted,19);
 line(1300,668,1777,668,stroke,6);const int pos=1300+roundToInt(4.77*s.knob[4]);
 line(1300,668,pos,668,gold,6);g.setColour(gold);g.fillEllipse(float(pos-11),657,22,22);
 text(String(s.knob[4].load())+"%",1784,637,74,61,gold,20);
 title("P I C K   T R A N S I E N T",53,784,244,557,gold);
 key("Import WAV",573,777,146,46);key("Restore",730,777,112,46);
 key("Pick only",861,777,118,46);key("One string",990,777,124,46);key("Strum",1125,777,110,46);
 box(53,840,1182,227,ink,ink);
 for(int i=0;i<=80;i+=5){
  int x=timeX(i);line(x,854,x,1027,i%10?Colour(0xff152630):Colour(0xff2a404d));
  if(i%10==0)text(i==80?"80 ms":String(i),x-34,1029,68,30,muted,15);
 }
 for(int i=-2;i<=2;i++)line(plotX,939+i*38,plotX+plotW,939+i*38,i?Colour(0xff23333f):stroke);
 PickSample sample;sample.select(b,pickString,n,pickTake);
 const Colour colour=mat==0?gold:mat==1?blue:pink;
 for(int i=0;i<plotW;i++){
  double lo=0,hi=0;
  for(int j=i*contactFrames/plotW;j<(i+1)*contactFrames/plotW;j++){auto z=sample.at(j);hi=std::max(hi,z);lo=std::min(lo,z);}
  double t=80.*i/plotW,scale=std::min(3.,.5+b[CGain]*.024);
  const bool inside=t>=env.begin&&t<env.end;
  const double h=inside?83*env.env(t)*scale:80.;
  line(plotX+i,939-roundToInt(std::min(84.,h*hi)),plotX+i,940+roundToInt(std::min(84.,-h*lo)),inside?colour:stroke,1.45f);
 }
 const int ax=timeX(env.begin),bx=timeX(env.rise),cx=timeX(env.fall),dx=timeX(env.end);
 line(ax,939,bx,862,blue,2);line(bx,862,cx,862,blue,2);line(cx,862,dx,939,blue,2);line(dx,854,dx,1023,blue,2);
 g.setColour(blue);for(auto p:{Point<int>{ax,939},{bx,862},{cx,862},{dx,939}})g.fillEllipse(float(p.x-5),float(p.y-5),10,10);
 text("Length  "+String(b[CTime])+" ms",55,1080,172,39,gold,18,Justification::centredLeft);
 text("String "+String(n-pickString)+(pickUp?"   /   Upstroke":"   /   Downstroke")+"   /   Take "+String(pickTake+1),236,1080,364,39,muted,18);
 text(sample.custom?"Imported WAV":"FreePats  /  Direct",622,1080,225,39,blue,17);
 text("Drag to edit the envelope",864,1080,366,39,blue,18,Justification::centredRight);
 title("S T R I N G",1300,784,112,1625,gold);key("Down",1643,777,112,46,!pickUp,true);key("Up",1765,777,97,46,pickUp,true);
 const int step=564/n;auto& sound=s.patches[sel];
 for(int i=0;i<n;i++){
  const int x=1300+i*step,w=step-7;
  bool chosen=i==pickString;
  auto c=chosen?Colour(0xff463523):Colour(0xff101b23);box(x,846,w,96,c,c);
  if(chosen){g.setColour(gold);g.drawRoundedRectangle(float(x),846,float(w),96,7,2);}
  const int note=m.tuning[i]+sound[lane(i,Tune)]+12*sound[lane(i,Octave)];
  text(String(n-i),x,849,w,31,chosen?gold:muted,15);
  const int num=m.wires(i);
  for(int j=0;j<num;j++)line(x+2,889+5*j,x+w-2,889+5*j,Colour(0xffdec6a4),float(num>1?2:7-i));
  text(sound[lane(i,Mute)]?"Mute":String(roots[(note%12+12)%12]),x,901,w,35,chosen?gold:blue,21);
 }
 title("R O U N D   R O B I N",1300,959,202,1860,blue);
 const int last=s.lastPick.load();
 for(int t=0;t<8;t++){
  int x=1300+t*71;
  String label=(b[CDisabled]&(1<<t))?String("-"):String(t+1);
  if(b.slots[t].loaded)label+="*";
  key(label,x,1002,64,47,t==pickTake,true);
  if(b[CLocked]==t+1){g.setColour(gold);g.drawRoundedRectangle(float(x),1002,64,47,5,2);}
  if(last>=0&&last%8==t)line(x+12,1056,x+52,1056,gold,3);
 }
 text(b[CLocked]?"Locked to take "+String(b[CLocked]):String(b[CRobin])+"% chance of switching takes on the next hit",1300,1064,560,32,muted,17,Justification::centredLeft);
 text("Right-click to exclude   /   Double-click to lock",1300,1100,560,31,blue,16,Justification::centredLeft);
 text(b[CSource]==Original?"Synthetic keeps the original sound. Try bank B for Hybrid or use Pick only to hear the sample.":"Drag knobs vertically   /   Double-click to reset   /   WAV replaces this take on all strings in the current bank. Use a trimmed 80 ms attack.",42,1159,1510,32,blue,17,Justification::centredLeft);
 text("STRUM LAB   " JucePlugin_VersionString,1590,1159,275,32,gold,17,Justification::centredRight);
}

void setPickTime(PickBank& b,int id,int v){
 PickShape a;a.read(b);
 int end=id==CTime?jlimit(5,80,v):int(a.end);
 int first=id==CStart?jlimit(0,end-3,v):std::min(b[CStart],end-3);
 int rise=jlimit(first+1,end-2,id==CRise?v:b[CRise]);
 int fall=jlimit(rise,end-1,id==CFall?v:b[CFall]);
 b.value[CStart]=first;b.value[CRise]=rise;b.value[CFall]=fall;b.value[CTime]=end;
}
void pickMove(const MouseEvent& e){
 auto& b=s.picks[pickG].bank[pickSide];
 int x=e.x*wide/getWidth();
 if(pickDrag>=handDrag){
  int i=pickDrag-handDrag;const int v=initial-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?6:2);
  b.hand.value[i]=jlimit(handMin(i),handMax(i),v);return;
 }
 if(pickDrag==contactParams){s.knob[4]=jlimit(0,100,roundToInt((x-1300)/4.77));return;}
 if(pickDrag>=CStart){setPickTime(b,pickDrag==contactParams+1?CTime:pickDrag,roundToInt((x-plotX)*80./plotW));return;}
 int v=initial-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?6:2);
 if(pickDrag==CTime)setPickTime(b,CTime,v);
 else b.value[pickDrag]=jlimit(0,100,v);
}
void pickDown(int x,int y,const MouseEvent& e,bool handView){
 pickG=s.guitar;auto& p=s.picks[pickG];pickSide=p.side;auto& b=p.bank[pickSide];
 auto hit=[&](int a,int c,int w,int h){return x>=a&&x<a+w&&y>=c&&y<c+h;};
 auto select=[&](int i){b.value[CMaterial]=(i+3)%3+1;};
 const int n=instruments[pickG].count();pickString=std::min(n-1,pickString);
 bool twice=e.getNumberOfClicks()>=2;
 // The row of the strings. Palm and Fret noise are with the hand.
 for(int j=0;j<(handView?2:5);j++)if(onBankKnob(10+j,x,y)){edit=handView?(j?Fret:Palm):Hardness+j;return;}
 if(bankDown(x,y,handView))return;
 if(handView){
  auto& h=b.hand;
  if(hit(1062,643,137,52))h.value[HTap]=0;
  else if(hit(1208,643,143,52))h.value[HTap]=1;
  else if(hit(919,777,148,46))l.handPreview=2*pickG+1;
  else if(hit(1080,777,152,46))l.handPreview=2*pickG;
  else{
   for(int i=0;i<8;i++)if(hit(644+(i%2)*184,451+(i/2)*65,173,54)){
    h.choose(i);l.handPreview=2*pickG+1;return;
   }
   for(int i=0;i<10;i++)if(onBankKnob(i,x,y)){
    if(twice)h.value[i]=handDefaults[i];
    else{pickDrag=handDrag+i;initial=h[i];}
    return;
   }
  }
  return;
 }
 if(hit(647,551,258,50))pickMenu(false);
 else if(hit(913,551,84,50))b.value[CMaterial]=b[CMaterial]?0:defaultMaterial(pickG)+1;
 else if(hit(625,182,56,270))select(b.material(pickG)-1);
 else if(hit(964,182,56,270))select(b.material(pickG)+1);
 else if(hit(651,620,354,87)&&(x-651)%118<106)select((x-651)/118);
 else if(sourceList.has(x,y))pickMenu(true);
 else if(hit(1290,637,500,61)){if(twice)s.knob[4]=initKnob[4];else{pickDrag=contactParams;pickMove(e);}}
 else if(hit(573,777,146,46))chooseContact();
 else if(hit(730,777,112,46))b.slots[pickTake].loaded=false;
 else if(hit(861,777,118,46))pickPreview(0);
 else if(hit(990,777,124,46))pickPreview(1);
 else if(hit(1125,777,110,46))pickPreview(2);
 else if(hit(53,840,1182,227)){
  PickShape a;a.read(b);
  pickDrag=contactParams+1;
  if(y<898&&std::abs(x-timeX(a.rise))<22)pickDrag=CRise;
  else if(y<898&&std::abs(x-timeX(a.fall))<22)pickDrag=CFall;
  else if(y>=898&&std::abs(x-timeX(a.begin))<18)pickDrag=CStart;
  pickMove(e);
 }
 else if(hit(1643,777,112,46))pickUp=false;
 else if(hit(1765,777,97,46))pickUp=true;
 else if(hit(1300,846,(564/n)*n,96)){pickString=(x-1300)/(564/n);pickPreview(1);}
 else if(hit(1300,1002,568,47)&&(x-1300)%71<64){
  pickTake=(x-1300)/71;int mask=b[CDisabled],bit=1<<pickTake;
  if(e.mods.isRightButtonDown()){
   if((mask^bit)!=255){if(b[CLocked]==pickTake+1)b.value[CLocked]=0;b.value[CDisabled]=mask^bit;}
  }else{
   if(twice){b.value[CDisabled]=mask&~bit;b.value[CLocked]=b[CLocked]==pickTake+1?0:pickTake+1;}
   pickPreview(0);
  }
 }else for(int i=0;i<10;i++){
  if(!onBankKnob(i,x,y))continue;
  if(twice){if(i==CTime)setPickTime(b,i,contactDefault[i]);else b.value[i]=contactDefault[i];}
  else{pickDrag=i;initial=b[i];}break;
 }
}
