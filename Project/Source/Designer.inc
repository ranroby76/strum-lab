// Shared by the performance view and the synthesis editor.
std::unique_ptr<FileChooser> dialog;
// Saves "blob", or hands the content of a chosen file to "apply". "type" is the
// ending and "what" names the content in messages.
void chooseFile(bool save,String what,String name,String type,MemoryBlock blob,int64 most,std::function<bool(const MemoryBlock&,const File&)> apply){
 static File dir=File::getSpecialLocation(File::userDocumentsDirectory);
 dialog=std::make_unique<FileChooser>((save?"Save ":"Load ")+what,save?dir.getChildFile(File::createLegalFileName(name)+"."+type):dir,"*."+type);
 int mode=save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode;
 Component::SafePointer<Panel> self(this);
 dialog->launchAsync(mode|FileBrowserComponent::canSelectFiles,[self,save,what,type,blob,most,apply](const FileChooser& chosen){
  auto file=chosen.getResult();
  if(!self||file==File())return;
  bool ok=false;dir=file.getParentDirectory();
  if(save){
   if(file.getFileExtension().isEmpty()){
    file=file.withFileExtension(type);
    if(file.existsAsFile()){AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"File exists","Select the existing ."+type+" file to confirm replacement.");return;}
   }
   if(file.hasFileExtension(type))ok=file.replaceWithData(blob.getData(),blob.getSize());
  }else{
   MemoryBlock data;
   ok=file.getSize()<=most&&file.loadFileAsData(data)&&apply(data,file);
   if(ok){self->l.changed();self->repaint();}
  }
  if(!ok)AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Strum Lab",
    save?"Could not save the "+what+".":"This file is not a valid ."+type+" "+what+".");
 });
}
// The guitar in use with its knobs and effects, in a file anywhere.
void chooseSound(bool save){
 chooseFile(save,"guitar sound",s.nameOf(s.style),"fpluck",SoundFile::whole(s),SoundFile::bytes,[this](const MemoryBlock& data,const File&){return SoundFile::apply(s,data);});
}
uint32 soundSavedAt=0;
static String quoted(const String& name){return "\""+name+"\"";}
// The guitar of any style, listed by genre, for the style on display.
void soundMenu(){
 constexpr int again=1000,original=1001,file=1002;const int now=s.style;const bool own=Settings::isOwn(now);
 PopupMenu list;list.addItem(again,"Guitar of "+quoted(s.nameOf(now))+" as saved",!own||StyleSound::guitar(s,now)>=0);
 if(!own&&StyleSound::file(s,now).existsAsFile())list.addItem(original,"Guitar of "+quoted(s.nameOf(now))+" as it came");
 list.addSeparator();
 for(int i=0;i<genreCount();i++){
  PopupMenu sub;
  for(int id:shelf(i))if(const int g=StyleSound::guitar(s,id);g>=0)sub.addItem(id+1,s.nameOf(id)+"   ("+instruments[g].name+")");
  if(sub.getNumItems())list.addSubMenu(genreName(i),sub);
 }
 list.addSeparator();list.addItem(file,"From a file...");
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(soundX,soundY+drop,soundW,soundH),[self,now](int id){
  if(self==nullptr||id<=0)return;
  if(id==file){self->chooseSound(false);return;}
  auto& s=self->s;const auto data=id==original?StyleSound::original(now):StyleSound::stored(s,id==again?now:id-1);
  if(!SoundFile::apply(s,data)){self->styleTrouble("This guitar sound could not be loaded.");return;}
  self->l.changed();self->repaint();
 });
}
// Own styles are saved with their guitar. A built-in style can get another guitar alone,
// or both together become a style of the user. Save in the list of styles keeps both.
void keepMenu(){
 const int now=s.style;const bool own=Settings::isOwn(now);PopupMenu list;
 if(own)list.addItem(1,"Save "+quoted(s.nameOf(now))+" with this guitar");
 else{list.addItem(2,"Use this guitar for "+quoted(s.nameOf(now)));list.addItem(4,"Save style and guitar as...");}
 list.addSeparator();list.addItem(3,"Guitar to a file...");
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(soundX+soundStep,soundY+drop,soundW,soundH),[self](int id){
  if(self==nullptr||id<=0)return;
  if(id==1)self->saveStyle();else if(id==4)self->nameStyle();else if(id==3)self->chooseSound(true);
  else if(StyleSound::keep(self->s)){self->soundSavedAt=std::max(1u,Time::getMillisecondCounter());self->repaint();}
  else self->styleTrouble("Could not save the guitar in "+StyleSound::folder().getFullPathName());
 });
}
// The Part on display, always together with its fill.
void choosePart(bool save){
 const int style=s.style,part=l.activePart;
 chooseFile(save,"Part",s.nameOf(style)+" "+(part<7?String(parts[part]):"User "+String(part-6)),"fpart",PartFile::encode(s,style,part),PartFile::most,
  [this,style,part](const MemoryBlock& data,const File&){page=0;seenBar=-1;gridOf=rollOf=nullptr;return PartFile::apply(s,style,part,data);});
}
uint32 savedAt=0;
void saveDefault(){
 if(Defaults::save(s,s.guitar))savedAt=std::max(1u,Time::getMillisecondCounter());
 else AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Strum Lab","Could not save the default sound in "+Defaults::folder().getFullPathName());
}
void menu(){
 PopupMenu root;
 for(int kind=0;kind<2;kind++){
  PopupMenu sub;
  for(int g=kind?15:0;g<(kind?modelCount:15);g++)
   sub.addItem(g+1,instruments[g].name,true,s.guitar==g);
  root.addSubMenu(kind?"Plucked instruments":"Guitars",sub);
 }
 Component::SafePointer<Panel> self(this);
 root.showMenuAsync(PopupMenu::Options(),[self](int id){
  if(self!=nullptr&&id>0&&id<=modelCount){
   self->s.guitar=id-1;self->l.changed();self->repaint();
  }
 });
}
// Opens a list right below a button, whose place is given on the drawing surface.
PopupMenu::Options under(int x,int y,int w,int h){
 const float a=getWidth()/float(wide),b=getHeight()/float(high);
 return PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(Rectangle<float>(x*a,y*b,w*a,h*b).toNearestInt())).withMinimumWidth(roundToInt(w*a));
}
// Whole styles, each with its guitar: save, save as, load and clear.
uint32 styleSavedAt=0;
void showStyle(int id){
 s.select(id);gridOf=rollOf=nullptr;page=0;seenBar=-1;followStyle();showGenre(genreCount()-1);seenStyle=id;l.changed();repaint();
}
void styleTrouble(String what){AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Strum Lab",what);}
// Saves the style in its place, a built-in one too. Only a new one is asked for a name.
void saveStyle(){
 const int id=s.style;
 if(!Settings::isOwn(id)){
  if(!StyleFile::keep(s)){styleTrouble("Could not save the style in "+StyleFile::builtIn(id).getParentDirectory().getFullPathName());return;}
  styleSavedAt=std::max(1u,Time::getMillisecondCounter());l.changed();repaint();return;
 }
 if(!s.own(id).filed){nameStyle();return;}
 if(StyleFile::save(s,id)<0){styleTrouble("Could not save the style in "+StyleFile::folder().getFullPathName());return;}
 styleSavedAt=std::max(1u,Time::getMillisecondCounter());showStyle(id);
}
void keepStyle(String name){
 const int id=StyleFile::saveAs(s,s.style,name);
 if(id<0){styleTrouble(int(s.ownList().size())>=Library::ownMost?"There is room for "+String(Library::ownMost)+" styles of your own. Save over one of them.":"Could not save the style in "+StyleFile::folder().getFullPathName());return;}
 styleSavedAt=std::max(1u,Time::getMillisecondCounter());showStyle(id);
}
void nameStyle(){
 auto* window=new AlertWindow("Save style as","Style and guitar go to the User genre. The name:",MessageBoxIconType::NoIcon,this);
 window->addTextEditor("name",s.nameOf(s.style));window->addButton("Save",1,KeyPress(KeyPress::returnKey));window->addButton("Cancel",0,KeyPress(KeyPress::escapeKey));
 Component::SafePointer<Panel> self(this);
 window->enterModalState(true,ModalCallbackFunction::create([self,window](int answer){
  if(self==nullptr||!answer)return;
  const String name=StyleFile::tidy(window->getTextEditorContents("name"));
  if(name.isEmpty()){self->styleTrouble("Please give the style a name.");return;}
  const int there=StyleFile::named(self->s,name);
  if((there<0&&!StyleFile::file(name).existsAsFile())||(there==self->s.style&&!self->s.own(there).filed)){self->keepStyle(name);return;}
  AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Save style as","There is a style named \""+name+"\" already. Replace it?","Replace","Cancel",self.getComponent(),
   ModalCallbackFunction::create([self,name](int yes){if(self!=nullptr&&yes)self->keepStyle(name);}));
 }),true);
 // Ready to type over the name.
 if(auto* box=window->getTextEditor("name")){box->grabKeyboardFocus();box->selectAll();}
}
void loadStyle(){
 chooseFile(false,"style",{},"fstyle",{},StyleFile::most,[this](const MemoryBlock& data,const File& file){
  // The guitar has a file of its own. An older style has none and plays the one in use.
  MemoryBlock guitar;const File sound=StyleFile::partner(file);if(sound.existsAsFile()&&sound.getSize()<=SoundFile::bytes)sound.loadFileAsData(guitar);
  const int id=StyleFile::bring(s,data,guitar);if(id<0)return false;StyleSound::choose(s,id);showStyle(id);return true;});
}
// The style on display stays as it is, with its guitar. An empty one in the User genre
// takes over and starts with the same guitar.
void clearStyle(){
 StyleSound::leave(s);s.start.reset();const int id=StyleFile::blank(s);if(id<0){styleTrouble("There is room for "+String(Library::ownMost)+" styles of your own.");return;}
 editFill=false;l.fillButton=false;showStyle(id);
}
void revertStyle(){
 const int id=s.style;Component::SafePointer<Panel> self(this);
 AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Back to the original","Your saved version of "+quoted(s.nameOf(id))+", rhythm and guitar, will be deleted. This cannot be undone.","Delete it","Cancel",this,
  ModalCallbackFunction::create([self,id](int yes){
   if(self==nullptr||!yes||self->s.style!=id)return;
   if(!StyleFile::revert(self->s)){self->styleTrouble("Could not delete the saved style in "+StyleFile::builtIn(id).getParentDirectory().getFullPathName());return;}
   self->gridOf=self->rollOf=nullptr;self->page=0;self->seenBar=-1;self->l.changed();self->repaint();
  }));
}
void styleMenu(){
 const int now=s.style;PopupMenu list;list.addSectionHeader("Style and guitar");list.addItem(1,"Save "+quoted(s.nameOf(now)));list.addItem(2,"Save as...");list.addItem(3,"Load...");
 if(!Settings::isOwn(now))list.addItem(5,"Back to the original...",s.hasSaved(now)||StyleSound::file(s,now).existsAsFile());
 list.addSeparator();list.addItem(4,"Clear   (starts an empty style)");
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(styleMenuX,styleMenuY+drop,styleMenuW,styleMenuH),[self](int id){
  if(self==nullptr)return;
  if(id==1)self->saveStyle();else if(id==2)self->nameStyle();else if(id==3)self->loadStyle();else if(id==4)self->clearStyle();else if(id==5)self->revertStyle();
 });
}
void genreMenu(){
 PopupMenu list;
 for(int i=0;i<genreCount();i++){if(ownGenre(i))list.addSeparator();list.addItem(i+1,genreName(i)+"   ("+String(int(shelf(i).size()))+")",true,genre==i);}
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(genreX,genreY+drop,genreW,genreH),[self](int id){if(self!=nullptr&&id>0)self->showGenre(id-1);});
}
// The key of the first Part, in octaves. Projects made with older keys can also
// move on to the current ones here.
void scaleMenu(){
 PopupMenu list;for(int n=12;n<=96;n+=12)list.addItem(n,String(n)+(n==36?"   (default)":""),true,s.base==n);
 if(s.layout!=2){list.addSeparator();list.addItem(1,"Use the new keys: no user Parts");}
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(scaleX,itemY,scaleW,itemH),[self](int id){
  if(self==nullptr||id<=0)return;
  if(id==1)self->newKeys();else self->s.base=id;
  self->l.changed();self->repaint();
 });
}
// The tables under their headings, for A (0) or B (1).
void tableMenu(int k){
 const int g=s.guitar,at=layerAt+(k?WvB:WvA);PopupMenu list;String group;
 for(int t=0;t<tableCount;t++){
  if(group!=waveTables[t].group){group=waveTables[t].group;list.addSectionHeader(group);}
  list.addItem(t+1,waveTables[t].name,true,s.patches[g][at]==t);
 }
 Component::SafePointer<Panel> self(this);
 list.showMenuAsync(under(waveListX+k*waveListStep,waveListY+drop,waveListW,53),[self,g,at](int id){
  if(self==nullptr||id<=0)return;
  self->s.patches[g].value[at]=id-1;self->l.changed();self->repaint();
 });
}
void newKeys(){s.layout=2;if(s.part>=7){s.part=s.part%7;l.request=s.part.load();}}
void soundButton(int i){
 if(i==0)soundMenu();else if(i==1)keepMenu();else if(i==2)saveDefault();else if(i==3)l.preview=6;else {int g=s.guitar;s.patches[g].reset(g);s.picks[g].reset();}
}
void diagram(Graphics& g,int sel){
 Graphics::ScopedSaveState guard(g);g.reduceClipRegion(27,103,573,369);
 auto& m=instruments[sel];
 auto colour=Colour::fromHSV(float(std::fmod(.086+sel*.117,1.)),.70f,.68f,1.f);
 g.setGradientFill(ColourGradient(colour,126,110,Colour(0xff0b0e12),480,530,true));
 g.fillRect(27,103,573,369);
 g.addTransform(AffineTransform::rotation(-.30f,313,261));
 for(int i=0;i<18;++i){
  g.setColour((i%3==1?gold:dark).withAlpha(i%3==1?.58f:.89f));
  g.drawEllipse(-100.f+i*3,35.f+i*3,455.f-i*6,455.f-i*6,2.f);
 }
 g.setColour(Colour(0xff0a0d10));g.fillEllipse(-42,93,339,339);
 g.setGradientFill(ColourGradient(Colour(0xff544233),300,140,Colour(0xff1b1615),300,367,false));
 g.fillRect(222,143,500,237);
 for(int j=0;j<8;++j){
  int x=234+j*72;
  g.setColour(dark);g.fillRect(x,143,8,237);g.setColour(Colour(0xffbcb5a1));g.fillRect(x,143,4,237);
  if(j%2==0){g.setColour(whiteC.withAlpha(.62f));g.fillEllipse(float(x+34),255.f,13.f,13.f);}
 }
 for(int i=0;i<m.count();++i){
  float y=164.f+187.f*i/(m.count()-1);
  for(int j=0;j<m.wires(i);j++){
   float py=y+j*7;
   g.setColour(Colours::black.withAlpha(.62f));g.drawLine(-70,py+6,730,py+6,4.2f);
   g.setColour(i>=m.count()/2?gold:whiteC);g.drawLine(-70,py,730,py,1.9f+.57f*i);
   g.setColour(whiteC);g.drawLine(-70,py-1,730,py-1,1.f);
  }
 }
}
// The right end of a string row: Mute and the octave, both square.
static constexpr int muteX=1751,octaveX=1811,square=39;
static constexpr int waveListX=651,waveListStep=614,waveListW=586,waveListY=257,waveListH=209;
static constexpr const char* waveNames[]={"Gain dB","Morph","Morph fall","Octave","Amp attack","Amp decay","Amp sustain","Amp release",
 "Filter","Cutoff Hz","Filter reso.","Env amount","Flt attack","Flt decay","Flt sustain","Flt release"};
static_assert(std::size(waveNames)==wvCount-WvGain);
static String waveText(int i,int v){
 if(i==WvFilter)return v?caymanflt::names[v-1]:"Off";
 if(i==WvGain){const double d=layerGain(v);return v<=0?String("Off"):(d>.05?"+":"")+String(d,1);}
 if(i==WvCutoff){const double f=cutoffHz(v);return f<1000?String(int(f)):String(f/1000,1)+"k";}
 if(i==WvFall||i==WvAttack||i==WvDecay||i==WvRelease||i==WvFAttack||i==WvFDecay||i==WvFRelease){
  const double t=layerTime(i,v);return t<=0?String("Off"):t<1000?String(roundToInt(t))+"ms":String(t/1000,1)+"s";}
 return (v>0&&(i==WvOctave||i==WvAmount)?"+":"")+String(v)+(i==WvOctave?"":"%");
}
// One knob of the Synthesis and Effects pages. "f" runs from 0 to 1.
void drawKnob(Graphics& g,int x,int cy,float f,Colour lit,const String& value,const String& name,int size=18,int room=168){
 const float angle=-2.41f+f*4.82f;
 auto draw=[&](const String& t,int a,int b,int w,int h,Colour c,int font){
  g.setFont(Font(FontOptions(float(font),Font::bold)));g.setColour(c);g.drawFittedText(t,a,b,w,h,Justification::centred,1,.78f);
 };
 g.setColour(Colours::black.withAlpha(.59f));g.fillEllipse(float(x-44),float(cy-42),88,90);
 g.setGradientFill(ColourGradient(Colour(0xff81909b),float(x),float(cy-43),Colour(0xff262c33),float(x),float(cy+44),false));
 g.fillEllipse(float(x-41),float(cy-41),82,82);
 g.setColour(Colour(0xff0b141b));g.fillEllipse(float(x-38),float(cy-38),76,76);
 auto arc=[&](float to,Colour c){Path path;path.addCentredArc(float(x),float(cy),33.5f,33.5f,0,-2.41f,to,true);
  g.setColour(c);g.strokePath(path,PathStrokeType(4.3f,PathStrokeType::curved,PathStrokeType::rounded));};
 arc(2.41f,Colour(0xff38414a));arc(angle,lit);
 g.setColour(lit);g.fillEllipse(x+std::sin(angle)*33.5f-4,cy-std::cos(angle)*33.5f-4,8,8);
 draw(value,x-29,cy-15,58,30,lit,size);draw(name,x-room/2,cy+42,room,27,whiteC,18);
}
// The Effects page has one row per effect. The
// controls of a row count from its switch, 0. The knobs are the last ones.
struct FxRow{const char* title;uint32 tint;int first,knobs;const char* names[8];};
static constexpr FxRow effectRows[]={
 {"Reverb",0xffb8e8ff,RvMix,8,{"Mix","Decay","Pre-delay","Damping","Low cut Hz","High cut Hz","Modulation","Early / Late"}},
 {"Delay",0xff9de2ca,DlMix,8,{"Mix","Time","Feedback","Groove","Drive","Modulation","Low cut Hz","High cut Hz"}},
 {"Chorus",0xffcdbcff,ChMix,5,{"Mix","Rate Hz","Depth","Voices","Spread"}},
 {"Phaser",0xffffb79c,PhMix-PhOn,4,{"Mix","Rate Hz","Depth","Feedback"}},
 {"Wah",0xffffe08f,WaMix-WaOn,6,{"Mix","Sensitivity","Frequency Hz","Resonance","LFO rate Hz","LFO depth"}}};
static constexpr int fxRows=5,fxTop=104,fxPitch=128,fxH=121,fxX=950,fxStep=122;
static constexpr int fxOnX=800,fxOnW=76,fxPickX=660,fxPickStep=112,fxPickW=104;
static_assert(reverbCount==RvMix+8&&delayCount==DlMix+8&&PhOn==ChMix+5&&WaOn==PhMix+4&&modCount==WaMix+6);
// The cabinet has the panel below, with two rows of four knobs.
static constexpr int cabRow=fxRows,cabX=1030,cabStep=218,cabY=856,cabPitch=168,cabKeyX=470,cabKeyW=130,cabKeyStep=140;
static constexpr uint32 cabTint=0xffff9a8a;
static constexpr const char* cabNames[]={"Gain","Low dB","Mid dB","High dB","Punch","Gate","Double","Level dB"};
static_assert(cabCount==CbGain+8);
static constexpr int fxMod(int r,int i){return (r==2?int(ChOn):r==3?int(PhOn):int(WaOn))+i;}
std::atomic<int>& fxValue(int r,int i){return r==cabRow?s.cab.value[i]:r>1?s.mod.value[fxMod(r,i)]:r?s.delay.value[i]:s.reverb.value[i];}
static int fxMin(int r,int i){return r==cabRow?0:r>1?modMin(fxMod(r,i)):r?delayMin(i):0;}
static int fxMax(int r,int i){return r==cabRow?cabMax(i):r>1?modMax(fxMod(r,i)):r?delayMax(i):reverbMax(i);}
static int fxDefault(int r,int i){return r==cabRow?cabDefault(i):r>1?modDefault(fxMod(r,i)):r?delayDefault(i):reverbDefault(i);}
String fxText(int r,int i,int v){
 auto hz=[](float x){return x<1000?String(roundToInt(x)):String(x/1000,1)+"k";};
 if(r==cabRow){
  if(i!=CbLow&&i!=CbMid&&i!=CbHigh&&i!=CbLevel)return i==CbGate&&!v?String("Off"):String(v)+"%";
  const double d=cabDecibels(i,v);return (d>0?"+":"")+String(d,1);
 }
 if(r>1){
  const int m=fxMod(r,i);const float x=float(v);
  if(m==ChRate)return String(chorusRate(s.mod[ChType]!=0,x),2);
  if(m==PhRate||m==WaRate)return String(m==PhRate?phaserRate(x):wahRate(x),2);
  return m==WaFreq?hz(wahFreq(x)):String(v)+(m==ChVoices?"":"%");
 }
 if(r){
  if(i==DlTime)return delayTimes[v].name;
  if(i==DlLow||i==DlHigh)return hz(i==DlLow?delayLowCut(v):delayHighCut(v));
  return (i==DlGroove&&v>0?"+":"")+String(v)+"%";
 }
 const float x=reverbValue(i,v);
 if(i==RvDecay)return String(x,x<10?2:1)+" s";
 if(i==RvPre)return String(roundToInt(x))+" ms";
 return i==RvLow||i==RvHigh?hz(x):String(v)+"%";
}
// Reverb and chorus: control 1 is the choice of two types.
static constexpr bool fxTyped(int r){return r==0||r==2;}
// Heavy has four loudspeakers, Bright has two.
void drawCabinet(Graphics& g,int type,Colour lit,bool on){
 const float w=352,h=type?196.f:340.f,x=72,y=953-h/2;
 g.setColour(Colours::black.withAlpha(.45f));g.fillRoundedRectangle(x-3,y+2,w+6,h+6,16);
 g.setGradientFill(ColourGradient(Colour(0xff3d434a),x,y,Colour(0xff15181b),x,y+h,false));g.fillRoundedRectangle(x,y,w,h,14);
 g.setColour(lit.withMultipliedAlpha(on?.9f:.5f));g.drawRoundedRectangle(x+11,y+11,w-22,h-22,8,1.6f);
 g.setColour(Colour(0xff0a0d10));g.fillRoundedRectangle(x+15,y+15,w-30,h-30,6);
 for(int i=0;i<(type?2:4);i++){
  const float r=70,cx=x+w/2+(i%2?78.f:-78.f),cy=type?953.f:953.f+(i/2?74.f:-74.f);
  auto disc=[&](float size,Colour top,Colour bottom){g.setGradientFill(ColourGradient(top,cx,cy-size,bottom,cx,cy+size,false));g.fillEllipse(cx-size,cy-size,2*size,2*size);};
  disc(r,Colour(0xff59626b),Colour(0xff20252a));disc(r-6,Colour(0xff0d1013),Colour(0xff1d2226));disc(r-13,Colour(0xff14181b),Colour(0xff363d44));
  g.setColour(Colours::black.withAlpha(.35f));for(float ring:{46.f,36.f})g.drawEllipse(cx-ring,cy-ring,2*ring,2*ring,1.4f);
  disc(21,Colour(0xff5a636c),Colour(0xff171b1f));
  if(on){g.setColour(lit.withAlpha(.55f));g.drawEllipse(cx-r+6,cy-r+6,2*r-12,2*r-12,1.6f);}
 }
 // The cloth in front.
 g.setColour(whiteC.withAlpha(.035f));for(float a=x+19;a<x+w-16;a+=6)g.fillRect(a,y+16,1.f,h-32);for(float b=y+19;b<y+h-16;b+=6)g.fillRect(x+16,b,w-32,1.f);
}
#include "PickDesign.inc"
void drawEffects(Graphics& g){
 auto draw=[&](const String& t,int x,int y,int w,int h,Colour c,int size,int align=Justification::centred){
  g.setFont(Font(FontOptions(float(size),Font::bold)));g.setColour(c);g.drawFittedText(t,x,y,w,h,align,1,.78f);
 };
 auto panel=[&](int x,int y,int w,int h,Colour top,Colour bottom,float r=9.f){
  g.setGradientFill(ColourGradient(top,float(x),float(y),bottom,float(x),float(y+h),false));
  g.fillRoundedRectangle(float(x),float(y),float(w),float(h),r);
  g.setColour(whiteC.withAlpha(.14f));g.drawRoundedRectangle(float(x),float(y),float(w),float(h),r,1.f);
 };
 auto key=[&](const String& t,int x,int y,int w,int h,bool on){
  panel(x,y,w,h,on?Colour(0xffffdfa9):Colour(0xff424951),on?Colour(0xffc18c49):Colour(0xff202327),5);draw(t,x,y,w,h,on?dark:whiteC,18);
 };
 const Colour top(0xff33383e),bottom(0xff171b1f);
 g.setColour(Colour(0xff151719));g.fillRect(620,100,1277,645);g.fillRect(22,751,1876,405);
 for(int r=0;r<fxRows;r++){
  const auto& row=effectRows[r];const int y=fxTop+r*fxPitch;const bool on=fxValue(r,0)!=0;
  const Colour lit=on?Colour(row.tint):Colour(0xff99abb6).withAlpha(.55f);
  panel(624,y,1266,fxH,top,bottom);
  g.setColour(lit);g.fillRoundedRectangle(637.f,float(y+17),4.f,87.f,2.f);
  draw(row.title,660,y+14,136,40,whiteC,30,Justification::centredLeft);
  key(on?"On":"Off",fxOnX,y+16,fxOnW,38,on);
  // The reverb and the chorus show both of their types. The delay has more, so
  // its buttons step through the character and the way the echoes are spread.
  if(r==1){key(delayStyles[s.delay[DlStyle]],fxPickX,y+66,fxPickW,38,false);key(delayModes[s.delay[DlMode]],fxPickX+fxPickStep,y+66,fxPickW,38,false);}
  else if(fxTyped(r))for(int i=0;i<2;i++)key(r?chorusTypes[i]:reverbTypes[i],fxPickX+i*fxPickStep,y+66,fxPickW,38,fxValue(r,1)==i);
  for(int j=0;j<row.knobs;j++){
   const int i=row.first+j,v=fxValue(r,i),low=fxMin(r,i);
   drawKnob(g,fxX+j*fxStep,y+48,float(v-low)/float(fxMax(r,i)-low),
    // The classic chorus has no voices to count or to spread.
    r==2&&!s.mod[ChType]&&fxMod(r,i)>=ChVoices?lit.withMultipliedAlpha(.35f):lit,fxText(r,i,v),row.names[j],17,118);
  }
 }
 panel(27,756,1863,394,Colour(0xff222c33),Colour(0xff0b131b));
 {
  const bool on=s.cab[CbOn]!=0;const Colour lit=on?Colour(cabTint):Colour(0xff99abb6).withAlpha(.55f);
  drawCabinet(g,s.cab[CbType],lit,on);
  draw("Cabinet",cabKeyX,824,150,44,whiteC,30,Justification::centredLeft);key(on?"On":"Off",cabKeyX+cabKeyStep+cabKeyW-fxOnW,828,fxOnW,38,on);
  for(int i=0;i<2;i++)key(cabTypes[i],cabKeyX+i*cabKeyStep,894,cabKeyW,38,s.cab[CbType]==i);
  key("Power chords",cabKeyX,948,cabKeyStep+cabKeyW,38,s.cab[CbPower]!=0);
  draw("Replaces the amp of the",cabKeyX,1000,270,26,Colour(0xff99abb6),17,Justification::centredLeft);
  draw("electric guitars while it is on",cabKeyX,1026,270,26,Colour(0xff99abb6),17,Justification::centredLeft);
  g.setColour(whiteC.withAlpha(.10f));g.fillRect(810,790,1,326);
  for(int j=0;j<8;j++){const int i=CbGain+j,v=s.cab[i];drawKnob(g,cabX+j%4*cabStep,cabY+j/4*cabPitch,v*.01f,lit,fxText(cabRow,i,v),cabNames[j],17,190);}
 }
 g.setFont(Font(FontOptions(17.f,Font::plain)));g.setColour(blue);
 g.drawFittedText("Drag vertically to adjust     /     Shift for fine control     /     Double-click to reset",38,1159,1540,32,Justification::centredLeft,1,.78f);
 draw("STRUM LAB   " JucePlugin_VersionString,1590,1159,275,32,gold,17,Justification::centredRight);
}
void cabinetDown(int x,int y,int clicks){
 auto& v=s.cab.value;const int width=cabKeyStep+cabKeyW;
 if(x>=cabKeyX&&x<cabKeyX+width){
  if(y>=828&&y<866&&x>=cabKeyX+width-fxOnW)v[CbOn]=1-v[CbOn].load();
  else if(y>=894&&y<932&&(x-cabKeyX)%cabKeyStep<cabKeyW)v[CbType]=(x-cabKeyX)/cabKeyStep;
  else if(y>=948&&y<986)v[CbPower]=1-v[CbPower].load();
  return;
 }
 const int left=cabX-cabStep/2,top=cabY-42;
 if(x<left||x>=left+4*cabStep||y<top||y>=top+2*cabPitch||(y-top)%cabPitch>=111)return;
 const int i=CbGain+(x-left)/cabStep+(y-top)/cabPitch*4;
 if(clicks>=2)v[i]=cabDefault(i);else{fxRow=cabRow;fx=i;initial=v[i];}
}
void effectsDown(int x,int y,int clicks){
 if(y>=756&&y<1150){cabinetDown(x,y,clicks);return;}
 if(y<fxTop||y>=fxTop+fxRows*fxPitch)return;
 const int r=(y-fxTop)/fxPitch;y-=fxTop+r*fxPitch;if(y>=fxH)return;
 if(x>=fxOnX&&x<fxOnX+fxOnW&&y>=16&&y<54)fxValue(r,0)=1-fxValue(r,0).load();
 else if(y>=66&&y<104&&x>=fxPickX&&x<fxPickX+2*fxPickStep&&(x-fxPickX)%fxPickStep<fxPickW){
  const int n=(x-fxPickX)/fxPickStep;
  if(r==1){const int i=n?DlMode:DlStyle;fxValue(r,i)=(s.delay[i]+1)%(delayMax(i)+1);}
  else if(fxTyped(r))fxValue(r,1)=n;
 }else if(x>=fxX-fxStep/2&&x<fxX-fxStep/2+effectRows[r].knobs*fxStep){
  const int i=effectRows[r].first+(x-fxX+fxStep/2)/fxStep;
  if(clicks>=2)fxValue(r,i)=fxDefault(r,i);
  else{fxRow=r;fx=i;initial=fxValue(r,i);}
 }
}
// Note values and voices are few, so each takes a longer way.
void dragEffect(const MouseEvent& e){
 const int d=e.getDistanceFromDragStartY();
 fxValue(fxRow,fx)=jlimit(fxMin(fxRow,fx),fxMax(fxRow,fx),initial-d/(fxMax(fxRow,fx)-fxMin(fxRow,fx)<=10?14:e.mods.isShiftDown()?6:2));
}
#include "SynthPages.inc"
