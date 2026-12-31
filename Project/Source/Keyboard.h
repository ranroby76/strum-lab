#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Plugin.h"
namespace live {
// The keyboard along the bottom, drawn with depth like the one in Jay: a lit
// top, a front face that gets thinner when the key goes down, and raised short
// keys that throw a shadow. Its colours show what a key does. White stops and
// resets, light green plays Parts, light blue plays chords.
class Keyboard final:public juce::MidiKeyboardComponent{
 Settings& s;int shown=-1;
 using C=juce::Colour;using R=juce::Rectangle<float>;
 int low()const{return std::max(0,s.base-(s.layout?1:12));}
 int high()const{return std::min(127,s.base+48);}
 bool stops(int n)const{return s.layout&&n==s.base-1;}
 bool plays(int n)const{return n>=s.chordKey();}
 // Upper part first, then the lower part of a key's label.
 std::pair<juce::String,juce::String> text(int n)const{
  if(stops(n))return {"STOP",juce::String(n)};
  const int pc=n%12;
  if(plays(n))return {{},juce::String(roots[pc])+(pc==0||n==high()?juce::String(n/12-1):juce::String())};
  const int k=byKey[pc];if(k<0)return {};
  return {(s.layout==1?n>=s.userKey():n<s.base)?"U"+juce::String(k+1):juce::String(parts[k]),juce::String(n)};
 }
 static void rounded(juce::Graphics& g,R r,C top,C bottom,float corner){
  g.setGradientFill(juce::ColourGradient(top,0,r.getY(),bottom,0,r.getBottom(),false));g.fillRoundedRectangle(r,corner);
 }
 void drawWhiteNote(int n,juce::Graphics& g,R area,bool down,bool over,C,C)override{
  const C base=stops(n)?C(0xfff3f0e8):plays(n)?C(0xffa9d8f5):C(0xffaee6ac),glow(0xfff9b84e);
  const auto key=area.reduced(.7f,0).withTrimmedBottom(1);
  const float front=down?2.f:std::max(4.f,key.getHeight()*.085f);
  const auto top=key.withTrimmedBottom(front),lip=key.withTop(top.getBottom());
  rounded(g,top,down?base.darker(.35f):base.darker(.12f),down?base.darker(.12f):base.brighter(.35f),2);
  if(over&&!down){g.setColour(juce::Colours::white.withAlpha(.18f));g.fillRoundedRectangle(top,2);}
  if(down){g.setColour(glow.withAlpha(.55f));g.fillRoundedRectangle(top,2);}
  g.setColour(juce::Colours::white.withAlpha(.55f));g.fillRect(top.withWidth(1));
  g.setColour(juce::Colours::black.withAlpha(.28f));g.fillRect(top.withLeft(top.getRight()-1));
  // The front face, a step down, and the shade at the back.
  rounded(g,lip,base.darker(.45f),base.darker(1.3f),0);
  g.setColour(juce::Colours::white.withAlpha(down?.15f:.6f));g.fillRect(lip.withHeight(1));
  g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(.45f),0,top.getY(),juce::Colours::transparentBlack,0,top.getY()+top.getHeight()*.12f,false));
  g.fillRect(top.withHeight(top.getHeight()*.12f));
  const auto [name,number]=text(n);
  const float size=std::min(getKeyWidth()*.27f,top.getHeight()*.15f);
  auto write=[&](const juce::String& t,float up,float scale,bool bold){
   g.setFont(juce::Font(juce::FontOptions(size*scale,bold?juce::Font::bold:juce::Font::plain)));
   g.drawFittedText(t,top.withTop(top.getBottom()-size*(up+1.25f)).withHeight(size*1.2f).toNearestInt(),juce::Justification::centred,1,.7f);
  };
  g.setColour(C(0xff10202a));
  if(name.isNotEmpty())write(name,1.05f,1,true);
  if(number.isNotEmpty())write(number,.05f,name.isEmpty()?1.f:.88f,name.isEmpty()||stops(n));
 }
 void drawBlackNote(int n,juce::Graphics& g,R area,bool down,bool over,C)override{
  const auto key=area.reduced(area.getWidth()*.06f,0);
  if(!down){
   g.setColour(juce::Colours::black.withAlpha(.22f));g.fillRoundedRectangle(key.translated(3.5f,4).expanded(1),3);
   g.setColour(juce::Colours::black.withAlpha(.40f));g.fillRoundedRectangle(key.translated(2,2.5f),2);
  }
  const float front=down?2.f:std::max(4.f,key.getHeight()*.13f);
  const auto top=key.withTrimmedBottom(front),cap=top.reduced(1.4f,0).withTrimmedBottom(1);
  g.setColour(C(0xff08090b));g.fillRoundedRectangle(key,2);
  rounded(g,cap,C(down?0xff17191c:0xff24272b),C(down?0xff2b2f34:0xff474c53),1.5f);
  if(over&&!down){g.setColour(juce::Colours::white.withAlpha(.10f));g.fillRoundedRectangle(cap,1.5f);}
  if(down){g.setColour(C(0xfff9b84e).withAlpha(.6f));g.fillRoundedRectangle(cap,1.5f);}
  g.setColour(juce::Colours::white.withAlpha(.30f));g.fillRect(cap.withWidth(1).reduced(0,2));
  rounded(g,key.withTop(top.getBottom()),C(0xff30343a),C(0xff0b0c0e),2);
  if(plays(n))return;
  // The short keys among the Parts control the playing.
  constexpr const char* use[]={"","Slide","","Rel.","","","Fill","","Hold","","Latch",""};
  const float size=std::min(key.getWidth()*.34f,cap.getHeight()*.2f);
  g.setColour(C(0xffe9e5dc));g.setFont(juce::Font(juce::FontOptions(size,juce::Font::bold)));
  g.drawFittedText(use[n%12],cap.withTop(cap.getBottom()-size*1.5f).toNearestInt(),juce::Justification::centred,1,.6f);
 }
public:
 explicit Keyboard(Live& l):MidiKeyboardComponent(l.keyboard,horizontalKeyboard),s(l.s){
  setColour(whiteNoteColourId,C(0xff050608));setColour(shadowColourId,juce::Colours::transparentBlack);setColour(keySeparatorLineColourId,juce::Colours::transparentBlack);
  setBlackNoteLengthProportion(.6f);setBlackNoteWidthProportion(.66f);setScrollButtonsVisible(false);
  // Letters on the computer keyboard belong to the DAW.
  clearKeyMappings();setWantsKeyboardFocus(false);setVelocity(100/127.f,false);
 }
 // Shows the keys in use, over the full width. They move with the keyboard scale.
 void fit(bool always=true){
  const int now=s.base*3+s.layout;if((!always&&now==shown)||getWidth()<=0)return;
  shown=now;int count=0;for(int n=low();n<=high();n++)count+=!juce::MidiMessage::isMidiNoteBlack(n);
  setAvailableRange(low(),high());setLowestVisibleKey(low());setKeyWidth(getWidth()/float(count));repaint();
 }
};
}
