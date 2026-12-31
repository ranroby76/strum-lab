#include "Registration.h"
#include <BinaryData.h>
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#elif JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
 #include <IOKit/IOKitLib.h>
 #include <unistd.h>
 #include <uuid/uuid.h>
#elif JUCE_LINUX
 #include <fstream>
 #include <string>
#endif
namespace live {
Registration& Registration::get(){static Registration one;return one;}
juce::File Registration::file(){
 return (elsewhere!=juce::File()?elsewhere:juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Playlisted")).getChildFile("license.key");
}
void Registration::check(){
 const juce::ScopedLock hold(lock);if(unsaved)return;
 // It is written only after a serial was accepted, so it is small.
 const auto f=file();on=f.existsAsFile()&&f.getSize()<=256&&fits(tidy(f.loadFileAsString()));
 if(on)forgetTries();else readTries();
}
Registration::Result Registration::enter(const juce::String& text){
 const juce::ScopedLock hold(lock);const auto serial=tidy(text);readTries();if(lockedFor()>0)return suspended;
 if(!fits(serial)){
  // Nothing typed, or a computer without an ID, is no guess.
  if(serial.isEmpty()||number()<=0)return refused;
  tries++;lastTry=now();saveTries();return tries>=mostTries?suspended:refused;
 }
 const auto f=file();f.getParentDirectory().createDirectory();
 unsaved=!f.replaceWithText(serial);on=true;forgetTries();return unsaved?notSaved:accepted;
}
juce::int64 Registration::now(){return juce::Time::currentTimeMillis()+clockShift;}
juce::File Registration::triesFile(){return file().getSiblingFile("tries.txt");}
int Registration::triesLeft()const{const juce::ScopedLock hold(lock);return std::max(0,mostTries-tries);}
juce::int64 Registration::lockedFor()const{const juce::ScopedLock hold(lock);return tries<mostTries?0:juce::jlimit(juce::int64(0),lockTime,lastTry+lockTime-now());}
// The file holds the number of wrong serials and the time of the last one. Of the file and what this
// host knows the later counts, so it also works where nothing can be written.
void Registration::readTries(){
 const auto f=triesFile();
 if(f.existsAsFile()&&f.getSize()<=64){
  const auto parts=juce::StringArray::fromTokens(f.loadFileAsString().trim()," ","");
  if(parts.size()==2){const int n=parts[0].getIntValue();const auto when=parts[1].getLargeIntValue();if(n>0&&when>lastTry){tries=std::min(n,mostTries);lastTry=when;}}
 }
 const auto t=now();
 // The clock was set back: never wait longer than a day from now.
 if(lastTry>t){lastTry=t;saveTries();}
 if(t-lastTry>=lockTime){tries=0;lastTry=0;}
}
void Registration::saveTries(){const auto f=triesFile();f.getParentDirectory().createDirectory();f.replaceWithText(juce::String(tries)+" "+juce::String(lastTry));}
void Registration::forgetTries(){tries=0;lastTry=0;const auto f=triesFile();if(f.existsAsFile())f.deleteFile();}
bool Registration::load(Licence::Rule& r){return r.load(reinterpret_cast<const uint8_t*>(BinaryData::ir_wav),size_t(BinaryData::ir_wavSize));}
bool Registration::fits(const juce::String& serial){
 if(serial.isEmpty()||!serial.containsOnly("0123456789.,"))return false;
 if(!asked){asked=true;load(rule);}
 const int id=number();int64_t tenths=0;
 return id>0&&rule.evaluate(id,tenths)&&Licence::serialMatches(serial.toRawUTF8(),tenths);
}
// Serials come pasted from emails and web pages, with spaces that nobody can see.
juce::String Registration::tidy(const juce::String& text){
 juce::String out;
 for(auto p=text.getCharPointer();!p.isEmpty();++p){
  const auto c=*p;
  if(!(juce::CharacterFunctions::isWhitespace(c)||c<32||c==0x00a0||c==0xfeff||(c>=0x2000&&c<=0x200f)||c==0x202f))out<<juce::String::charToString(c);
 }
 return out;
}
juce::String Registration::computerId(){const int id=number();return id>0?juce::String(id):juce::String();}
int Registration::number(){
 // It can't change while the host runs.
 static const int id=[]{const auto h=hardware().toUpperCase();return h.isEmpty()?0:Licence::idFromHardware(h.toRawUTF8());}();
 return id;
}
// The same source as in Playlisted2 on each system. Another one would make another ID.
juce::String Registration::hardware(){
#if JUCE_WINDOWS
 DWORD serial=0;
 if(GetVolumeInformationW(L"C:\\",nullptr,0,&serial,nullptr,nullptr,nullptr,0))return juce::String::toHexString(int(serial));
 return {};
#elif JUCE_MAC
 juce::String uuid;
 if(auto device=IOServiceGetMatchingService(MACH_PORT_NULL,IOServiceMatching("IOPlatformExpertDevice"))){
  if(auto value=IORegistryEntryCreateCFProperty(device,CFSTR("IOPlatformUUID"),kCFAllocatorDefault,0)){
   if(CFGetTypeID(value)==CFStringGetTypeID())uuid=juce::String::fromCFString((CFStringRef)value);
   CFRelease(value);
  }
  IOObjectRelease(device);
 }
 // The same number from the kernel, for sandboxes that hide the registry.
 if(uuid.isEmpty()){uuid_t bytes;const timespec timeout{5,0};if(gethostuuid(bytes,&timeout)==0)uuid=juce::String::toHexString(bytes,sizeof(uuid_t),0);}
 uuid=uuid.removeCharacters("-");return uuid.length()==32?uuid:juce::String();
#elif JUCE_LINUX
 std::ifstream in("/etc/machine-id");std::string line;
 return in.is_open()&&std::getline(in,line)?juce::String(line).substring(0,8):juce::String();
#else
 return {};
#endif
}
}
