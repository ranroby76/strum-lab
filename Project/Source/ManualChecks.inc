{// The manual: every chapter has text, and the window opens beside the plugin and stays one.
 const auto titles=ManualPage::titles();CHECK(titles.size()==12);
 String all;for(int i=0;i<titles.size();i++){const auto t=ManualPage::chapter(i);CHECK(t.length()>400&&t.trimStart().startsWith("# ")&&!t.contains("@"));all<<t;}
 for(auto c:all)CHECK(c=='\n'||(c>=32&&c<127));
 // It knows what the plugin shows.
 for(auto* x:role)CHECK(all.contains(x));for(auto* x:parts)CHECK(all.contains(x));for(auto* x:handNames)CHECK(all.contains(x));for(auto* x:gestures)CHECK(all.contains(x));
 for(auto* x:delayStyles)CHECK(all.contains(x));for(auto* x:delayModes)CHECK(all.contains(x));for(auto* x:reverbTypes)CHECK(all.contains(x));for(auto* x:cabTypes)CHECK(all.contains(x));
 CHECK(all.contains(String(modelCount)+" instruments")&&all.contains(String(roundToInt(Registration::demoRests))+" seconds after every "+String(roundToInt(Registration::demoPlays))+" seconds")&&all.contains(String(Registration::mostTries)+" wrong serials"));
 auto page=std::make_unique<ManualPage>();
 for(int size:{560,880,1500}){page->setSize(size,720);for(int i=0;i<titles.size();i++){
  const auto b=page->tab(i).getBounds();CHECK(page->getLocalBounds().contains(b)&&page->tab(i).getButtonText()==titles[i]);for(int j=0;j<i;j++)CHECK(!b.intersects(page->tab(j).getBounds()));}}
 page->setSize(880,720);
 for(int i=0;i<titles.size();i++){page->show(i);CHECK(page->current()==i&&page->shown().length()>400&&!page->shown().contains("# "));
  if(argc>1){Image im=page->createComponentSnapshot(page->getLocalBounds());FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("outputs/Manual_"+String(i+1).paddedLeft('0',2)+".png"));out.setPosition(0);out.truncate();CHECK(PNGImageFormat().writeImageToStream(im,out));}}
 auto windows=[]{std::vector<ManualWindow*> w;for(int i=0;i<TopLevelWindow::getNumTopLevelWindows();i++)if(auto* m=dynamic_cast<ManualWindow*>(TopLevelWindow::getTopLevelWindow(i)))w.push_back(m);return w;};
 l.view=Live::playPage;CHECK(windows().empty());gesture(1159,48);CHECK(windows().size()==1&&l.view==Live::playPage&&windows()[0]->isVisible()&&windows()[0]->getName().contains(JucePlugin_VersionString));
 windows()[0]->page().show(3);gesture(1159,48);CHECK(windows().size()==1&&windows()[0]->page().current()==3);
 // The cross does the same through the message loop, so that a click never deletes the window it is in.
 auto close=[&]{auto last=windows()[0]->closed;last();};close();CHECK(windows().empty());gesture(1159,48);CHECK(windows().size()==1&&windows()[0]->page().current()==0);
 // It goes with the window of the plugin.
 {auto other=std::make_unique<Live>();{std::unique_ptr<AudioProcessorEditor> second(other->createEditorIfNeeded());const Point<float> at(1159.f*second->getWidth()/wide,48.f*second->getHeight()/high);const auto now=Time::getCurrentTime();
  second->mouseDown(MouseEvent(Desktop::getInstance().getMainMouseSource(),at,ModifierKeys::leftButtonModifier,1,0,0,0,0,second.get(),second.get(),now,at,now,1,false));CHECK(windows().size()==2&&other->view==Live::playPage);}
  CHECK(windows().size()==1);close();CHECK(windows().empty());}
 std::cout<<"Manual passed"<<std::endl;
}
