 // The checks run registered, with a licence file in a folder of their own, so that no demo pause
 // gets into them. The serial is worked out for this computer. Never print it.
 struct Licensed{~Licensed(){Registration::elsewhere.deleteRecursively();}} licensed;
 Registration::elsewhere=File::getSpecialLocation(File::tempDirectory).getChildFile("StrumLabLicence"+String(Time::getHighResolutionTicks())+"_"+String::toHexString(Random::getSystemRandom().nextInt()));
 int64_t rightSerial=0;
 {Licence::Rule rule;CHECK(Registration::load(rule)&&rule.evaluate(Registration::computerId().getIntValue(),rightSerial));
  CHECK(!Registration::get().registered());CHECK(Registration::file().create().wasOk()&&Registration::file().replaceWithText(String(rightSerial/10)));Registration::get().check();CHECK(Registration::get().registered());}
