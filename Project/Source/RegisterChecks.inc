{// The registration of the pack.
 auto& reg=Registration::get();const String whole(rightSerial/10),exact1=whole+"."+String(rightSerial%10);
 auto unregister=[&]{Registration::file().deleteFile();reg.check();};auto again=[&]{Registration::file().replaceWithText(whole);reg.check();};
 CHECK(Registration::file().getFileName()=="license.key"&&reg.registered());
 {// The place all plugins of the pack share.
  const File own=std::exchange(Registration::elsewhere,File());const File shared=Registration::file();Registration::elsewhere=own;
  CHECK(shared==File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Playlisted").getChildFile("license.key"));}
 unregister();CHECK(!reg.registered());
 for(auto& wrong:{String(),String("0"),String("abc"),String(rightSerial/10+1),String(rightSerial/10-1),whole+"0","-"+whole,whole+"."+String((rightSerial%10+1)%10),whole+".00"}){CHECK(reg.enter(wrong)==Registration::refused);CHECK(!reg.registered()&&!Registration::file().existsAsFile());}
 for(auto& right:{whole,exact1,exact1.replaceCharacter('.',','),"  "+whole+"\r\n",String::charToString(0x200b)+whole+String::charToString(0xa0)}){
  CHECK(reg.enter(right)==Registration::accepted&&reg.registered()&&Registration::file().existsAsFile());
  // The file is read again, as by the next plugin.
  reg.check();CHECK(reg.registered());unregister();CHECK(!reg.registered());}
 {// Fifteen wrong serials lock it for a day.
  using R=Registration;const String other=rightSerial/10==11111?"22222":"11111";const auto kept=R::triesFile();
  CHECK(R::mostTries==15&&R::lockTime==86400000&&kept.getParentDirectory()==R::file().getParentDirectory());
  auto wrong=[&](int n){for(int i=0;i<n;i++)if(reg.enter(other)!=R::refused)return false;return true;};
  // Nothing typed is no try, and a right serial or a licence file starts the count again.
  CHECK(reg.triesLeft()==15&&!kept.existsAsFile()&&reg.enter("  ")==R::refused&&reg.triesLeft()==15);
  CHECK(wrong(14)&&reg.triesLeft()==1&&reg.lockedFor()==0&&kept.existsAsFile()&&reg.enter(whole)==R::accepted&&reg.triesLeft()==15&&!kept.existsAsFile());unregister();
  CHECK(wrong(3)&&reg.triesLeft()==12);again();CHECK(reg.triesLeft()==15&&!kept.existsAsFile());unregister();
  // A day without a wrong one as well.
  CHECK(wrong(14));R::clockShift+=R::lockTime;reg.check();CHECK(reg.triesLeft()==15);CHECK(wrong(14)&&reg.enter(other)==R::suspended);
  // Locked: the right one isn't taken either, and trying doesn't make it longer.
  CHECK(reg.lockedFor()>R::lockTime-60000&&reg.lockedFor()<=R::lockTime);R::clockShift+=R::lockTime/2;
  CHECK(reg.enter(whole)==R::suspended&&reg.enter(other)==R::suspended&&!reg.registered()&&!R::file().existsAsFile()&&reg.lockedFor()<=R::lockTime/2);
  // Without its file this host still knows. A licence file from another plugin of the pack counts.
  const String text=kept.loadFileAsString();kept.deleteFile();reg.check();CHECK(reg.lockedFor()>0);again();CHECK(reg.registered()&&reg.lockedFor()==0);unregister();
  // The next host reads it from the file, and after the day it is open again.
  CHECK(kept.replaceWithText(text));reg.check();CHECK(reg.lockedFor()>R::lockTime/2-60000&&reg.enter(whole)==R::suspended);
  R::clockShift+=R::lockTime/2;reg.check();CHECK(reg.lockedFor()==0&&reg.triesLeft()==15&&wrong(1)&&reg.enter(whole)==R::accepted);unregister();
  // A clock that was set back never makes it longer than a day.
  CHECK(wrong(14)&&reg.enter(other)==R::suspended);R::clockShift-=10*R::lockTime;reg.check();CHECK(reg.lockedFor()>R::lockTime-60000&&reg.lockedFor()<=R::lockTime);
  R::clockShift+=R::lockTime;reg.check();CHECK(reg.lockedFor()==0);
  // A damaged file locks nobody out.
  for(auto& bad:{String("x"),String("15"),String("-3 99"),String("15 x"),String::repeatedString("9",80)}){again();unregister();CHECK(kept.replaceWithText(bad));reg.check();CHECK(reg.lockedFor()==0&&reg.triesLeft()==15);}
  R::clockShift=0;again();unregister();CHECK(!kept.existsAsFile());
 }
 // A file with another computer's serial, a damaged and a long one do nothing.
 for(auto& text:{String(rightSerial/10+60),String("x")+whole,String::repeatedString(" ",300)+whole}){Registration::file().replaceWithText(text);reg.check();CHECK(!reg.registered());}
 {// Where no file can be written the serial counts for this session.
  const File own=Registration::elsewhere,block=own.getSiblingFile(own.getFileName()+"_file");CHECK(block.replaceWithText("x"));Registration::elsewhere=block;
  CHECK(reg.enter(whole)==Registration::notSaved&&reg.registered());reg.check();CHECK(reg.registered());
  Registration::elsewhere=own;block.deleteFile();CHECK(reg.enter(whole)==Registration::accepted);unregister();CHECK(!reg.registered());}

 // The window. The clipboard belongs to the user, so Copy and Paste are not pressed here.
 ui->setSize(1508,1080);l.view=Live::synthPage;RegisterWindow* win=nullptr;for(auto* c:ui->getChildren())if(auto* w=dynamic_cast<RegisterWindow*>(c))win=w;CHECK(win&&!win->isVisible());
 auto tap=[&](int x,int y){const Point<float> at(x*win->getWidth()/wide,y*win->getHeight()/high);const auto now=Time::getCurrentTime();
  win->mouseDown(MouseEvent(Desktop::getInstance().getMainMouseSource(),at,ModifierKeys::leftButtonModifier,1,0,0,0,0,win,win,now,at,now,1,false));};
 auto picture=[&](const char* name){if(argc>1){Image im=ui->createComponentSnapshot(ui->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/"+String(name)));out.setPosition(0);out.truncate();if(!PNGImageFormat().writeImageToStream(im,out))return false;}return true;};
 using W=RegisterWindow;auto send=[&]{tap(W::fieldX+W::sendW/2,W::sendY+30);};
 gesture(1295,48);CHECK(win->isVisible()&&l.view==Live::synthPage&&win->getBounds()==ui->getLocalBounds()&&win->serial.isVisible()&&win->serial.isEmpty());CHECK(picture("Register.png"));
 send();CHECK(win->note.isNotEmpty()&&!reg.registered());
 win->serial.setText(String(rightSerial/10+1));send();CHECK(win->isVisible()&&win->note.isNotEmpty()&&!reg.registered()&&win->serial.isVisible());
 // The picture shows a number that has nothing to do with the right one.
 win->serial.setText(rightSerial/10==11111?"22222":"11111");send();CHECK(!reg.registered());CHECK(picture("Register_wrong.png"));
 CHECK(reg.triesLeft()==13&&win->note.contains("13"));
 {// A held Return key counts once, and the fifteenth wrong serial locks the window.
  const String third=rightSerial/10==33333?"44444":"33333";win->serial.setText(third);for(int i=0;i<20;i++)win->serial.onReturnKey();CHECK(reg.triesLeft()==12);
  for(int i=0;i<12;i++){CHECK(!win->locked&&win->serial.isVisible());win->serial.setText(third);send();}
  CHECK(win->locked&&!win->serial.isVisible()&&win->serial.isEmpty()&&reg.lockedFor()>0);CHECK(picture("Register_locked.png"));
  win->serial.setText(whole);send();CHECK(win->locked&&!reg.registered());tap(W::closeX+W::closeS/2,W::closeY+W::closeS/2);gesture(1295,48);CHECK(win->isVisible()&&win->locked);
  // It opens by itself when the day is over.
  Registration::clockShift=Registration::lockTime;win->refresh();CHECK(!win->locked&&win->serial.isVisible()&&win->serial.isEmpty()&&win->note.isEmpty());
  Registration::clockShift=0;again();unregister();win->refresh();CHECK(!win->locked&&win->serial.isVisible());}
 tap(W::closeX+W::closeS/2,W::closeY+W::closeS/2);CHECK(!win->isVisible());
 gesture(1295,48);CHECK(win->isVisible()&&win->note.isEmpty()&&win->serial.isEmpty());
 tap(W::boxX+20,W::boxY+20);CHECK(win->isVisible());tap(300,700);CHECK(!win->isVisible());
 // Its place follows the size of the window, and so does the field.
 gesture(1295,48);for(int w:{670,1340,1508}){ui->setSize(w,roundToInt(w*high/wide));const auto f=win->serial.getBounds();CHECK(win->getBounds()==ui->getLocalBounds()&&std::abs(f.getX()-W::fieldX*w/wide)<=1&&std::abs(f.getWidth()-W::fieldW*w/wide)<=2);}
 win->serial.setText(exact1);send();CHECK(reg.registered()&&win->isVisible()&&!win->serial.isVisible());CHECK(picture("Registered.png"));
 tap(W::boxX+W::boxW/2,W::boxY+W::shortH+40);CHECK(!win->isVisible());
 {// A serial entered in another plugin of the pack: seen within two seconds, also in an open window.
  unregister();gesture(1295,48);CHECK(win->serial.isVisible());Registration::file().replaceWithText(whole);
  for(int i=0;i<50;i++)dynamic_cast<Timer*>(ui.get())->timerCallback();CHECK(reg.registered()&&!win->serial.isVisible());win->close();}
 l.view=Live::playPage;

 {// The demo: the same music as registered, silent for three seconds after every fifteen that sounded.
  constexpr int rate=48000,size=480,seconds=46;
  struct Take{std::vector<float> x;int rests=0;};
  auto play=[&](bool licensedRun,int registerAt){
   if(licensedRun)again();else unregister();auto a=std::make_unique<Live>();a->s.sync=0;a->s.latch=1;a->s.layout=2;StyleSound::choose(a->s,0);a->prepareToPlay(rate,size);
   Take t;MidiBuffer m;for(int n:{48,52,55})m.addEvent(MidiMessage::noteOn(1,n,uint8(100)),0);bool was=false;
   for(int i=0;i<seconds*rate/size;i++){if(i*size==registerAt)again();AudioBuffer<float> b(2,size);a->processBlock(b,m);m.clear();t.x.insert(t.x.end(),b.getReadPointer(0),b.getReadPointer(0)+size);if(a->resting&&!was)t.rests++;was=a->resting;}
   return t;};
  const auto full=play(true,-1),trial=play(false,-1);CHECK(full.rests==0&&trial.rests==2);
  auto next=[&](size_t from,bool same,const std::vector<float>& y){while(from<y.size()&&(y[from]==full.x[from])!=same)from++;return from;};
  const size_t start=next(0,false,trial.x);const int fade=int(.03*rate)+2,rest=3*rate;
  std::cout<<"Demo pause after "<<start/double(rate)<<" seconds"<<std::endl;CHECK(start>=size_t(15*rate-1)&&start<size_t(18*rate));
  float most=0;for(size_t i=start+size_t(fade);i<start+size_t(rest-fade);i++)most=std::max(most,std::abs(trial.x[i]));CHECK(most==0);
  // Nothing clicks at the edges, and afterwards it is the same music again, up to the next pause.
  for(size_t i=start+size_t(rest+fade);i<start+size_t(rest+14*rate);i++)CHECK(trial.x[i]==full.x[i]);
  float heard=0;for(size_t i=start+size_t(rest+fade);i<start+size_t(rest+rate);i++)heard=std::max(heard,std::abs(trial.x[i]));CHECK(heard>.001f);
  // Registered in the middle of a pause: the sound comes back at once and stays.
  const int moment=int((start+size_t(rate))/size)*size;const auto freed=play(false,moment);CHECK(freed.rests==1);
  for(size_t i=size_t(moment+fade);i<freed.x.size();i++)CHECK(freed.x[i]==full.x[i]);
 }
 {// Silence does not use up the time.
  unregister();auto a=std::make_unique<Live>();a->prepareToPlay(48000,480);MidiBuffer m;for(int i=0;i<3000;i++){AudioBuffer<float> b(2,480);a->processBlock(b,m);CHECK(!a->resting);}}
 again();CHECK(reg.registered());std::cout<<"Registration passed"<<std::endl;
}
