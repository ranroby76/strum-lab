// Sequence.exe presets <folder> [<folder> ...]
// The preset files of the styles, their guitars and the instruments. They are written by
// presets.cjs, so this is where they have to agree with the program, value by value.
{
 CHECK(argc>2);const auto& lib=library();CHECK(lib.size()==Library::capacity);
 for(int id=0;id<lib.size();id++)CHECK(!lib[id].filed);
 auto want=std::make_unique<Pattern>(),got=std::make_unique<Pattern>();std::vector<bool> seen(static_cast<size_t>(Library::capacity));int sounds=0,own=0,unknown=0;
 const File scratch=Defaults::elsewhere.getChildFile("presets");
 // The rhythms that ship as the user saved them, by name. presets.cjs writes the list, for computers without the folder of the user.
 StringArray saved;if(const auto path=SystemStats::getEnvironmentVariable("FANAN_SAVED",{});path.isNotEmpty()){CHECK(File(path).existsAsFile());File(path).readLines(saved);saved.removeEmptyStrings();}
 for(int n=2;n<argc;n++){
  const File root{String(argv[n])};auto filed=std::make_unique<Library>(lib);Presets::read(*filed,root);int here=0;
  for(int id=0;id<filed->size();id++){
   const auto& e=(*filed)[id];if(!e.filed)continue;
   ++here;CHECK(!seen[size_t(id)]);seen[size_t(id)]=true;
   // The styles that are not in the program can only be compared where their bank is.
   if(!lib.has(id)){++unknown;continue;}
   // Where the program would look for it.
   Presets::elsewhere=root;const File rhythm=Presets::style(id),guitar=Presets::guitar(id);CHECK(rhythm.existsAsFile()&&guitar.existsAsFile()&&StyleFile::partner(rhythm)==guitar);
   // A style the user saved over ships as saved, so there is nothing to compare it with.
   if(const File mine=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Fanan/Strum Live/Styles").getChildFile(Presets::place(id)+".fstyle");mine.existsAsFile()&&mine.hasIdenticalContentTo(rhythm)){std::cout<<"A rhythm as saved: "<<e.name<<std::endl;continue;}
   if(saved.contains(e.name)){MemoryBlock data;Settings::Own o;Meter m;CHECK(rhythm.loadFileAsData(data)&&StyleFile::read(data,o,m)&&o.number==id&&o.name==lib[id].name);std::cout<<"A rhythm as saved: "<<e.name<<std::endl;continue;}
   CHECK(e.name==lib[id].name&&e.time==lib[id].time&&e.meter==lib[id].meter&&e.bpm==lib[id].bpm&&e.swing==lib[id].swing&&e.sixteenths==lib[id].sixteenths&&!e.missing);
   for(int p=0;p<7;p++)for(int f=0;f<2;f++){
    want->restore(id,p,f!=0);got->lay(e.sheets[p][f]);if(!want->sameHits(*got)){std::cerr<<e.name<<", "<<parts[p]<<(f?" fill":"")<<std::endl;CHECK(false);}
   }
   // The guitar is the one the program makes from the same default sounds, unless the
   // user saved another one for the style.
   MemoryBlock file;SoundFile::Content c;CHECK(guitar.loadFileAsData(file)&&SoundFile::check(file,c)&&c.whole&&StyleSound::original(id)==file);
   if(!scratch.isDirectory())CHECK(File(String(argv[2])).getChildFile("Default sounds").copyDirectoryTo(scratch.getChildFile("Default sounds")));
   Presets::elsewhere=scratch;
   if(StyleSound::original(id)==file)++sounds;else{++own;std::cout<<"A guitar of its own: "<<e.name<<std::endl;}
   // Loaded by hand it is a style like any other, without a number.
   MemoryBlock data;Settings::Own o;Meter m;CHECK(rhythm.loadFileAsData(data)&&StyleFile::read(data,o,m)&&o.number==id);
   const auto plain=StyleFile::rename(data,o,"Another");CHECK(StyleFile::read(plain,o,m)&&o.number<0&&o.name=="Another");
   for(size_t cut:{size_t(0),size_t(5),size_t(20),data.getSize()/2,data.getSize()-1})CHECK(!StyleFile::read(MemoryBlock(data.getData(),cut),o,m));
  }
  // Nothing that no style uses.
  CHECK(root.getChildFile("Styles").findChildFiles(File::findFiles,true,"*").size()==here&&root.getChildFile("Style sounds").findChildFiles(File::findFiles,true,"*").size()==here);
  std::cout<<root.getFileName()<<": "<<here<<" styles with their guitars"<<std::endl;
 }
 // Every instrument has its sound, all in the first folder.
 Presets::elsewhere=File(String(argv[2]));
 for(int g=0;g<modelCount;g++){MemoryBlock data;SoundFile::Content c;CHECK(Presets::sound(g).loadFileAsData(data)&&SoundFile::check(data,c)&&c.guitar==g&&!c.whole);}
 CHECK(File(String(argv[2])).getChildFile("Default sounds").findChildFiles(File::findFiles,true,"*").size()==modelCount);
 {// A new instance has them, but a sound saved by the user goes first.
  auto a=std::make_unique<Live>();MemoryBlock data;SoundFile::Content c;
  for(int g=0;g<modelCount;g++){data.reset();CHECK(Presets::sound(g).loadFileAsData(data)&&SoundFile::check(data,c));for(int i=0;i<allControls;i++)CHECK(a->s.patches[g][i]==c.values[i]);}
  CHECK(a->s.guitar==1);const int before=a->s.patches[4][Drive];a->s.patches[4].value[Drive]=before+7;CHECK(Defaults::save(a->s,4));
  auto b=std::make_unique<Live>();CHECK(b->s.patches[4][Drive]==before+7&&b->s.guitar==4);
  // The guitars of the styles do not follow it. A guitar saved for one of them goes first.
  const int style=6;CHECK(styleGuitar(style).guitar==4);StyleSound::choose(b->s,style);CHECK(SoundFile::whole(b->s)==StyleSound::original(style)&&b->s.patches[4][Drive]==before);b->s.knob[KnWidth]=11;const auto mine=SoundFile::whole(b->s);CHECK(StyleSound::keep(b->s)&&StyleSound::stored(b->s,style)==mine&&StyleSound::original(style)!=mine);
  CHECK(StyleSound::file(b->s,style).deleteFile()&&Defaults::sound(4).deleteFile()&&Defaults::first().deleteFile());
 }
 {// Without the program's own copy the numbers stay, also where a file is missing.
  std::vector<Library::Entry> some(static_cast<size_t>(Library::capacity));auto few=std::make_unique<Library>(lib);few->entries.resize(size_t(few->bundled));few->extend();
  some[70].filed=true;some[70].name="Alone";some[70].meter="4/4";few->adopt(some);
  CHECK(few->size()==Library::capacity&&(*few)[70].name=="Alone"&&!(*few)[70].missing&&(*few)[71].missing);
  int listed=0;for(const auto& g:few->genres)for(int id:g.styles){CHECK(!(*few)[id].missing);++listed;}CHECK(listed==few->bundled+1+int(std::size(moreStyles)));
 }
 int all=0;for(bool x:seen)all+=x;std::cout<<all-unknown<<" styles as in the program, "<<unknown<<" not in it, "<<sounds<<" guitars as in StyleSounds.h, "<<own<<" saved by hand, "<<modelCount<<" instruments"<<std::endl;
 return 0;
}
