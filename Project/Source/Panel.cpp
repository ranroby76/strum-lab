#include "Keyboard.h"
#include "RegisterWindow.h"
#include "Manual.h"
#include <BinaryData.h>
#include <utility>
#include <numeric>
using namespace juce;
namespace live {
class Panel final:public AudioProcessorEditor,public Timer{
 Live& l;Settings& s;
 Image back,logo,portrait;Keyboard keys;RegisterWindow registerWindow;std::unique_ptr<ManualWindow> manual;
 int portraitModel=-1;
 // Match by name so a different CMake file order never swaps instruments.
 // Decode only when the selected instrument changes, on the editor thread.
 void drawPortrait(Graphics& g,int selected){
  if(portraitModel!=selected){
   const String key=String(instruments[selected].name).removeCharacters(" ")+"_jpg";
   int bytes=0;
   auto* data=BinaryData::getNamedResource(key.toRawUTF8(),bytes);
   portrait=data?ImageFileFormat::loadFrom(data,size_t(bytes)):Image();
   portraitModel=selected;
  }
  // The pictures are 2:1, and so is their place: the full width of the frame, with
  // nothing cut off. The name and its buttons have the strip below to themselves.
  constexpr float left=27,top=103,width=573,height=width/2,floor=top+height;
  g.setColour(Colours::black);g.fillRect(27,103,573,369);
  if(portrait.isValid())
   g.drawImage(portrait,Rectangle<float>(left,top,width,height),RectanglePlacement::centred);
  else diagram(g,selected);
  // The floor of the picture fades into the strip.
  const Colour shade(0xff070707);g.setGradientFill(ColourGradient(shade.withAlpha(0.f),0,floor-34,shade,0,floor,false));g.fillRect(left,floor-34,width,34.f);
  g.setGradientFill(ColourGradient(shade,0,floor,Colour(0xff17181a),0,472,false));g.fillRect(left,floor,width,472-floor);
 }
 // The drawing surface. The original art is 1920 x 1200. The second header adds
 // "drop" below the first one, the meter adds "side" at the right border, and the
 // keyboard comes below. Everything under the headers keeps its own coordinates
 // and is moved down by "drop" as a whole.
 static constexpr int artWide=1920,artHigh=1200,keysHigh=150,drop=90,side=90;
 static constexpr int wide=artWide+side,high=artHigh+keysHigh+drop,headEnd=90;
 // The second header, and the meter with the top and bottom of its scale.
 static constexpr int stripX=27,stripY=94,stripW=1866,stripH=80;
 // Both headers are centred on the Performance window. Above are the three pages and,
 // with the same size, the buttons that open the manual and the Registration window.
 // They are no pages;
 // below the tempo at the left, the style in the middle and the volume at the right.
 static constexpr int midX=619,midW=774,pageX=midX+5,pageStep=154,pageW=147,manualTab=Live::pageCount,registerTab=manualTab+1;
 static constexpr int itemY=stripY+13,itemH=54,tempoX=37,tempoW=162,syncX=207,syncW=112,scaleX=331,scaleW=276,volX=1636,volW=247,levelX=1403,levelW=223;
 // The right end of the first header: Stop, which lights up for a moment, then the size of the window.
 static constexpr int edgeW=266,edgeX=levelX-10-edgeW,styleTitleW=edgeX-10-midX;
 static constexpr int sizeW=200,sizeX=1890-sizeW,stopW=120,stopX=sizeX-10-stopW;
 static constexpr uint32 flash=200;uint32 stopAt=0;
 bool stopLit()const{return stopAt&&Time::getMillisecondCounter()-stopAt<flash;}
 // The Performance window: five buttons for the sound in a frame of their own, then
 // the knobs and the Parts at its bottom.
 static constexpr int soundX=657,soundY=139,soundStep=142,soundW=134,soundH=46,knobY=323,partY=668;
 // The third knob limits the velocities of the styles. The lamp above it switches it on.
 static constexpr int swingKnob=2,limitX=1100,lampY=238;
 // Below the styles: Footprint, Bass, and the time signature as two lists and a slash.
 static constexpr int footX=1431,footW=122,bassX=1559,bassW=164,timeW=60,timeH=41,timeY=679,topX=1733,bottomX=1811;
 // The menu for whole styles, in the right corner of the Genre window.
 static constexpr int styleMenuW=110,styleMenuX=1871-styleMenuW,styleMenuY=117,styleMenuH=34;
 Meter meter()const{return s.meter(s.style);}
 // The step under a place in the strum roll.
 // In sixteenths that is the first half of a cell, unless there is a hit in the other.
 int stepAt(int x){
  const int n=meter().steps(),i=jlimit(0,n-1,(x-217)*n/1648);
  return i%2&&!fineGrid()&&!pattern().grid[row][spot(bar(),i)][Velocity]?i-1:i;
 }
 // The roll shows sixteenths, like most DAWs, or every step of a 32nd. A pattern with
 // hits in between opens in 32nds. A choice for 32nds stays for the others as well.
 static constexpr int gridX=148,gridW=64;
 bool fineChoice=false,fineNow=false;const Pattern* gridOf=nullptr;
 bool fineGrid(){
  auto& pat=pattern();if(gridOf==&pat)return fineNow;
  gridOf=&pat;fineNow=fineChoice;const int length=pat.length,size=meter().steps();
  auto seen=[&](int i){return i%2&&barOf(i,length)<length&&stepOf(i,length)<size;};
  if(notes){for(auto& x:pat.tones)if(const uint32_t v=x;v&&seen(int(v&255)))fineNow=true;return fineNow;}
  for(auto& r:pat.grid)for(int i=1;i<cellCount&&!fineNow;i+=2)fineNow=r[i][Velocity]&&seen(i);
  return fineNow;
 }
 // The Genre window: the list of genres opens from a button, with their styles below.
 static constexpr int genreX=1431,genreY=163,genreW=440,genreH=50,styleY=232,styleH=85;
 int seenStyle=-1;
 // Five styles fit. The wheel or the bar at the right edge shows the others.
 static constexpr int styleRows=5,scrollX=1861,scrollW=9,styleBar=12;
 int styleTop=0;
 // The last genre holds the user's own styles.
 std::vector<int> ownStyles;
 static int genreCount(){return int(library().genres.size())+1;}
 bool ownGenre(int n)const{return n==genreCount()-1;}
 String genreName(int n)const{return ownGenre(n)?String("User"):library().genres[size_t(n)].name;}
 const std::vector<int>& shelf(int n)const{return ownGenre(n)?ownStyles:library().genres[size_t(n)].styles;}
 const std::vector<int>& shelf()const{return shelf(genre);}
 std::pair<int,int> placeOf(int id)const{
  if(!Settings::isOwn(id))return library().find(id);
  const auto at=std::find(ownStyles.begin(),ownStyles.end(),id);return {genreCount()-1,at==ownStyles.end()?0:int(at-ownStyles.begin())};
 }
 int lastTop()const{return std::max(0,int(shelf().size())-styleRows);}
 void scrollStyles(int to){styleTop=jlimit(0,lastTop(),to);repaint();}
 // The bar beside the styles: its way, the length of its handle and where that starts.
 static constexpr int barTop=styleY+4,barWay=styleRows*styleH-8;
 int barSize()const{return barWay*styleRows/std::max(styleRows,int(shelf().size()));}
 int barAt()const{return barTop+(barWay-barSize())*styleTop/std::max(1,lastTop());}
 // The handle follows the mouse, held where it was taken.
 void dragStyles(int y){const int room=std::max(1,barWay-barSize());scrollStyles(roundToInt((y-barHeld-barTop)*double(lastTop())/room));}
 int barHeld=0;
 void showGenre(int n){genre=n;const int at=placeOf(s.style).first==n?placeOf(s.style).second:0;scrollStyles(at<styleRows?0:at-styleRows/2);}
 void followStyle(){
  ownStyles=s.ownList();if(styleTop>lastTop())styleTop=lastTop();
  if(s.style!=seenStyle){seenStyle=s.style;gridOf=nullptr;showGenre(placeOf(seenStyle).first);}
 }
 void mouseMove(const MouseEvent& e)override{
  const int x=int(e.position.x*wide/getWidth()),y=int(e.position.y*high/getHeight())-drop;
  setMouseCursor(overEnd(x,y)?MouseCursor::LeftRightResizeCursor:MouseCursor::NormalCursor);
 }
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{
  const int x=int(e.position.x*wide/getWidth()),y=int(e.position.y*high/getHeight())-drop;
  // Over the picking roll the wheel moves it up and down.
  if(l.view==Live::playPage&&notes&&y>=820&&y<=1145&&x>=rollX&&x<noteLeft+noteWide){
   wheelRest+=(wheel.isReversed?-wheel.deltaY:wheel.deltaY)*12.f;const int rows=int(wheelRest);wheelRest-=float(rows);if(rows)scrollNotes(rows);return;
  }
  if(l.view!=Live::playPage||x<genreX||x>=genreX+genreW||y<styleY||y>=styleY+styleRows*styleH)return;
  // Small movements of a touchpad add up to a row.
  wheelRest+=(wheel.isReversed?-wheel.deltaY:wheel.deltaY)*8.f;const int rows=int(wheelRest);wheelRest-=float(rows);if(rows)scrollStyles(styleTop-rows);
 }
 float wheelRest=0;
 // 100 %, of which the window can take half to more than double. One and a half
 // times this is the drawing at its own size.
 static constexpr int usualW=1340,usualH=960;
 static_assert(usualW*high==usualH*wide);
 int sizeWait=-1;
 int percent()const{return roundToInt(getWidth()*100./usualW);}
 void resize(int p){setSize(roundToInt(usualW*p*.01),roundToInt(usualH*p*.01));}
 // Kept half a second after the last change, so that a drag is written once.
 void keepSize(){sizeWait=-1;if(percent()!=Defaults::loadSize())Defaults::saveSize(percent());}
 static constexpr int meterX=1910,meterY=22,meterW=73,meterH=1400,scaleTop=104,scaleEnd=1344;
 static constexpr float quiet=-60;
 float level[2]{-100,-100},hold[2]{-100,-100},loudest=-100;int held[2]{};bool clipped=false;
 Colour gold{0xfff9cd8e},blue{0xffb8e8ff},whiteC{0xfff1ede6},dark{0xff151719},pink{0xffffbcb2};
 int edit=-1,editing=0,fx=-1,fxRow=0;
 int genre=0,row=0,par=3,page=0,seenBar=0,drag=-1,initial=0,grab=-1;
 bool editFill=false,wasPlaying=false;
 // The tabs after the eight sliders draw a line over the whole bar.
 static constexpr int tabs=laneCount+lineCount-1,tabStep=60;
 Pattern* canvas=nullptr;int canvasBar=0;float penX=0,penY=0,startX=0,startY=0;int pen=0;bool rubber=false;
 std::array<int16_t,mostSteps*fine> before{};
 // The row above the strum roll: bar count, bar numbers and the four tools.
 static constexpr int barsX=1210,barX=1294,tools[]={1468,1560,1656,1772};
 static int barStep(int bars){return bars>maxBars?21:42;}
 int lineTab()const{return par-laneCount;}
 float lineY(int n,int v)const{return 1140.f-100.f*(v-lineMin[n])/(lineMax[n]-lineMin[n]);}
 // Draws from the last pointer position to this one. Shift makes one straight
 // line from where the drag began, the right button brings the line to rest.
 void draw(const MouseEvent& e,bool first){
  const int n=lineTab(),points=meter().steps()*fine;
  const float x=jlimit(0.f,points-1.f,(e.position.x*wide/getWidth()-217)*points/1648);
  const float share=jlimit(0.f,1.f,(1140+drop-e.position.y*high/getHeight())/100);
  float y=lineMin[n]+share*(lineMax[n]-lineMin[n]);
  if(n==BendLine&&std::abs(y)<12)y=0;
  if(rubber)y=float(lineRest[n]);
  auto to=[&](int i)->std::atomic<int16_t>&{return canvas->line[n][point(canvasBar,i)];};
  if(first){for(int i=0;i<points;i++)before[size_t(i)]=to(i);startX=penX=x;startY=penY=y;}
  const bool straight=e.mods.isShiftDown()&&!rubber;
  if(straight)for(int i=0;i<points;i++)to(i)=before[size_t(i)];
  const float x0=straight?startX:penX,y0=straight?startY:penY;
  const int a=roundToInt(std::min(x0,x)),b=roundToInt(std::max(x0,x));
  for(int i=a;i<=b;i++)to(i)=int16_t(roundToInt(std::abs(x-x0)<1?y:y0+(y-y0)*jlimit(0.f,1.f,(i-x0)/(x-x0))));
  penX=x;penY=y;pen=roundToInt(y);
 }
 // The button beside a stroke opens four sliders: how hard each string is struck, in the
 // order the pick meets them. Every Part has its own, and its fill plays with the same.
 static constexpr int strengthX=168,strengthW=44,popX=226,popY=430,popW=430,popH=330,popStep=98,popFloor=popY+246,popTrack=160;
 int strengthRow=-1,strengthDrag=-1;Pattern* strengthOf=nullptr;
 static constexpr int popSlider(int i){return popX+31+i*popStep;}
 Pattern& strengths(){return s.forStyle(s.style,l.activePart)[0];}
 void strengthMove(const MouseEvent& e){
  const float y=e.position.y*high/getHeight()-drop;
  strengthOf->strength[strengthRow][strengthDrag]=int16_t(jlimit(0,evenly,roundToInt((popFloor-y)*evenly/popTrack)));
 }
 void strengthDown(int x,int y,const MouseEvent& e){
  strengthOf=&strengths();
  if(y>=popY+popH-46&&y<popY+popH-10){
   const int n=(x-popX-20)/132;if(x<popX+20||n>2||(x-popX-20)%132>=126)return;
   if(n==0)l.audition=strengthRow;else if(n==1)for(auto& v:strengthOf->strength[strengthRow])v=evenly;else strengthOf->fall(strengthRow);
  }else if(y<popY+46&&x>=popX+popW-50)strengthRow=-1;
  else if(y>=popFloor-popTrack-12&&y<popFloor+34)for(int i=0;i<places;i++)if(x>=popSlider(i)-6&&x<popSlider(i)+80){
   if(e.getNumberOfClicks()==2)strengthOf->strength[strengthRow][i]=int16_t(strumFall[strengthRow][i]);
   else if(y<popFloor+12){strengthDrag=i;strengthMove(e);}
  }
 }
 Pattern& pattern(){return s.forStyle(s.style,l.activePart)[editFill||l.filling];}
 bool onFill()const{return editFill||l.filling;}
 // The bar on display. Fills and shortened Parts have fewer to show.
 int bar(){return onFill()?0:std::min(page,pattern().length-1);}
 // One manual for each open plugin window. It closes with it.
 void openManual(){
  if(!manual)manual=std::make_unique<ManualWindow>(*this,[self=SafePointer<Panel>(this)]{if(self){self->manual.reset();self->repaint();}});
  manual->setMinimised(false);manual->setVisible(true);manual->toFront(true);
 }
 // As long as this computer isn't registered, look every two seconds whether another plugin of the pack was.
 int askAgain=0;
 void followRegistration(){if(!Registration::get().registered()&&--askAgain<0){askAgain=48;Registration::get().check();}registerWindow.refresh();}
 void timerCallback()override{followRegistration();keys.fit(false);followBar();followStyle();followRoll();if(sizeWait>0&&--sizeWait==0)keepSize();readMeter();repaint();}
 // Peaks rise at once and fall by 24 dB a second. The thin line waits 1.5 seconds.
 void readMeter(){
  for(int k=0;k<2;k++){
   const float now=Decibels::gainToDecibels(l.peak[k].exchange(0.f),-100.f);
   level[k]=std::max(now,std::max(-100.f,level[k]-1.f));loudest=std::max(loudest,now);
   if(now>=Live::ceilingDb)clipped=true;
   if(now>=hold[k]){hold[k]=now;held[k]=36;}
   else if(--held[k]<0)hold[k]=std::max(level[k],hold[k]-1.f);
  }
 }
 void clearMeter(){clipped=false;loudest=-100;for(int k=0;k<2;k++){hold[k]=level[k];held[k]=0;}}
 // The background, put together once: the art, with plain rows repeated under the
 // header and under the strum roll, and plain columns before the right edge.
 static Image background(const Image& art){
  // The third knob has another name than in the art. The old one is covered with
  // the plain metal on both sides.
  Image plate=art.createCopy();
  {
   constexpr int left=1010,right=1188,top=386,bottom=418;
   Image::BitmapData pixels(plate,Image::BitmapData::readWrite);
   for(int y=top;y<bottom;y++){const Colour a=pixels.getPixelColour(left,y),b=pixels.getPixelColour(right,y);
    for(int x=left+1;x<right;x++)pixels.setPixelColour(x,y,a.interpolatedWith(b,float(x-left)/(right-left)));}
  }
  Image to(Image::RGB,wide,high,true);Graphics g(to);g.setImageResamplingQuality(Graphics::lowResamplingQuality);
  struct Piece{int to,size,from,count;};
  constexpr int under=92,cut=1180,edge=1906;
  const Piece down[]={{0,under,0,under},{under,drop,under-4,4},{under+drop,cut-under,under,cut-under},{cut+drop,keysHigh,cut-4,4},{cut+drop+keysHigh,artHigh-cut,cut,artHigh-cut}};
  const Piece across[]={{0,edge,0,edge},{edge,side,edge-4,4},{edge+side,artWide-edge,edge,artWide-edge}};
  for(auto& y:down)for(auto& x:across)g.drawImage(plate,x.to,y.to,x.size,y.size,x.from,y.from,x.count,y.count);
  auto panel=[&](Rectangle<float> r){
   g.setColour(Colour(0xff080909));g.fillRoundedRectangle(r.expanded(1.5f),11);
   g.setGradientFill(ColourGradient(Colour(0xff303438),0,r.getY(),Colour(0xff1c1e20),0,r.getBottom(),false));g.fillRoundedRectangle(r,10);
   g.setColour(Colour(0xff484b4f));g.drawRoundedRectangle(r.reduced(.5f),10,1);
  };
  panel(Rectangle<int>(stripX,stripY,stripW,stripH).toFloat());panel(Rectangle<int>(meterX,meterY,meterW,meterH).toFloat());
  return to;
 }
 // The output level, left and right, in dB below full scale.
 void drawMeter(Graphics& g){
  auto text=[&](String t,int x,int y,int w,int h,Colour c,float size,int a=Justification::centred){
   g.setFont(Font(FontOptions(size,Font::bold)));g.setColour(c);g.drawFittedText(t,x,y,w,h,a,1,.66f);
  };
  auto at=[](float db){return scaleEnd-(scaleEnd-scaleTop)*jlimit(0.f,1.f,(db-quiet)/-quiet);};
  const Colour low(0xff98e0c0),red(0xffff5a4a);
  text("LEVEL",meterX,meterY+8,meterW,24,gold,16);
  g.setColour(clipped?red:Colour(0xff351b1a));g.fillRoundedRectangle(float(meterX+8),float(meterY+36),float(meterW-16),24,4);
  text("CLIP",meterX+8,meterY+36,meterW-16,24,clipped?whiteC:Colour(0xff8d6a66),14);
  for(int db:{0,-3,-6,-9,-12,-18,-24,-30,-36,-42,-48,-54,-60}){
   const int y=roundToInt(at(float(db)));
   text(String(-db),meterX+3,y-10,22,20,db>=-3?pink:blue,14,Justification::centredRight);
   g.setColour(whiteC.withAlpha(.30f));g.fillRect(meterX+26,y,4,1);
  }
  for(int k=0;k<2;k++){
   const int x=meterX+31+k*19,w=16;
   g.setColour(Colour(0xff070b0e));g.fillRoundedRectangle(float(x-1),float(scaleTop-3),float(w+2),float(scaleEnd-scaleTop+6),3);
   // One lamp for every half dB.
   constexpr int lamps=120;const float step=(scaleEnd-scaleTop)/float(lamps);
   for(int i=0;i<lamps;i++){
    const float db=quiet+i*.5f;const Colour c=db>=-3?red:db>=-12?gold:low;
    g.setColour(c.withAlpha(level[k]>db?1.f:.11f));g.fillRect(float(x+1),scaleEnd-(i+1)*step+1,float(w-2),step-2);
   }
   if(hold[k]>quiet){g.setColour(whiteC);g.fillRect(float(x+1),at(hold[k])-1,float(w-2),3.f);}
   text(k?"R":"L",x-2,scaleEnd+6,w+4,20,blue,15);
  }
  g.setColour(Colour(0xff091820));g.fillRoundedRectangle(float(meterX+7),float(scaleEnd+32),float(meterW-14),34,4);
  text(loudest<=quiet?String("--"):String(loudest,1),meterX+8,scaleEnd+32,meterW-16,34,clipped?red:gold,18);
 }
 // Show the bar that is playing. A tab picked by hand stays until the next bar
 // starts, and nothing moves while the mouse is drawing.
 void followBar(){
  if(isMouseButtonDown())return;
  const int now=l.cursorBar;const bool on=l.playing;
  if(now!=seenBar||(on&&!wasPlaying))page=now;
  seenBar=now;wasPlaying=on;
 }
 void resized()override{
  registerWindow.setBounds(getLocalBounds());keys.setBounds(Rectangle<int>(28,1195+drop,1864,137).toFloat().transformedBy(AffineTransform::scale(getWidth()/float(wide),getHeight()/float(high))).toNearestInt());keys.fit();if(isTimerRunning())sizeWait=12;
 }
 void paint(Graphics& g)override{
  g.addTransform(AffineTransform::scale(getWidth()/float(wide),getHeight()/float(high)));
  auto box=[&](int x,int y,int w,int h,Colour c,float r=5){g.setColour(c);g.fillRoundedRectangle(float(x),float(y),float(w),float(h),r);};
  auto lab=[&](String t,int x,int y,int w,int h,Colour c,float font=21,bool bold=true,int a=Justification::centred){
   g.setFont(Font(FontOptions(font,bold?Font::bold:Font::plain)));g.setColour(c);g.drawFittedText(t,x,y,w,h,a,1,.66f);
  };
  auto button=[&](String text,int x,int y,int w,int h,bool on=false,float sz=20){
   box(x-1,y-1,w+2,h+3,dark);
   Colour top=on?Colour(0xffffdfa9):Colour(0xff484b4e),bot=on?Colour(0xffc4914e):Colour(0xff212328);
   g.setGradientFill(ColourGradient(top,0,float(y),bot,0,float(y+h),false));g.fillRoundedRectangle(float(x),float(y),float(w),float(h),5);
   lab(text,x,y,w,h,on?dark:whiteC,sz);
  };
  g.drawImageAt(back,0,0);drawMeter(g);
  g.setImageResamplingQuality(Graphics::highResamplingQuality);
  g.drawImage(logo,Rectangle<float>(26,15,178,72),RectanglePlacement::centred);
  // A small knob with its value beside it.
  auto dial=[&](String text,String value,int x,int y,int w,double f,bool live,bool bipolar=false){
   button("",x,y,w,itemH);const float cx=float(x+31),cy=float(y+27),to=float(-2.4+4.8*std::clamp(f,0.,1.));const Colour c=live?gold:Colour(0xff7d8790);
   g.setGradientFill(ColourGradient(Colour(0xffb9b4aa),0,cy-17,Colour(0xff4a4a4c),0,cy+17,false));g.fillEllipse(cx-14,cy-14,28,28);
   if(bipolar){g.setColour(whiteC);g.drawLine(cx,cy-23,cx,cy-18,2);}
   Path arc;arc.addCentredArc(cx,cy,19,19,0,bipolar?0.f:-2.4f,to,true);g.setColour(c);g.strokePath(arc,PathStrokeType(3.2f));
   g.setColour(dark);g.drawLine(cx+std::sin(to)*3,cy-std::cos(to)*3,cx+std::sin(to)*13,cy-std::cos(to)*13,3.2f);
   if(text.isNotEmpty())lab(text,x+60,y,w-150,itemH,whiteC,20,true,Justification::centredLeft);
   lab(value,text.isEmpty()?x+56:x+w-88,y,text.isEmpty()?w-62:76,itemH,live?gold:whiteC,text.isEmpty()?21:22,true,text.isEmpty()?Justification::centred:Justification::centredRight);
  };
  int sel=s.guitar,st=s.style,p=l.activePart,b=s.base;
  const int view=l.view;
  box(midX,21,midW,59,Colour(0xff111921),10);
  for(int i=0;i<Live::pageCount;i++)button(StringArray{"Play","Synthesis","Effects"}[i],pageX+i*pageStep,25,pageW,50,view==i,21);
  button("Manual",pageX+manualTab*pageStep,25,pageW,50,manual!=nullptr,21);
  {// The lamp: green when registered, gold while the demo pauses the sound.
   const bool done=Registration::get().registered(),open=registerWindow.isVisible();const int x=pageX+registerTab*pageStep;
   button(done?"Registered":"Register",x,25,pageW,50,open,21);g.setColour(done?Colour(0xff98e0c0):l.resting?gold:pink);g.fillEllipse(float(x+pageW-14),30,8,8);
  }
  box(midX,itemY-2,styleTitleW,itemH+4,Colour(0xff111921),10);
  if(l.resting)lab("Demo pause. Register to play without it.",midX+10,itemY,styleTitleW-20,itemH,pink,22);else lab(s.nameOf(st),midX+10,itemY,styleTitleW-20,itemH,gold,27);
  const int edge=s.patches[sel][Aggression];
  dial("Aggression",(edge>0?"+":"")+String(edge),edgeX,itemY,edgeW,.5+.005*edge,true,true);
  const int bpm=l.synced?l.tempo.load():s.bpm.load();
  dial({},String(bpm)+" BPM",tempoX,itemY,tempoW,(bpm-40)/200.,!l.synced);
  button("Sync",syncX,itemY,syncW,itemH,s.sync!=0,20);
  dial("Volume",String(s.vol.load())+"%",volX,itemY,volW,s.vol*.01,true);
  dial("Level",(s.level>0?"+":"")+String(s.level.load())+" dB",levelX,itemY,levelW,.5+.5*s.level/Settings::mostLevel,s.level!=0);
  // A button that opens a list: the text at the left, the choice before the arrow.
  auto list=[&](String text,String value,int x,int y,int w,int h){
   button("",x,y,w,h);
   lab(text,x+18,y,w-(value.isEmpty()?62:108),h,whiteC,20,true,Justification::centredLeft);if(value.isNotEmpty())lab(value,x+w-92,y,48,h,gold,22,true,Justification::centredRight);
   Path arrow;const float ax=float(x+w-25),ay=y+h*.5f;arrow.addTriangle(ax-8,ay-4,ax+8,ay-4,ax,ay+6);g.setColour(value.isEmpty()?gold:whiteC);g.fillPath(arrow);
  };
  list("Keyboard scale",String(b),scaleX,itemY,scaleW,itemH);
  // A little brighter than the page buttons, and gold for a moment when pressed.
  if(stopLit())button("Stop",stopX,23,stopW,54,true,22);
  else{
   box(stopX-1,22,stopW+2,57,dark);g.setGradientFill(ColourGradient(Colour(0xff686c70),0,23,Colour(0xff3a3d42),0,77,false));
   g.fillRoundedRectangle(float(stopX),23,float(stopW),54,5);lab("Stop",stopX,23,stopW,54,whiteC,22);
  }
  box(sizeX,21,sizeW,59,Colour(0xff111921),10);g.setColour(whiteC.withAlpha(.18f));g.drawRoundedRectangle(sizeX+.5f,21.5f,sizeW-1.f,58.f,10,1.f);
  lab("GUI size",sizeX+6,23,91,54,whiteC,20,true,Justification::centredRight);box(sizeX+108,36,2,28,whiteC,0);lab(String(percent())+"%",sizeX+121,23,74,54,gold,22,true,Justification::centredLeft);
  // Everything after this line is moved down, below the second header.
  g.addTransform(AffineTransform::translation(0.f,float(drop)));
  drawPortrait(g,sel);
  button("<",46,402,55,51);button(">",524,402,55,51);
  lab(instruments[sel].name,106,384,410,57,whiteC,31);
  lab(String(types[instruments[sel].type])+"    /    Select instrument  v",108,435,408,28,gold,17);
  lab("SPEED",50,499,123,39,dark,18);lab("GATE",455,499,123,39,dark,18);const int gx=461;
  for(int i=0;i<3;i++)button(StringArray{"1/2","1x","2x"}[i],57,545+55*i,111,45,s.speed==i);
  // Without Latch the pattern plays as long as the keys are pressed.
  button("Latch",gx,572,111,45,s.latch!=0);button("Velocity",gx,627,111,45,s.touch!=0);
  int a=l.display;
  lab("CHORD",239,534,150,37,blue,18);
  String name="--",detail="MIDI "+String(s.chordKey())+"+";
  if(a>=0){
   Chord c{a/34,a%34};name=String(roots[c.root])+names[c.q];
   if(int under=l.bass;under>=0)name+="/"+String(roots[under]);
   detail="";for(int i=0;i<12;i++)if(shapes[c.q]&(1u<<i))detail+=String(roots[(c.root+i)%12])+" ";
  }
  lab(name,227,563,174,84,whiteC,name.length()<4?73:46);
  lab(detail.trim(),233,645,162,36,blue,19);
  if(view==Live::synthPage){drawSynthesis(g,sel);return;}
  if(view==Live::effectsPage){drawEffects(g);return;}
  const bool fresh=savedAt&&Time::getMillisecondCounter()-savedAt<1800;
  box(644,124,728,76,Colour(0xff111921),10);g.setColour(whiteC.withAlpha(.18f));g.drawRoundedRectangle(644.5f,124.5f,727,75,10,1.f);
  const bool kept=soundSavedAt&&Time::getMillisecondCounter()-soundSavedAt<1800;
  for(int i=0;i<5;i++){
   const bool lit=(i==2&&fresh)||(i==1&&kept);const int x=soundX+i*soundStep;
   if(i>1){button(lit?"Default saved":StringArray{"Save as default","Strum open","Reset sound"}[i-2],x,soundY,soundW,soundH,lit,17);continue;}
   // The first two open lists.
   button("",x,soundY,soundW,soundH,lit);lab(lit?"Sound saved":i?"Save sound":"Load sound",x+5,soundY,soundW-28,soundH,lit?dark:whiteC,17);
   Path arrow;const float ax=float(x+soundW-15),ay=soundY+soundH*.5f;arrow.addTriangle(ax-6,ay-3,ax+6,ay-3,ax,ay+4);g.setColour(lit?dark:gold);g.fillPath(arrow);
  }
  for(int i=0;i<8;i++){
   if(i==swingKnob)continue;
   int x=728+(i%4)*186,y=knobY+(i/4)*185;float theta=(s.knob[i]-50)*.04712389f;
   Path path;path.addCentredArc(float(x),float(y),59,59,0,-2.35619f,theta,true);
   g.setColour(gold);g.strokePath(path,PathStrokeType(4));
   g.setColour(dark);g.drawLine(float(x)+std::sin(theta)*18,float(y)-std::cos(theta)*18,float(x)+std::sin(theta)*43,float(y)-std::cos(theta)*43,5);
   lab(String(s.knob[i].load())+"%",x-55,y+88,110,28,gold,18,false);
  }
  const Meter time=meter();const int size=time.steps();
  {// The velocity limiter. Switched off, it stays in sight but steps back.
   const bool on=s.limitOn!=0;const float x=limitX,y=knobY,theta=-2.35619f+4.71239f*(s.limit-1)/126.f;
   Path path;path.addCentredArc(x,y,59,59,0,-2.35619f,theta,true);g.setColour(gold);g.strokePath(path,PathStrokeType(4));
   g.setColour(dark);g.drawLine(x+std::sin(theta)*18,y-std::cos(theta)*18,x+std::sin(theta)*43,y-std::cos(theta)*43,5);
   if(!on){g.setColour(Colour(0xff26292c).withAlpha(.62f));g.fillEllipse(x-72,y-70,144,140);}
   g.setFont(Font(FontOptions("Segoe UI",24.f,Font::bold)));g.setColour(whiteC.withAlpha(on?1.f:.5f));g.drawFittedText("Velocity limit",limitX-88,383,176,28,Justification::centred,1,.8f);
   lab(String(s.limit.load()),limitX-55,knobY+88,110,28,gold.withAlpha(on?1.f:.5f),18,false);
   box(limitX-26,lampY-11,52,22,Colour(0xff2a2d30),4);
   if(on)box(limitX-20,lampY-9,40,18,Colour(0xff7dffa0).withAlpha(.22f),9);
   box(limitX-16,lampY-5,32,10,dark,5);box(limitX-15,lampY-4,30,8,on?Colour(0xff8dffab):Colour(0xff34463b),4);
  }
  for(int i=0;i<7;i++){
   int x=644+i*105;
   button("",x,partY,98,46,p==i,19);lab(parts[i],x,partY,98,26,p==i?dark:whiteC,18);
   lab(String(b+white[i]),x,partY+24,98,22,p==i?dark:blue,13);
  }
  const auto& styleList=shelf();const int styleCountHere=int(styleList.size());
  button("<",genreX,genreY,48,genreH);
  list(genreName(genre),{},genreX+54,genreY,genreW-108,genreH);
  {const bool saved=styleSavedAt&&Time::getMillisecondCounter()-styleSavedAt<1800;box(styleMenuX-10,styleMenuY+8,11,18,Colour(0xff2b2f32),0);button("",styleMenuX,styleMenuY,styleMenuW,styleMenuH,saved);
   lab(saved?"Saved":"Settings",styleMenuX+6,styleMenuY,styleMenuW-34,styleMenuH,saved?dark:whiteC,17);
   Path arrow;const float ax=float(styleMenuX+styleMenuW-17),ay=styleMenuY+styleMenuH*.5f;arrow.addTriangle(ax-7,ay-3,ax+7,ay-3,ax,ay+5);g.setColour(saved?dark:gold);g.fillPath(arrow);}
  if(styleList.empty()){lab("No styles of your own yet",genreX,styleY+140,genreW,36,whiteC,22);lab("Settings  >  Save as  keeps the style you play",genreX,styleY+178,genreW,30,blue,17,false);lab("Settings  >  Clear  starts an empty one",genreX,styleY+206,genreW,30,blue,17,false);}
  button(">",genreX+genreW-48,genreY,48,genreH);
  for(int i=0;i<styleRows&&styleTop+i<styleCountHere;i++){
   int j=styleList[size_t(styleTop+i)],y=styleY+i*styleH;constexpr int h=styleH-1;
   if(j==st)box(1433,y,438,h,Colour(0xff1e5373),2);
   lab(String(styleTop+i+1).paddedLeft('0',2),1440,y,44,h,blue,16,false);
   lab(s.nameOf(j)+(Settings::isOwn(j)&&!s.own(j).filed?" *":""),1491,y,222,h,j==st?whiteC:blue,23,j==st,Justification::centredLeft);
   box(1719,y+28,60,28,j==st?blue.withAlpha(.30f):whiteC.withAlpha(.08f),4);lab(text(s.timeOf(j)),1719,y+28,60,28,j==st?whiteC:blue,17,false);
   lab(String(s.bpmOf(j)),1790,y,68,h,blue,19,false);
  }
  if(styleCountHere>styleRows){
   box(scrollX,barTop,scrollW,barWay,whiteC.withAlpha(.08f),4);box(scrollX,barAt(),scrollW,barSize(),blue.withAlpha(drag==styleBar?.95f:.55f),4);
  }
  button(s.profile?"Footprint ON":"Footprint OFF",footX,timeY,footW,timeH,s.profile!=0,15);
  button(s.slash?"Bass: as played":"Bass: chord root",bassX,timeY,bassW,timeH,s.slash!=0,15);
  for(int i=0;i<2;i++){
   const int x=i?bottomX:topX;button("",x,timeY,timeW,timeH);
   lab(String(i?time.bottom:time.top),x+3,timeY,timeW-23,timeH,gold,21);
   Path arrow;const float ax=float(x+timeW-14),ay=timeY+timeH*.5f;arrow.addTriangle(ax-6,ay-2,ax+6,ay-2,ax,ay+5);g.setColour(whiteC);g.fillPath(arrow);
  }
  lab("/",topX+timeW,timeY-1,bottomX-topX-timeW,timeH,whiteC,24);
  auto& pat=pattern();const int shown=bar(),length=onFill()?1:pat.length.load();
  drawRollButtons(g);
  if(!notes)for(int i=0;i<tabs;i++){
   const int x=284+i*tabStep,channel=i>=TapOnly?i+1:i;
   button(StringArray{"Attack","Decay","Release","Velocity","Robin","Strings","Chance","Pick","Impact","Damp","Pitch","Volume"}[i],x,770,tabStep-4,40,par==channel,15);
   // A dot shows that a line has been drawn in this bar.
   if(channel>=laneCount&&!pat.flat(channel-laneCount,shown))box(x+tabStep-12,774,5,5,par==channel?dark:pink,2.5f);
  }
  // A click here changes between the Part and its fill.
  lab((p<7?String(parts[p]):"User "+String(p-6))+"    /    "+String(editFill||l.filling?"Fill":"Part")+(notes?String():"    /    "+String(role[row])),1006,765,198,49,pink,16);
  if(onFill())lab("One bar",barsX,770,246,40,blue,17);
  else{
   button(String(length)+(length>1?" bars":" bar"),barsX,770,78,40,false,16);
   for(int i=0;i<length;i++){
    const int step=barStep(length);button(String(i+1),barX+i*step,770,step-4,40,i==shown&&length>1,16);
    if(l.cursor>=0&&i==l.cursorBar)box(barX+4+i*step,806,step-12,3,blue,1);
   }
  }
  button(notes?"Clear notes":par<laneCount?"Reset row":"Reset line",tools[0],770,88,40,false,15);button("Reset Part",tools[1],770,92,40,false,15);
  button("Save Part as",tools[2],770,112,40,false,15);button("Load Part",tools[3],770,92,40,false,15);
  box(46,820,1824,325,Colour(0xff091820),1);
  lab((text(time)+"  "+feelName(pat.feel)).trimEnd(),48,820,gridX-50,26,blue,14);
  const int cell=fineGrid()?1:2;button(cell==1?"1/32":"1/16",gridX,821,gridW,24,false,14);
  if(notes)drawNotes(g);else{
  for(int k=0;k<7;k++){
   int y=847+(6-k)*27;
   if(k==row){box(46,y,1823,27,Colour(0xff452b34),0);box(46,y,171,27,pink,0);}
   lab(role[k],58,y,k<strums?strengthX-62:158,26,k==row?dark:blue,18,true,Justification::centredLeft);
   if(k<strums){
    const bool open=k==strengthRow;box(strengthX,y+2,strengthW,22,open?gold:Colour(0xff26292d),4);
    for(int i=0;i<places;i++){const int tall=std::max(1,strengths().strength[k][i]*16/evenly);box(strengthX+6+i*9,y+21-tall,6,tall,open?dark:gold,1);}
   }
   box(46,y+26,1824,1,whiteC.withAlpha(.11f),0);
  }
  lab(StringArray{"Attack ms",rings(row)?"Decay ms":"Damping %","Release ms","Velocity","RR %","Strings","Chance %","Pick %","Impact %","Damp %","Tap","Pitch bend","Volume %"}[par],46,1040,par<laneCount?171:112,93,pink,19);
  const int note=time.note(),beat=time.beat();
  auto left=[size](int i){return 217+(i*1648+size-1)/size;};const int now=l.cursor;
  for(int i=0;i<size;i+=cell){
   const int x=left(i),w=left(i+cell)-x;
   if(now>=i&&now<i+cell&&(onFill()||l.cursorBar==shown))box(x,820,w,322,blue.withAlpha(.19f),0);
   box(x,820,1,324,blue.withAlpha(i%beat==0?.58f:i%note==0?.36f:i%2?.10f:.22f),0);
   lab(count(time,i),x,820,w,26,i%beat?blue:gold,17);
  }
  // A hit between two sixteenths is drawn in its place there, half as wide.
  for(int i=0;i<size;i++){
   for(int k=0;k<7;k++)if(int v=pat.grid[k][spot(shown,i)][Velocity]){
    auto& c=pat.grid[k][spot(shown,i)];
    const bool whole=cell==2&&i%2==0&&!pat.grid[k][spot(shown,i+1)][Velocity];const int x=left(i),w=left(i+(whole?2:1))-x;
    box(x+3,851+(6-k)*27,w-6,18,(k==row?pink:gold).withAlpha((.32f+.68f*v/127.f)*(c[Chance]<100?.55f:1.f)),3);
    if(c[TapOnly]||c[Strings]!=AllStrings)lab(c[TapOnly]?(w>=32?"Tap":"T"):zones[c[Strings]],x+1,851+(6-k)*27,w-2,18,dark,w<34?11:15);
    if(k==row&&par<laneCount){int z=c[par],height=std::max(2,z*71/laneMax(row,par));
     const int bar=std::min(20,w-8);
     // Four digits of a long Decay need more room than a step of a long bar has.
     if(w>=34||z<1000||par==Strings)lab(par==Strings?String(zones[z]):String(z),x,1041,w,24,pink,w<34?12:16);
     box(x+(w-bar)/2,1139-height,bar,height,par==Impact&&c[TapOnly]?blue:pink,1);}
   }
  }
  if(par>=laneCount){
   const int n=lineTab(),points=size*fine;auto from=[&](int i){return pat.line[n][point(shown,i)].load();};
   for(int v:n==BendLine?std::initializer_list<int>{-200,-100,0,100,200}:std::initializer_list<int>{0,50,100}){
    const int y=roundToInt(lineY(n,v));
    box(217,y,1648,1,whiteC.withAlpha(v==lineRest[n]?.34f:.13f),0);
    lab(n==BendLine?(v>0?"+":"")+String(v/100)+(v%200==0&&v?" st":""):String(v),158,y-11,54,22,blue,14,false,Justification::centredRight);
   }
   Path path;for(int i=0;i<points;i++){
    const float x=217+1648.f*i/points,y=lineY(n,from(i));
    if(i)path.lineTo(x,y);else path.startNewSubPath(x,y);
   }
   path.lineTo(1865,lineY(n,from(points-1)));
   Path area(path);const float rest=n==BendLine?lineY(n,0):1140.f;area.lineTo(1865,rest);area.lineTo(217,rest);area.closeSubPath();
   g.setColour(pink.withAlpha(.24f));g.fillPath(area);g.setColour(pink);g.strokePath(path,PathStrokeType(2.6f,PathStrokeType::curved,PathStrokeType::rounded));
   if(canvas){
    const int x=jlimit(217,1775,217+int(penX*1648/points)+14),y=jlimit(1037,1118,int(lineY(n,pen))-26);
    box(x,y,86,24,dark,4);lab(n==BendLine?(pen>0?"+":"")+String(pen*.01,2)+" st":String(pen)+"%",x,y,86,24,whiteC,16);
   }
  }
  }
  lab(notes?"Click to add a note    /    Drag it, or its end for the length    /    Double-click or right-click to remove it    /    Wheel: up and down    /    Click a key to hear it"
   :par==laneCount+BendLine?"Pitch: draw bends of up to two semitones    /    Shift: straight line    /    Right-drag: back to rest"
   :par==laneCount+VolumeLine?"Volume: draw the loudness of the sound itself. Velocity stays as it is    /    Shift: straight line    /    Right-drag: back to 100"
   :par==Strings?"Strings: All, Low half, High half, Bass note, Alternate bass, or a single string from S1 (treble) to S6"
   :par==Impact?"Set Impact in Synthesis > Hand. Right-click a bar to switch that stroke between strum and tap only."
   :par==Damp?"Damp shortens only the selected strings. Zero adds no damping. Full closes the strings immediately."
   :par==PickAmount?"Pick: scale the contact of each hit independently of the ringing note"
   :par==Chance?"Chance: how often this hit is played. 100 plays it every time"
   :"Select a row    /    Double-click to add or remove a hit    /    Drag bars to edit    /    Four small bars: how hard each string of the stroke is hit",40,1159,1500,30,blue,17,false,Justification::centredLeft);
  lab("STRUM LAB    " JucePlugin_VersionString,1550,1159,313,30,gold,17,true,Justification::centredRight);
  if(strengthRow>=0){
   box(popX-3,popY-3,popW+6,popH+6,dark,12);g.setGradientFill(ColourGradient(Colour(0xff303438),0,float(popY),Colour(0xff1c1e20),0,float(popY+popH),false));
   g.fillRoundedRectangle(float(popX),float(popY),float(popW),float(popH),10);g.setColour(gold.withAlpha(.7f));g.drawRoundedRectangle(popX+.5f,popY+.5f,popW-1.f,popH-1.f,10,1.5f);
   lab(String(role[strengthRow])+"    /    "+(p<7?String(parts[p]):"User "+String(p-6)),popX+20,popY+10,popW-80,28,gold,21,true,Justification::centredLeft);
   lab("How hard each string is hit, in the order of the stroke",popX+20,popY+37,popW-40,22,blue,15,false,Justification::centredLeft);
   button("x",popX+popW-46,popY+10,32,30,false,18);
   const auto& values=strengths().strength[strengthRow];
   for(int i=0;i<places;i++){
    const int x=popSlider(i),v=values[i],tall=v*popTrack/evenly;
    box(x,popFloor-popTrack,74,popTrack,Colour(0xff091820),4);
    for(int part=1;part<4;part++)box(x,popFloor-part*popTrack/4,74,1,whiteC.withAlpha(.10f),0);
    box(x+4,popFloor-tall,66,tall,gold.withAlpha(.78f),3);box(x+4,popFloor-std::max(3,tall),66,3,whiteC,1);
    lab(String(v)+"%",x,popFloor-popTrack+4,74,24,v>84?dark:whiteC,17);
    lab(i==places-1?"4 to 6":String(i+1),x,popFloor+6,74,26,blue,18);
   }
   for(int i=0;i<3;i++)button(StringArray{"Listen","All equal","Reset"}[i],popX+20+i*132,popY+popH-44,126,34,false,17);
  }
 }
 // How the beats of the pattern on display are divided.
 String feelName(int feel)const{
  if(!meter().swings())return {};
  if(feel==quintuplets)return "5 a beat";
  const bool six=feel?feel>=128:s.swing16!=0;const int swing=feel?feel-(six?128:1):s.knob[swingKnob].load();
  return swing<10?"":swing>=60&&swing<=74&&!six?"triplets":"swing";
 }
 static String text(const Meter& m){return String(m.top)+"/"+String(m.bottom);}
 // What is counted at a step: the written notes, and what lies between them.
 static String count(const Meter& m,int i){
  const int note=m.note(),in=i%note;
  if(!in)return String(i/note+1);
  if(m.bottom==4)return in%2?String("."):StringArray{"","e","&","a"}[in/2];
  return in*2==note?"&":".";
 }
 // Two lists, one for each number. They only offer bars the sequencer has room for.
 void timeMenu(bool lower){
  const Meter now=meter();const int style=s.style;PopupMenu list;
  // A style with a Part of eight bars has no room for bars longer than 4/4.
  auto room=[most=s.full(style)?steps:mostSteps](Meter m){return m.steps()<=most;};
  if(lower)for(int n:{2,4,8,16})list.addItem(n,String(n),room(Meter::fit(now.top,n)),n==now.bottom);
  else for(int n=Meter::least(now.bottom);n<=Meter::most(now.bottom);n++)list.addItem(n,String(n),room({n,now.bottom}),n==now.top);
  Component::SafePointer<Panel> self(this);
  list.showMenuAsync(under(lower?bottomX:topX,timeY+drop,timeW,timeH),[self,lower,style](int n){
   if(self==nullptr||n<=0)return;
   const Meter m=self->s.meter(style);self->s.setMeter(style,Meter::fit(lower?m.top:n,lower?n:m.bottom));
   self->l.changed();self->repaint();
  });
 }
 void mouseDown(const MouseEvent& e)override{
  int x=e.x*wide/getWidth(),y=e.y*high/getHeight();drag=-1;grab=-1;noteDrag=0;
  edit=-1;fx=-1;pickDrag=-1;movingPickup=false;
  if(x>=meterX){clearMeter();repaint();return;}
  const bool second=y>=headEnd&&y<headEnd+drop;
  if(y>=headEnd+drop)y-=drop;
  if(!second&&y>=headEnd&&l.view==Live::playPage&&strengthRow>=0&&x>=popX&&x<popX+popW&&y>=popY&&y<popY+popH){strengthDown(x,y,e);l.changed();repaint();return;}
  // A click anywhere else closes the strengths, also one on the button they came from.
  const int strengthWas=std::exchange(strengthRow,-1);
  if(second){
   if(y<itemY||y>=itemY+itemH)return;
   if(x>=volX&&x<volX+volW){drag=9;initial=s.vol;}
   else if(x>=edgeX&&x<edgeX+edgeW){
    editing=s.guitar;
    if(e.getNumberOfClicks()>=2)s.patches[editing].value[Aggression]=0;
    else{edit=Aggression;initial=s.patches[editing][Aggression];}
   }
   else if(x>=levelX&&x<levelX+levelW){if(e.getNumberOfClicks()>=2)s.level=0;else{drag=11;initial=s.level;}}
   else if(x>=syncX&&x<syncX+syncW)s.sync=1-int(s.sync);
   else if(x>=scaleX&&x<scaleX+scaleW)scaleMenu();
   else if(x>=tempoX&&x<tempoX+tempoW&&!l.synced){drag=8;initial=s.bpm;}
  }else if(y<headEnd){
   if(y>=25&&y<75&&x>=pageX&&(x-pageX)%pageStep<pageW){
    const int n=(x-pageX)/pageStep;if(n<Live::pageCount)l.view=n;else if(n==manualTab){openManual();repaint();return;}else if(n==registerTab){registerWindow.open();repaint();return;}
   }
   if(x>=stopX&&x<stopX+stopW){l.panic=true;stopAt=std::max(1u,Time::getMillisecondCounter());}
   if(x>=sizeX&&x<sizeX+sizeW&&e.getNumberOfClicks()>=2)resize(Defaults::usualSize);
  }else if(x<601&&y<740){
   if(y>=380&&y<472){
    if(x<106||x>520)s.guitar=(s.guitar+(x<106?modelCount-1:1))%modelCount;
    else menu();
   }
   if(y>=545&&y<=702&&x<180)s.speed=(y-545)/55;
   if(x>=457&&y>=572&&y<617)s.latch=1-int(s.latch);
   if(x>=457&&y>=627&&y<672)s.touch=1-int(s.touch);
  }else if(l.view==Live::synthPage){synthDown(x,y,e);
  }else if(l.view==Live::effectsPage){effectsDown(x,y,e.getNumberOfClicks());
  }else if(x>=635&&x<1390&&y<740){
   if(y>=soundY&&y<soundY+soundH&&x>=soundX&&x<soundX+5*soundStep&&(x-soundX)%soundStep<soundW)soundButton((x-soundX)/soundStep);
   else if(x>=limitX-93&&x<limitX+93&&y<knobY+108){
    if(y>=lampY-14&&y<lampY+16){if(std::abs(x-limitX)<34)s.limitOn=1-int(s.limitOn);}
    else if(y>=lampY+16){drag=10;initial=s.limit;if(e.getNumberOfClicks()==2)s.limit=Settings::usualLimit;}
   }else if(y>=knobY-77&&y<knobY+293){
    drag=std::min(3,(x-635)/186)+(y>=knobY+108?4:0);initial=s.knob[drag];
    if(e.getNumberOfClicks()==2)s.knob[drag]=initKnob[drag];
   }
   if(x>=644&&x<1379&&y>=partY&&y<partY+46){int p=(x-644)/105;s.part=p;l.request=p;editFill=false;l.fillButton=false;}
  }else if(x>=1431&&x<1872&&y<741){
   if(y>=genreY&&y<genreY+genreH&&x<genreX+genreW){
    const int count=genreCount();
    if(x<genreX+51)showGenre((genre+count-1)%count);
    else if(x>=genreX+genreW-51)showGenre((genre+1)%count);
    else genreMenu();
   }
   if(y>=styleMenuY&&y<styleMenuY+styleMenuH&&x>=styleMenuX)styleMenu();
   const int shownStyles=std::min(styleRows,int(shelf().size())-styleTop);
   if(lastTop()>0&&x>=scrollX-10&&y>=styleY&&y<styleY+styleRows*styleH){
    // A click beside the handle brings its middle there, and it can be dragged on from that.
    drag=styleBar;const bool onHandle=y>=barAt()&&y<barAt()+barSize();barHeld=onHandle?y-barAt():barSize()/2;if(!onHandle)dragStyles(y);
   }
   else if(y>=styleY&&y<styleY+shownStyles*styleH){
    const int n=shelf()[size_t(styleTop+(y-styleY)/styleH)];StyleSound::choose(s,n);seenStyle=n;page=0;seenBar=-1;
   }
   if(y>=timeY&&y<timeY+timeH){
    if(x<footX+footW)s.profile=1-int(s.profile);
    else if(x>=bassX&&x<bassX+bassW)s.slash=1-int(s.slash);
    else if(x>=topX&&(x<topX+timeW||x>=bottomX))timeMenu(x>=bottomX);
   }
  }else if(notesDown(x,y,e)){
  }else if(y>=765&&y<818){
   if(x>=284&&x<284+tabs*tabStep){par=(x-284)/tabStep;if(par>=TapOnly)++par;}
   else if(x>=1006&&x<1204){editFill=!editFill;l.fillButton=editFill;}
   if(!onFill()&&x>=barsX&&x<barsX+78){auto& pat=pattern();const int n=pat.length;pat.resize(n>=(meter().steps()>steps?maxBars:mostBars)?1:n*2);page=std::min(page,pat.length-1);}
   if(!onFill()&&x>=barX&&x<barX+barStep(pattern().length)*pattern().length)page=(x-barX)/barStep(pattern().length);
   if(x>=tools[2])choosePart(x<tools[3]);
   else if(x>=tools[0]){
    int p=l.activePart;
    if(x>=tools[1]){s.restorePart(s.style,p,onFill());pattern().fit(meter());gridOf=rollOf=nullptr;page=std::min(page,pattern().length-1);}
    else if(par>=laneCount)pattern().flatten(lineTab(),bar());
    else s.restoreRow(s.style,p,row,onFill(),bar());
   }
  }else if(y>=820&&y<847&&x>=gridX&&x<gridX+gridW){fineChoice=fineNow=!fineGrid();
  }else if(y>=847&&y<1036&&x>=46&&x<1865){
   row=6-(y-847)/27;
   if(row<strums&&x>=strengthX&&x<strengthX+strengthW)strengthRow=strengthWas==row?-1:row;
   else if(x<217||e.mods.isRightButtonDown())l.audition=row;
   else if(e.getNumberOfClicks()>1){auto& c=pattern().grid[row][spot(bar(),stepAt(x))];c.reset(row,c[Velocity]?0:90);}
  }else if(y>=1037&&y<=1145&&x>=217&&x<1865&&par>=laneCount){
   canvas=&pattern();canvasBar=bar();rubber=e.mods.isRightButtonDown();draw(e,true);
  }else if(y>=1037&&y<=1145&&x>=217&&x<1865){
   int n=spot(bar(),stepAt(x));if(pattern().grid[row][n][Velocity]){auto& c=pattern().grid[row][n];if(par==Impact&&e.mods.isRightButtonDown())c.val[TapOnly]=1-c[TapOnly];else{grab=n;target=&c;mouseDrag(e);}}
  }
  l.changed();repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(pickDrag>=0){pickMove(e);repaint();return;}
  if(strengthDrag>=0){strengthMove(e);repaint();return;}
  if(noteDrag){notesMove(e);repaint();return;}
  if(canvas)draw(e,false);
  // "Few" values: filter types and octaves are few, so each takes a longer way.
  if(movingPickup)movePickup(e.x*wide/getWidth(),e.mods.isShiftDown());
  else if(edit>=0){int d=e.getDistanceFromDragStartY();s.patches[editing].value[edit]=jlimit(minimum(edit),maximum(edit),initial-d/(edit==Filter||edit==layerAt+WvFilter?10:(edit>=octaves&&edit<layerAt)||edit==layerAt+WvOctave?14:e.mods.isShiftDown()?6:edit==Aggression?1:2));}
  if(fx>=0)dragEffect(e);
  if(grab>=0)target->val[par]=(int16_t)jlimit(0,laneMax(row,par),roundToInt((1139.+drop-e.y*double(high)/getHeight())*laneMax(row,par)/71.));
  if(drag==styleBar)dragStyles(e.y*high/getHeight()-drop);
  else if(drag>=0){int v=initial-e.getDistanceFromDragStartY()/2;
   if(drag<8)s.knob[drag]=jlimit(0,100,v);
   else if(drag==8)s.bpm=jlimit(40,240,v);else if(drag==10)s.limit=jlimit(1,127,v);
   else if(drag==11)s.level=jlimit(-Settings::mostLevel,int(Settings::mostLevel),initial-e.getDistanceFromDragStartY()/8);else s.vol=jlimit(0,100,v);}
  repaint();
 }
 void mouseUp(const MouseEvent&)override{notesUp();movingPickup=false;l.changed();edit=drag=grab=fx=pickDrag=strengthDrag=-1;canvas=nullptr;repaint();}
 Cell* target=nullptr;
 #include "Designer.inc"
 #include "Notes.inc"
public:
 ~Panel()override{l.fillButton=false;if(sizeWait>0)keepSize();}
 explicit Panel(Live& a):AudioProcessorEditor(a),l(a),s(a.s),keys(a){
  logo=ImageCache::getFromMemory(BinaryData::fanan_logo_png,BinaryData::fanan_logo_pngSize);
  back=background(ImageCache::getFromMemory(BinaryData::Plate_png,BinaryData::Plate_pngSize));
  // Forget what was played while the window was closed.
  for(auto& p:l.peak)p=0.f;
  StyleFile::scan(s);followStyle();addAndMakeVisible(keys);addChildComponent(registerWindow);
  setResizable(true,true);setResizeLimits(usualW/2,usualH/2,usualW*Defaults::mostSize/100,usualH*Defaults::mostSize/100);
  if(auto* c=getConstrainer())c->setFixedAspectRatio(wide/double(high));
  // The size of the last time, or 100 %, as far as the screens have room for it.
  const int kept=Defaults::loadSize();int room=0;const auto& screens=Desktop::getInstance().getDisplays();
  if(kept)for(auto& d:screens.displays)room=std::max(room,std::min(d.userArea.getHeight()*100/usualH,d.userArea.getWidth()*100/usualW));
  else if(auto* d=screens.getPrimaryDisplay())room=(d->userArea.getHeight()-70)*100/usualH;
  const int want=kept?kept:Defaults::usualSize;resize(room?std::max(int(Defaults::leastSize),std::min(want,room)):want);
  startTimerHz(24);
 }
};
AudioProcessorEditor* Live::createEditor(){return new Panel(*this);}
}

