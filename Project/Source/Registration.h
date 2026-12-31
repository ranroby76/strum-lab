#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include "LicenceCore.h"
namespace live {
// The registration of the Mad MIDI Machines pack. One serial belongs to one computer and
// unlocks every plugin of the pack: they all check the same licence file with the same rule.
// "LicenceCore.h" and "ir.wav" are exact copies of those in Playlisted2. Change them there
// first, and never in one plugin alone.
// The file is never trusted. The serial in it is checked against this computer each time,
// just like a typed one, so a copied file does nothing on another computer.
class Registration{
public:
 static Registration& get();
 // Looks for the file. Every new plugin asks once, and an open window asks now and then,
 // so that a serial entered in another plugin of the pack counts here too.
 void check();
 bool registered()const{return on.load();}
 // "notSaved": the serial is right, but the file could not be written, so it counts until
 // the host is closed. "suspended": too many wrong ones, so no serial is taken for a day.
 enum Result{refused,accepted,notSaved,suspended};
 Result enter(const juce::String& serial);
 // Every wrong serial counts. After the last try registering is locked for a day. A day without a
 // wrong one, or a right one, starts the count again. It is kept beside the licence file, so it
 // outlives the host. A valid licence file counts even during a lock.
 static constexpr int mostTries=15;static constexpr juce::int64 lockTime=24*60*60*1000;
 int triesLeft()const;
 // In milliseconds, 0 when serials are taken.
 juce::int64 lockedFor()const;
 static juce::File triesFile();
 // What a buyer quotes. Empty if the computer can't be identified.
 static juce::String computerId();
 // Shared by the pack. Playlisted2 looks in this place, so it has to stay.
 static juce::File file();
 // Tests keep their file in a folder of their own.
 static inline juce::File elsewhere;
 // And they can let a day pass.
 static inline juce::int64 clockShift=0;
 static bool load(Licence::Rule&);
 // Without a registration everything works, but the sound rests after a while. In seconds.
 static constexpr double demoPlays=15,demoRests=3;
private:
 Registration()=default;
 bool fits(const juce::String& serial);
 static juce::String tidy(const juce::String&);
 static juce::String hardware();
 static int number();
 static juce::int64 now();
 void readTries();void saveTries();void forgetTries();
 juce::CriticalSection lock;Licence::Rule rule;bool asked=false,unsaved=false;int tries=0;juce::int64 lastTry=0;std::atomic<bool> on{false};
};
}
