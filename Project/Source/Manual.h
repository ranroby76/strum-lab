#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace live {
// The manual: a window of its own beside the plugin, as in Jay, so it can stay open while
// one plays. A button for each chapter, and below them its text, to select and copy.
class ManualPage final:public juce::Component{
public:
 ManualPage(){
  using B=juce::TextButton;using E=juce::TextEditor;
  for(auto& title:titles()){
   auto* b=chapters.add(new B(title));b->setColour(B::buttonColourId,juce::Colour(0xff303438));b->setColour(B::buttonOnColourId,gold);
   b->setColour(B::textColourOffId,whiteC);b->setColour(B::textColourOnId,juce::Colour(0xff151719));b->setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff151719));
   b->onClick=[this,c=chapters.size()-1]{show(c);};addAndMakeVisible(b);
  }
  text.setMultiLine(true,true);text.setReadOnly(true);text.setCaretVisible(false);text.setScrollbarsShown(true);text.setPopupMenuEnabled(true);text.setScrollBarThickness(11);text.setIndents(20,2);text.setColour(juce::ScrollBar::thumbColourId,gold.withAlpha(.6f));
  text.setColour(E::backgroundColourId,juce::Colour(0xff0d161c));text.setColour(E::outlineColourId,juce::Colours::transparentBlack);text.setColour(E::focusedOutlineColourId,juce::Colours::transparentBlack);
  text.setColour(E::highlightColourId,gold.withAlpha(.35f));text.setColour(E::highlightedTextColourId,juce::Colours::white);addAndMakeVisible(text);
  hint.setText("Drag to select, then Ctrl+C (Cmd+C on a Mac) or right-click to copy.",juce::dontSendNotification);hint.setFont(juce::Font(juce::FontOptions(12.f)));
  hint.setColour(juce::Label::textColourId,whiteC.withAlpha(.6f));addAndMakeVisible(hint);
  setSize(880,720);show(0);
 }
 void show(int c){
  now=juce::jlimit(0,chapters.size()-1,c);for(int i=0;i<chapters.size();i++)chapters[i]->setToggleState(i==now,juce::dontSendNotification);
  text.clear();fill(chapter(now));
 }
 int current()const{return now;}
 juce::String shown()const{return text.getText();}
 const juce::TextButton& tab(int i)const{return *chapters[i];}
 void resized()override{
  auto r=getLocalBounds();const int across=(chapters.size()+1)/2;auto top=r.removeFromTop(76).reduced(8,8);
  for(int i=0;i<chapters.size();i++){const float w=top.getWidth()/float(across);chapters[i]->setBounds(juce::Rectangle<float>(top.getX()+(i%across)*w,float(top.getY()+(i/across)*31),w,29).reduced(2,0).toNearestInt());}
  hint.setBounds(r.removeFromBottom(26).reduced(14,2));text.setBounds(r.withTrimmedTop(topGap));
 }
 void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff1c1e20));g.setColour(text.findColour(juce::TextEditor::backgroundColourId));g.fillRect(text.getBounds().withTop(text.getY()-topGap));}
 static juce::StringArray titles(){juce::StringArray t;for(auto& line:juce::StringArray::fromLines(words()))if(line.startsWith("@ "))t.add(line.substring(2).trim());return t;}
 static juce::String chapter(int n){
  juce::String t;int at=-1;for(auto& line:juce::StringArray::fromLines(words())){if(line.startsWith("@ ")){at++;continue;}if(at==n)t<<line<<"\n";}return t;
 }
 static juce::String words();
private:
 // Kept free above the text, also while it is scrolled.
 static constexpr int topGap=12;
 inline static const juce::Colour gold{0xfff9cd8e},whiteC{0xfff1ede6},plain{0xffcfd3d6};
 juce::OwnedArray<juce::TextButton> chapters;juce::TextEditor text;juce::Label hint;int now=0;
 void add(const juce::String& t,float size,bool bold,juce::Colour c){
  text.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));text.setColour(juce::TextEditor::textColourId,c);text.insertTextAtCaret(t);
 }
 // "# Heading", "- point", an empty line ends a paragraph. Other lines belong to the one above.
 void fill(const juce::String& source){
  juce::StringArray blocks;juce::String open;auto done=[&]{if(open.isNotEmpty())blocks.add(open);open={};};
  for(auto& line:juce::StringArray::fromLines(source)){
   const auto t=line.trim();if(t.isEmpty()){done();continue;}
   if(t.startsWith("# ")||t.startsWith("- ")){done();open=t;}else open=open.isEmpty()?t:open+" "+t;
   if(t.startsWith("# "))done();
  }
  done();int before=-1;
  for(auto& b:blocks){
   const int kind=b.startsWith("# ")?0:b.startsWith("- ")?1:2;
   if(before>=0)add("\n",kind==0?10.f:kind==1&&before==1?3.f:6.f,false,plain);
   if(kind==0)add(b.substring(2)+"\n",19,true,gold);
   else if(kind==1)add(juce::String(juce::CharPointer_UTF8("  \xe2\x80\xa2  "))+b.substring(2)+"\n",15,false,plain);
   else add(b+"\n",15,false,plain);
   before=kind;
  }
  text.moveCaretToTop(false);
 }
};
class ManualWindow final:public juce::DocumentWindow{
public:
 ManualWindow(juce::Component& beside,std::function<void()> f):juce::DocumentWindow("Strum Lab " JucePlugin_VersionString "  -  Manual",juce::Colour(0xff1c1e20),juce::DocumentWindow::closeButton|juce::DocumentWindow::minimiseButton),closed(std::move(f)){
  setUsingNativeTitleBar(true);setContentOwned(new ManualPage,true);setResizable(true,false);setResizeLimits(560,360,2400,2400);
 #if ! JUCE_MAC
  setAlwaysOnTop(true);
 #endif
  // In the middle of the screen the plugin is on, and never larger than that.
  juce::Rectangle<int> area(0,0,1200,800);const auto& all=juce::Desktop::getInstance().getDisplays();
  if(auto* d=all.getDisplayForRect(beside.getScreenBounds()))area=d->userBounds.toNearestInt().reduced(40);
  setBounds(area.withSizeKeepingCentre(std::min(getWidth(),area.getWidth()),std::min(getHeight(),area.getHeight())));setVisible(true);
 }
 void closeButtonPressed()override{if(closed)juce::MessageManager::callAsync(closed);}
 // Deletes this window. Call a copy of it, never this one itself.
 std::function<void()> closed;
 ManualPage& page(){return *dynamic_cast<ManualPage*>(getContentComponent());}
};
inline juce::String ManualPage::words(){return R"TXT(
@ WELCOME
# What Strum Lab is

Strum Lab is a virtual strummer. You hold a chord, and it plays that chord the way a strumming hand would:
it finds a grip on the neck, moves a pick across the strings in the rhythm of the style, and makes the sound
of the instrument itself. Nothing you hear is a recorded part. Every string is calculated while it rings, so
everything about the rhythm and the sound can be changed.

There are 30 instruments, 15 guitars and 15 other plucked ones, and a large library of styles. A style brings
its rhythm, tempo, time signature, guitar and effects.

# Quick start

- Choose a genre at the right of the Play page, then click a style. Its guitar comes with it.
- Play a chord on the light blue keys. The guitar starts with the first chord.
- Play the next chord. The rhythm goes on and the hand changes its grip.
- Press a light green key for another Part of the style: Main, Drive, Chop, Brush, Pulse, Lift or Break.
- Press the white key, or Stop in the header, to end.

# The screen

- Play has the instrument, the chord, the knobs of the performance, the styles and the two rolls.
- Synthesis has the instrument from the inside: strings, pick, hand, body, pickups and more.
- Effects has cabinet, wah, phaser, chorus, delay and reverb.
- Manual opens this window. It can stay open while you play.
- Register opens the registration. Its lamp is green once this computer is registered.

The second header has the tempo, the place of the keys, the name of the style, and Aggression, Level and
Volume. The meter at the right shows how loud the sound is.

# Knobs and bars

- Drag up and down. Hold Shift for finer changes.
- Double-click a knob to reset it.
- Drag the corner of the window to resize it, from 50 percent upwards. Double-click GUI size for 100.

@ CHORDS & KEYS
# The keyboard

The keyboard at the bottom shows incoming MIDI and plays with the mouse. These are the usual places:

- 35, white: Stop.
- 36 to 47, light green: the Parts, and five short keys for other tasks.
- 48 and up, light blue: chords.

Keyboard scale in the second header moves all of them by octaves.

# Chords

- One key alone plays a major chord. A plays A major.
- Several keys play the chord they make, from sus2 to 13ths. The round display shows its name and notes.
- Lifting some fingers of a chord doesn't change it.
- Bass: chord root ignores inversions. Bass: as played puts your lowest key under the chord, so E G C plays C/E.

The hand looks for the grip a player would use on this instrument and tuning, with barres and at most four
fingers. Large chords can lose their fifth, and instruments with few strings leave out more.

# Keys for the Parts

- 36 Main, 38 Drive, 40 Chop, 41 Brush, 43 Pulse, 45 Lift, 47 Break.
- 37 Transition: slides into the chord from below.
- 39 Release: lifts the hand off the strings.
- 42 Fill: a short tap plays the fill for the rest of this bar. Hold it to repeat the fill.
- 44 Hold: keeps the pattern going while Latch is off.
- 46 Latch: switches Latch on and off.

# Latch and Velocity

- Latch on: the last chord keeps playing after you let go. In a running DAW the pattern follows the song.
- Latch off: the guitar plays only while you hold a chord, and starts at bar 1 with each new one. A new chord
  before you lift the old one changes the harmony without a restart. The sustain pedal keeps it going.
- Velocity on: the strength of your keys scales the strokes. At 100 a pattern plays as it is written.

# Wheels and pressure

- The pitch wheel bends all strings by up to two semitones.
- The modulation wheel adds palm muting.
- Aftertouch adds finger vibrato.

)TXT" R"TXT(@ STYLES
# Choosing a style

The arrows step through the genres, a click on the name shows them all. Turn the wheel over the list or drag
the bar at its edge to see more styles. Each line shows the time signature and the tempo that suits it.

A style has seven Parts. Each has a fill of one bar. The names of the Parts are a guide.

# Tempo and speed

- Sync on: the tempo comes from the DAW. Sync off: drag the BPM display, 40 to 240.
- 1/2, 1x and 2x play the pattern at half, normal or double speed.
- The tempo counts quarter notes, as a DAW does.

# Time signature

The two lists below the styles set it for all Parts of the style. The bars follow the song position. If the
song has the same time signature, they also start where its bars start.

# Settings: your own styles

- Save: keeps the style in its place, together with its guitar. This works for a built-in one too.
- Save as: makes a new style in the User genre. The one it came from stays as it is.
- Load: adds a style from a .fstyle file to the User genre.
- Clear: starts an empty style in the User genre. The style you had is not touched.
- Back to the original: deletes your version of a built-in style and brings the first one back.

An empty or unsaved style is marked with a star. There is room for 64 styles of your own.

@ PERFORMANCE
# The knobs of the Play page

- Dynamics: how far soft and hard strokes are apart.
- Timing: how loosely the strokes fall, differently in every bar. At 0 they are exactly in place.
- Velocity limit: the hardest stroke that may be played. The lamp above switches it on.
- Sustain: how long strokes ring. Below 60 percent they get shorter, above it longer. The notes of the picking
  roll keep their length below 60.
- Pick: how hard the pick strikes, and how much of its contact you hear.
- Body: more or less warmth in the low end.
- Presence: more or less treble.
- Width: how far the strings are spread across the stereo.

Footprint adds the small habits of a player. The number of strings a stroke catches changes from one to the
next, and strokes on the strong beats go further through.

# The header

- Aggression: the attack of the pick, from soft to sharp. 0 is the original sound. It belongs to the guitar.
- Level: the loudness of this style's guitar, in dB. It is saved with the guitar.
- Volume: the loudness of the whole plugin. It stays when you change the style.

# The guitar of a style

Click the name under the picture to choose one of the 30 instruments, or use the arrows. A guitar you change
belongs to the style you changed it in. It waits there while you try others, and your project keeps it.

- Load sound: lists the guitars of all styles. Play the guitar of one style in the rhythm of another.
- Save sound: keeps the guitar. For a built-in style, Use this guitar leaves its rhythm as it is.
- Save as default: the sound becomes the starting point of this instrument, and new instances open with it.
- Strum open: plays the open strings.
- Reset sound: brings the instrument back to where it started.

@ STRUM ROLL
# Strokes

The strum roll shows one bar of the Part. Each row is a kind of stroke. Click its name to hear it.

- Down and Up: the two directions of the pick.
- Brush: a light stroke.
- Mute: a stroke on damped strings.
- Accent: a hard stroke through all strings.
- Release: the hand leaves the strings.
- Transition: a slide into the chord.

Double-click a cell to add or remove a hit. Right-click a cell to hear it. The 1/16 button shows sixteenths
or thirty-seconds.

# The bars below the roll

Select a row, choose what to edit above the roll, and drag the bars.

- Attack, Decay, Release: how a stroke starts, how long it lasts and how it ends.
- Velocity: how hard it is.
- Robin: how often the stroke changes to another variation.
- Strings: All, the Low or High half of the grip, the Bass note, the Alternate bass, or one string, S1 to S6.
- Chance: how often the hit is played at all. 100 plays it every time.
- Pick: how much of the pick's contact this hit has.
- Impact: how much hand percussion it has. Right-click a bar for a tap without a strum.
- Damp: how much it closes the strings it reaches.

# Pitch and Volume

These are lines over the whole bar. Drag to draw. Shift draws a straight line, the right button brings the
line back to rest. Pitch bends by up to two semitones. Volume changes the sound itself, also of strings that
are ringing already.

# How hard each string is hit

A pick loses force on its way. The four small bars beside a row show how much. Click them for four sliders:
the first, second and third string the pick meets, and all that follow. Listen plays the stroke. At 0 a string
isn't played.

# Bars, fills and files

- The bar button gives a Part 1, 2, 4 or 8 bars. Click a bar's number to edit it.
- A click on the words Main / Part / Down shows the fill of the Part. A second click returns.
- Reset row and Reset Part bring back the rhythm of the style.
- Save Part as and Load Part keep a Part with its fill in a .fpart file, for use in any style.

)TXT" R"TXT(@ PICKING ROLL
# Single notes

Picking roll, beside Strum roll, holds arpeggios, bass lines and melodies. A second guitar with the same sound
plays them, so they ring while the strokes go on. A Part can have strokes, notes or both. A dot on each button
shows whether there is anything in it.

# Write over C

Write the notes as if the chord were C. They follow every chord you play:

- C goes to the root, and E or Eb to its third.
- G goes to the fifth, and B or Bb to the seventh. A chord without a seventh plays its root there.
- Bass: as played also moves the lowest root to the bass of the chord.

# Editing

- Click: adds a note. Keep the button down and drag for its length.
- Drag a note to move it, or its right end for the length. It can reach into the next bar.
- Double-click or right-click: removes it.
- Drag in the lane below the notes for the velocity.
- Turn the wheel to move the view up and down. Click a key at the left to hear a note.
- Clear notes empties the bar on display.

A note sounds for its full length, also into the next chord. A new note gets the length of the last one you
drew or touched. A Part has room for 256 notes, and its fill for as many.

@ SYNTHESIS
# Eight sections

- Strings: how a string vibrates. Click one on the neck to hear it.
- Picking and Hand: see the next chapter.
- Body: the wooden body, or the amplifier and speaker of an electric guitar.
- Pickups: drag along the strings to set where a magnetic pickup listens.
- Release: how strokes decay and fade.
- Wavetable: a second sound that plays along with the strings.
- Output: drive, tone, stereo and the main filter.

# Strings

- Waveguide: low values sound rounder, high ones more like a wave travelling along the string.
- Stiffness: stretches the overtones, as in a thick string.
- Brilliance: how strong the overtones are.
- Ring: how slowly the string loses its energy.
- Drift: small differences in pitch between the strings.
- Bend: a short pitch bend at the start of each note.

# String Setup

One column for each course, in playing order. A course can have one, two or three strings.

- Tune: the open pitch, up to 12 semitones up or down. The hand looks for new grips.
- Fine: up to 50 cents.
- Level, Damping, Force and Pan: for each course by itself.
- M mutes it. Octave moves its sound by up to two octaves, with the same grip.
- Note balance: evens out notes that stand out of a chord or hide in it. Off, Half or Full.

# Body

- Size: the size of the body.
- Body mix: how much of it you hear.
- Bridge: the higher resonances.
- Resonance: how sharp they are.
- Sympathy: open strings that ring along.

Electric guitars have Cab size, Cabinet, Cab bite and Cab punch here. Cabinet at 0 gives the direct signal,
for an amp simulation of your own.

# Release

- Decay and Release scale the whole instrument, from 10 to 300 percent.
- Above 100, Release lets the strings ring on after your keys, while Latch is off: about 5 seconds at 213.
- Release shape: 0 falls fast and trails off like a bell, 100 goes down in a straight line.

# Output

- Drive: distorts each string by itself. On the driven electric guitars it pushes the amplifier first.
- Low cut and Tone: less bass, and more or less treble.
- Stereo: how far the courses are apart, together with Width on the Play page.
- Filter: 17 types. Drag to step through them. Cutoff and Filter reso. set its frequency and resonance.
- Pick sweep: every stroke pushes the cutoff up, or down with negative values.

# Wavetable

It is off until you switch it on, and plays the same strokes as the strings.

- A and B: two of 20 tables. Morph sets how far the sound stands between them.
- Morph fall: every stroke starts at A and slides to that point.
- Gain: how loud the layer is. It is added to the strings and never turns them down.
- Attack, decay, sustain and release shape each note.
- Its filter has the same 17 types and an envelope of its own.

@ PICK & HAND
# Two banks

A and B are two complete settings of pick and hand. Switch between them as you play. A > B or B > A copies one
over the other.

# Picking

- Pick edge: how hard the pick is.
- Pick point: where it meets the string.
- Scrape: the short noise of the contact.
- Spread: how long a downstroke takes to cross all strings, in milliseconds.
- Reach: how many strings the pick catches.

Source decides what the contact is made of. Synthetic is calculated. Recorded uses a short recording of a real
pick, Hybrid mixes the two, and Off leaves the string alone. The material is Celluloid, Soft nylon or Jazz
resin, or Auto to follow the instrument.

- Gain, Brightness and Hardness shape the contact. Body feed sends it into the instrument.
- The waveform shows the recording in use. Drag its start, rise, fade and end.
- Click a take to hear it, double-click to lock it, right-click to leave it out.
- Import WAV puts an attack of your own in its place. The first 80 ms are used.
- Pick only, One string and Strum let you hear the result.

# Hand

Eight gestures: Nail, Flesh, String slap, Palm, Knuckle, Body tap, Rake and Snap. Click one to load its
settings, then change them.

- Impact: how loud the hand is. At 0 it is off.
- Wood, Slap, Nail and Flesh: what the sound is made of.
- Damping: how much it closes the strings. Use 0 to let them ring.
- Length, Velocity and Variation: how long it is, how it follows your touch and how much it changes.
- Layer adds the hand to the strokes. Tap only plays it instead of them.
- Palm mutes the strings. Fret noise adds the slide of the fingers when the chord changes.

)TXT" R"TXT(@ EFFECTS
# In this order

The sound passes wah, cabinet, volume, phaser, chorus, delay and reverb. Each has a switch of its own. The
effects belong to the guitar of the style and change with it.

Mix sets how much of an effect you hear. Double-click a knob to reset it.

# Cabinet

A metal amplifier with its speakers, Heavy or Bright. Electric guitars leave out their own amplifier while it
is on.

- Punch: lets the low end swell when the speaker is hit hard.
- Gate: silences what is quieter than the playing.
- Double: adds a second take on the right.
- Power chords: plays each chord as root and fifth, low on the neck. Full chords sound much rougher.

# Wah, phaser and chorus

- Wah: opens with the strength of the playing. LFO depth adds a steady sweep.
- Phaser: a slow sweep, sharper with Feedback.
- Chorus: Classic, or Super with several voices.

# Delay

The time is a note value and follows the tempo.

- The first button steps through Tape, Analog, Oil can, Clean and Vintage.
- The second button steps through Single, Ping-pong and Dual.
- Groove: moves every second echo.
- Drive, Modulation, Low cut and High cut: the colour of the echoes.

# Reverb

- Plate or Hall. Decay is its length, Pre-delay the pause before it.
- Damping: how fast the highs fade. Low cut and High cut: less bass or treble in the reverb.
- Early / Late: more of the first reflections, or more of the tail.

@ SAVING & FILES
# In your project

The DAW saves everything with the project: the style, your changes to the Parts, the guitars, the effects and
all knobs. For the DAW this is one preset with the name of the style. Choosing it there changes nothing.

# Files of your own

- .fstyle: a style, from Settings in the Genre window.
- .fpluck: a guitar with its effects, from Save sound.
- .fpart: a Part with its fill, from Save Part as.

A style of your own has two files with one name, its rhythm and its guitar. If you rename one, rename the
other too.

# Where they are

- Windows: %APPDATA%\Fanan\Strum Live
- macOS: ~/Library/Fanan/Strum Live
- Linux: ~/.config/Fanan/Strum Live

The styles and sounds that come with Strum Lab are in folders of their own. An update replaces those and never
touches yours.

@ REGISTRATION
# One serial for the pack

Strum Lab belongs to the Mad MIDI Machines pack. One serial unlocks all its plugins on one computer, so a
computer registered in Playlisted 2 is registered here too.

- Click Register and copy your User ID.
- Enter it on the purchase page, in the box above your bundle, and click BUY NOW.
- The serial appears in that box and comes by email. Paste it into the window and click Register.

# Without a serial

Nothing is locked and everything can be saved. The sound pauses for 3 seconds after every 15 seconds of
playing, also in a bounce. The music goes on underneath, so nothing gets out of step.

After 15 wrong serials registering is locked for one day. The plugin itself works as before. A serial fits one
computer only: a new one has another User ID.

@ TIPS & HELP
# Tips

- Try your chords with several styles first. The guitar and tempo that come with a style tell you most of it.
- Too many strings ringing in a fast song: turn Sustain down.
- Bass strokes with small treble answers: set Reach to about 30.
- A strum that sounds like single notes: shorten Spread.
- A pattern that repeats too plainly: lower Chance on a few strokes, or make the Part longer and change a bar.
- In a DAW the small changes from stroke to stroke follow the song position. The same place sounds the same
  each time.
- Recording MIDI: put the starts of a chord's notes at the same time, so they are heard as one chord.

# If something isn't right

- No sound: play a chord on the light blue keys. The green ones only choose Parts. Check Volume and Level.
- The chord isn't the one you mean: look at the round display, and play its notes at the same time.
- The guitar doesn't stop: Latch is on. Press Stop, or switch Latch off.
- The tempo can't be dragged: Sync is on, and it comes from the DAW.
- The sound pauses: this computer isn't registered yet.
- A project plays another style than before: the file of its style is missing. Install Strum Lab again before
  you save the project.
- Old projects keep the places of the keys they were made with. Keyboard scale can move them to the new ones.
)TXT";}
}
