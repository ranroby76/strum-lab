#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Registration.h"
namespace live {
// The Registration window. It opens above the pages and inside the plugin, so that it
// can't get lost behind the host. Its measures are those of the drawing, 2010 x 1440.
class RegisterWindow final:public juce::Component{
public:
 static constexpr int wide=2010,high=1440,boxX=606,boxW=800,boxY=230,fullH=664,shortH=300;
 static constexpr int fieldX=boxX+180,fieldW=420,sideX=boxX+616,sideW=144,rowH=56,idY=boxY+184,serialY=boxY+258,sendY=boxY+340,sendW=580,closeX=boxX+boxW-58,closeY=boxY+13,closeS=40;
 juce::TextEditor serial;juce::String note;
 // Too many wrong serials: no field and no working buttons until the day is over.
 bool locked=false;
 RegisterWindow(){
  using E=juce::TextEditor;
  serial.setColour(E::backgroundColourId,juce::Colour(0xff091820));serial.setColour(E::textColourId,whiteC);serial.setColour(E::outlineColourId,whiteC.withAlpha(.3f));serial.setColour(E::focusedOutlineColourId,gold);
  serial.setJustification(juce::Justification::centred);serial.setInputRestrictions(longest,allowed);
  // A held Return key must not use up the tries.
  serial.onReturnKey=[this]{const auto now=juce::Time::getMillisecondCounter();const bool held=now-keyAt<1100&&serial.getText()==keyText;keyAt=now;keyText=serial.getText();if(!held)send();};serial.onEscapeKey=[this]{close();};
  addChildComponent(serial);
 }
 void open(){note.clear();copiedAt=0;serial.clear();Registration::get().check();setVisible(true);toFront(false);arrange();if(serial.isVisible()&&isShowing())serial.grabKeyboardFocus();}
 void close(){if(serial.hasKeyboardFocus(true))serial.giveAwayKeyboardFocus();setVisible(false);}
 // Another plugin of the pack may have been registered in the meantime, or a lock is over.
 void refresh(){const auto& reg=Registration::get();if(isVisible()&&(shown!=reg.registered()||(!shown&&locked!=(reg.lockedFor()>0))))arrange();}
 void resized()override{arrange();}
 void paint(juce::Graphics& g)override{
  using namespace juce;
  g.fillAll(Colours::black.withAlpha(.62f));g.addTransform(AffineTransform::scale(getWidth()/float(wide),getHeight()/float(high)));
  const int h=shown?shortH:fullH;const auto r=Rectangle<int>(boxX,boxY,boxW,h).toFloat();
  g.setColour(Colour(0xff080909));g.fillRoundedRectangle(r.expanded(3),13);
  g.setGradientFill(ColourGradient(Colour(0xff303438),0,r.getY(),Colour(0xff1c1e20),0,r.getBottom(),false));g.fillRoundedRectangle(r,11);
  g.setColour(gold.withAlpha(.55f));g.drawRoundedRectangle(r.reduced(.5f),11,1.5f);
  text(g,"REGISTRATION",boxX+40,boxY+14,500,38,gold,25,Justification::centredLeft);
  g.setColour(whiteC.withAlpha(.16f));g.fillRect(boxX+24,boxY+66,boxW-48,1);
  button(g,"",closeX,closeY,closeS,closeS,false);
  {const float x=closeX+closeS*.5f,y=closeY+closeS*.5f;g.setColour(whiteC);g.drawLine(x-8,y-8,x+8,y+8,3);g.drawLine(x-8,y+8,x+8,y-8,3);}
  g.setColour(shown?green:pink);g.fillEllipse(float(boxX+40),float(boxY+94),14,14);
  text(g,shown?"This computer is registered":"Not registered",boxX+66,boxY+80,boxW-106,42,whiteC,23,Justification::centredLeft);
  text(g,"One serial for all plugins of the Mad MIDI Machines pack.",boxX+40,boxY+124,boxW-80,32,blue,18,Justification::centredLeft);
  const String id=Registration::computerId();
  text(g,"USER ID",boxX+40,idY,130,rowH,whiteC,19,Justification::centredLeft);
  g.setColour(Colour(0xff091820));g.fillRoundedRectangle(float(fieldX),float(idY),float(fieldW),float(rowH),5);
  text(g,id.isEmpty()?String("Unavailable"):id,fieldX,idY,fieldW,rowH,gold,29);
  if(id.isNotEmpty()){const bool copied=copiedAt&&Time::getMillisecondCounter()-copiedAt<1500;button(g,copied?"Copied":"Copy",sideX,idY,sideW,rowH,copied);}
  if(shown){text(g,note.isEmpty()?String("Thank you for supporting us!"):note,boxX+40,boxY+250,boxW-80,34,green,18);return;}
  text(g,"SERIAL",boxX+40,serialY,130,rowH,whiteC,19,Justification::centredLeft);
  if(locked){g.setColour(Colour(0xff091820));g.fillRoundedRectangle(float(fieldX),float(serialY),float(fieldW),float(rowH),5);text(g,"Locked for "+lockText(),fieldX,serialY,fieldW,rowH,pink,23);g.beginTransparencyLayer(.35f);}
  button(g,"Paste",sideX,serialY,sideW,rowH,false);button(g,"Register",fieldX,sendY,sendW,60,true,24);
  if(locked)g.endTransparencyLayer();
  if(locked)text(g,"Registering is locked for a day after "+String(Registration::mostTries)+" wrong serials. The plugin works as before.",boxX+40,boxY+410,boxW-80,36,pink,18);
  else text(g,note.isEmpty()?"Until then the sound pauses for "+String(roundToInt(Registration::demoRests))+" seconds after every "+String(roundToInt(Registration::demoPlays))+" seconds of playing.":note,boxX+40,boxY+410,boxW-80,36,note.isEmpty()?blue:pink,18);
  g.setColour(whiteC.withAlpha(.16f));g.fillRect(boxX+24,boxY+460,boxW-48,1);
  const char* lines[]={"1.   Copy your User ID.","2.   Enter it on the purchase page, in the box above your bundle, and click BUY NOW.","3.   Your serial appears in that box and comes by email too. Paste it here.","4.   Click Register."};
  for(int i=0;i<4;i++)text(g,lines[i],boxX+40,boxY+478+i*40,boxW-80,36,whiteC,18,Justification::centredLeft,false);
 }
 void mouseDown(const juce::MouseEvent& e)override{
  const int x=e.x*wide/std::max(1,getWidth()),y=e.y*high/std::max(1,getHeight());
  auto in=[&](int left,int top,int w,int h){return x>=left&&x<left+w&&y>=top&&y<top+h;};
  // A click outside or on the cross closes it.
  if(!in(boxX,boxY,boxW,shown?shortH:fullH)||in(closeX,closeY,closeS,closeS)){close();return;}
  if(in(sideX,idY,sideW,rowH)&&Registration::computerId().isNotEmpty()){juce::SystemClipboard::copyTextToClipboard(Registration::computerId());copiedAt=std::max(1u,juce::Time::getMillisecondCounter());}
  if(!shown&&!locked&&in(sideX,serialY,sideW,rowH)){serial.setText(juce::SystemClipboard::getTextFromClipboard().retainCharacters(allowed).substring(0,longest));note.clear();}
  if(!shown&&in(fieldX,sendY,sendW,60))send();
  repaint();
 }
 void send(){
  if(shown||locked)return;
  if(Registration::computerId().isEmpty())note="This computer can't be identified, so no serial fits it. Please write to us.";
  else if(serial.getText().trim().isEmpty())note="Type or paste your serial first.";
  else switch(Registration::get().enter(serial.getText())){
   case Registration::refused:{const int left=Registration::get().triesLeft();note="This serial does not fit this computer. "+juce::String(left)+(left==1?" try left.":" tries left.");break;}
   case Registration::suspended:note.clear();break;
   case Registration::accepted:note="Registered. Thank you for supporting us!";break;
   case Registration::notSaved:note="Registered until you close the host: the licence file could not be saved.";break;
  }
  arrange();
 }
private:
 static constexpr const char* allowed="0123456789.,";static constexpr int longest=24;
 inline static const juce::Colour gold{0xfff9cd8e},blue{0xffb8e8ff},whiteC{0xfff1ede6},dark{0xff151719},pink{0xffffbcb2},green{0xff98e0c0};
 // Which of the two faces is on: registered, or not yet.
 bool shown=false;juce::uint32 copiedAt=0,keyAt=0;juce::String keyText;
 static juce::String lockText(){
  const int minutes=std::max(1,int((Registration::get().lockedFor()+59999)/60000)),hours=minutes/60;
  return (hours?juce::String(hours)+" h ":juce::String())+juce::String(minutes%60)+" min";
 }
 void arrange(){
  shown=Registration::get().registered();
  if(const bool now=!shown&&Registration::get().lockedFor()>0;now!=locked){locked=now;note.clear();serial.clear();}
  serial.setVisible(!shown&&!locked);const float k=getWidth()/float(wide),v=getHeight()/float(high);
  serial.applyFontToAllText(juce::Font(juce::FontOptions(std::max(8.f,27*v),juce::Font::bold)));
  serial.setBounds(juce::Rectangle<int>(fieldX,serialY,fieldW,rowH).toFloat().transformedBy(juce::AffineTransform::scale(k,v)).toNearestInt());repaint();
 }
 static void text(juce::Graphics& g,const juce::String& t,int x,int y,int w,int h,juce::Colour c,float size,int a=juce::Justification::centred,bool bold=true){
  g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));g.setColour(c);g.drawFittedText(t,x,y,w,h,a,1,.66f);
 }
 static void button(juce::Graphics& g,const juce::String& t,int x,int y,int w,int h,bool on,float size=20){
  g.setColour(dark);g.fillRoundedRectangle(float(x-1),float(y-1),float(w+2),float(h+3),5);
  g.setGradientFill(juce::ColourGradient(on?juce::Colour(0xffffdfa9):juce::Colour(0xff484b4e),0,float(y),on?juce::Colour(0xffc4914e):juce::Colour(0xff212328),0,float(y+h),false));
  g.fillRoundedRectangle(float(x),float(y),float(w),float(h),5);text(g,t,x,y,w,h,on?dark:whiteC,size);
 }
};
}
