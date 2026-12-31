STRUM LAB    /    0.25.0
Windows x64    JUCE 9    Real-time synthesis

Quick start
Run the standalone or load the complete VST3 bundle as an instrument.
No external audio, sample folder or network connection is required. Keep
only one Strum Lab VST3 in the host's scan paths. The identifier is
the same as before. Projects from 0.2 to 0.4 open with their patterns intact,
but chords use the new grips and strokes vary from bar to bar. The
rhythms of a saved project stay as they were, including the untouched
styles. The sound engine is new in 0.7, so they do sound different. Older
versions cannot open projects saved by this one. Save a separate copy first.

New in 0.25.0  A manual in the plugin
Manual, beside Effects, opens a window with twelve chapters, from the first chord
to what to do when something isn't right. Click a chapter at its top. The text
can be selected and copied, and the window can stay open while you play. All five
buttons in the middle of the header have the same size. Sounds, styles and
projects are the same as in 0.24.1.

New in 0.24.1  New guitars in the installers
The installers bring new default sounds for Twelve String Acoustic, Flamenco,
Manouche, Greek Bouzouki, Baglama, Mandolin and Chonguri. The styles that play
them follow. Delta Shuffle, Back Porch, Blues, Panduri Run, Guria Strings,
Black Metal 1 and Iron Crawl have guitars of their own, and Panduri Run, Guria
Strings, Metal 1 and Black Metal 1 new rhythms. The plugin is the same as 0.24.0.
Where everything goes:
  Windows   C:\Program Files\Common Files\VST3\Strum Lab.vst3
            C:\Program Files\Fanan\Strum Lab             the app
            C:\ProgramData\Fanan\Strum Lab               styles and sounds
  macOS     /Library/Audio/Plug-Ins/VST3               the VST3
            /Library/Audio/Plug-Ins/Components         the Audio Unit
            /Applications                              the app
            /Library/Application Support/Fanan/Strum Lab
                                                       styles and sounds
  Linux     ~/.vst3                                    the VST3
            ~/.local/bin                               the app
            ~/.local/share/Fanan/Strum Lab             styles and sounds
            For every user: /usr/lib/vst3, /usr/local/bin and
            /usr/local/share/Fanan/Strum Lab
The Windows installer (.msi) puts everything there by itself. The .dmg for the
Mac and the .tar.gz for Linux have a README that says where to copy each folder.
Styles and sounds are three folders: Styles, Style sounds and Default sounds.
What you save yourself is in a folder of your own and is never touched.

New in 0.24.0  One preset for the DAW
For the DAW Strum Lab now has one preset: everything that is loaded, under the
name of the style. DAWs that list the presets of a plugin show that name. The
DAW saves the preset with the project and brings it back as one piece: style,
Parts, guitars, effects and all other settings. Choosing it changes nothing.
Your own styles and sounds are still saved and loaded with the buttons in the
plugin.
The plugin now tells the DAW about a change only if the project would really
be saved differently. Looking at another page isn't a change any more. A Part
or Latch switched with a MIDI key is one now, unless the song is playing.
Projects from before open as they did.

New in 0.23.0  Aggression, a knob for the attack of the pick
The new knob is in the top strip beside Level on all three pages.
Drag up for a sharper pick or down for a softer attack. Hold Shift
for finer changes. Double-click for 0, the original sound.
Each new string takes the setting when it starts. Lower strings respond
a little more than the higher ones. The knob also changes the level of
sampled picks. The underlying guitar controls stay as you set them.

Aggression belongs to each guitar. It travels with saved sounds, style
sounds and DAW projects. Older sounds start at 0. Save projects and
sounds with nonzero Aggression as separate copies for this version.
0.22.0 and earlier cannot read the extended sound or project format.

New in 0.22.0  22 new styles with written melodies
All seven Parts and both fills of these styles are written by hand, and most of
them have a riff, a bass line or a melody in the picking roll behind the
strokes. It follows your chords and can be edited like any other note there.
  Metal           Iron Crawl, Black Tide 12/8, Rust Engine, Seven Nails 7/8,
                  Hollow Ground, Grave Waltz 3/4
  Soft Rock & Ballads
                  Paper Lantern, Harbor Lights 6/8, Slow Letter 3/4, First
                  Snow, Long Way Down 12/8
  Soul, R&B & Hip Hop
                  Velvet Pedal, Corner Shop Soul, Amber Street 6/8
  Caribbean & West Africa
                  Harbour Line, Low Tide Dub, Sun Stepper
  Electronic      a new genre: Neon Pulse, Afterglow Drive, Prism Steps,
                  Broken Grid, Motor Five 5/4
A Part with both strokes and notes opens in the roll you used last. Styles,
sounds and projects from before are not changed. Projects that use one of the
new styles need this version.

New in 0.21.1  Shorter demo, and a limit for wrong serials
Without a registration the sound pauses for 3 seconds after every 15 seconds
of playing. It was 18.
After 15 wrong serials registering is locked for one day. The window shows how
many tries are left and, once locked, how long it still takes. A right serial,
or a day without a wrong one, starts the count again. The plugin itself works
as before during the lock, and a computer that is registered already isn't
affected. The count is kept beside the licence file, in tries.txt.

New in 0.21.0  Registration
Strum Lab belongs to the Mad MIDI Machines pack. One serial unlocks all its
plugins on one computer. Register, the last button beside Play, Synthesis
and Effects, opens a window for it and no page. The lamp in the button is
green once this computer is registered.
  1. Click Register and copy your User ID.
  2. Enter it on the purchase page, in the box above your bundle, and click
     BUY NOW.
  3. The serial appears in that box and comes by email too. Paste it into the
     window and click Register.
Without a registration nothing is locked, but the sound pauses for 3 seconds
after every 15 seconds of playing, also in a bounce. The lamp is gold then, and
the music goes on underneath, so nothing is out of step. Projects, styles and
sounds made before registering stay as they are.

The licence file is shared by the pack: license.key in the folder Playlisted
of your application data (%APPDATA% on Windows, ~/Library on a Mac, ~/.config
on Linux). A serial entered in Playlisted2 counts in Strum Lab as soon as its
window is open or it is loaded again, and one entered here counts in
Playlisted2 the next time it is loaded. The file does nothing on another
computer, which has another User ID.

New in 0.20.1  Louder, and a style list to drag
The whole sound is 4 dB louder at the same Volume. What Level gave at +4 it
gives at 0 now, and it still goes 12 dB up and down from there. Saved projects
and sounds get louder too, so take back a Level that you had turned up. The
meter shows about -5 dB for a guitar in the middle at 68 %.

The bar beside the styles can be dragged with the mouse.

New in 0.20.0  275 new styles
The first thirteen genres, from Blues to Aegean & Anatolia, have thirty styles
each now. The new ones stand behind those you know. Among them:
  Reggae and islands  One Drop, Roots Steppers, Rockers, Lovers Rock, Dub
                      Chamber, Dancehall, Two Tone Ska, Calypso, Soca, Zouk
  Greek               Hasapiko, Zeibekiko 9/8, Kalamatianos 7/8, Karsilamas
                      9/8, Tsifteteli, Syrtos, Sousta, Pentozali, Tsamiko 3/4,
                      Rebetiko and others, on bouzouki, baglama or mandolin
  Oriental            Maqsum, Baladi, Saidi, Malfuf, Ayoub, Khaliji, Samai 10/8
                      and Persian Six, on oud, cumbus and tambur
  Popular             Dance Floor, Summer Hit, Power Ballad, Tropical Pop,
                      Radio Hit, Disco Chic, Bachata, Merengue, Cumbia,
                      Reggaeton, Afrobeat, Highlife and many more
Every one has its time signature, seven Parts, two kinds of fill, a guitar with
effects and a level, like the styles before. 61 of their Parts are arpeggios
and stand in the picking roll. Projects, sounds and styles from before are not
changed. Projects that use one of the new styles need this version.

New in 0.19.0  Picking roll, notes with their full length
The piano roll is called picking roll now. It has no buttons for the length of
a note any more: drag the right end of a note, also where it reaches into the
next bar. The mouse pointer shows the place. A new note is as long as the last
one you drew or picked up, and the line above the roll shows its length.

A note sounds for at least as long as it is drawn. Before, a new note could take
the string of one that was still playing, and another chord could end it early.
Now it takes a free string. If there is none, a third hidden guitar plays it, so
up to twice as many notes as the instrument has strings can sound together. Of
the lowest notes, which only one string has, it is two. A note that is held into
another chord stays as it is. The five second limit is gone, and Sustain below
60 % shortens the strums only.
Styles with arpeggios can sound fuller for that reason.

The Hall is tuned against whistling with long chords. Its echoes drift more, so that high
overtones of the guitar spread instead of standing as single tones, and the
highs fade sooner. Plate and all knobs are as before.

A DAW asks a plugin for its settings whenever it saves, also by itself. That took
over a tenth of a second and could show as a sudden peak of the processor. Styles
that nobody has changed are skipped now. Chords that come back, and stops and jumps of the song, cost
less as well.

New in 0.18.0  A smoother reverb
Single tones used to ring on in the tail of the reverb, most of all in Plate,
and whistled with a high Mix. Plate and Hall have new, longer echo lines now and
their tails fade evenly. Plate is also less sharp. Both are 3 dB softer, so a
high Mix leaves more of the guitar. The knobs and their values are the same.
Projects and styles with the reverb switched on sound different for that reason.

New in 0.17.0  Guria Strings strums
Main, Drive and Break of Guria Strings are full strums on the chonguri now. They
were mostly single strings before. The rhythm is the same Georgian figure, with
an accent on the second beat of Main. Its fill ends in strums as well, also the
one of Brush and Pulse. Pulse stays picked, in the picking roll.

The style is fast. With a long Spread in Synthesis, Picking, a strum still sounds
like single notes; the chonguri comes with 43 ms. A project from 0.15 or before
that plays this style keeps the old Parts until you press Reset Part.

New in 0.16.0  Arpeggios in the picking roll
Strokes stand in the strum roll and picked melodies in the picking roll. Of the
built-in styles, 111 Parts pick single strings from start to end. They are
notes now, so you see and edit the melody itself: Chonguri Air, Back Porch,
Folk Arp, most of Pop Arpeggios and others. 10 of them are in the styles that
are part of the program, 101 in those from the MIDI library.

Over a C chord they play the notes they always did, with the guitar of the
style. Other chords move them by root, third, fifth and seventh, where it was
the string that counted before, so there a note may differ. The lengths follow
the tempo. A fill keeps its full strokes in the strum roll.

The window opens the roll that has the Part in it. With strokes and notes in one
Part it stays as it is, and the two buttons change it at any time.

Parts that mix picking with chords are still in the strum roll.

A project from before keeps the strokes in the style it plays and in every
style you changed. Reset Part brings the notes. The standalone app opens the
style you left it with in the new way, unless you changed it. Projects saved
with this version need this version.

New in 0.15.0  Release shape
Release has a third knob on the Synthesis page. It morphs between two ways to
fade once you let go, and the small curve beside it shows the result.

  0     Bell. Drops fast and then trails off, as in every version before.
  100   Straight. Goes down in a line, like the release of a synthesizer. Half
        way through it is only 6 dB softer, so a long release really rings. The
        bell is 26 dB softer there for the wavetable layer, and up to 17 for the
        strings when Release is long. Just above 100 percent they hardly differ.

The times of the other knobs stay the same. The shape works for strings with
Release above 100 percent and Latch off, where the treble still fades first, and
for both releases of the wavetable layer. When the chord changes, old notes of
the layer always fall like a bell, so they do not blur the new ones.

The shape is saved with the instrument. New instances and sounds start at 100.
A project from before opens at 0 and rings as it did.

New in 0.14.0  Every style is equally loud
The built-in styles were up to 19 dB apart. Each has a level now, so you can go
from one to the next without touching the volume. Styles that were much harsher
or duller than their genre got a little less or more Presence. Jazz stays warm
and metal sharp.

Level, beside Volume, shows it in dB. Drag it for a style that you want louder
or softer, and double-click it for 0. It belongs to the guitar of the style, so
Save, Save as and Save sound keep it. Volume stays as you set it for all styles.
Projects, styles and sounds from before have a level of 0 and play as they did.

New in 0.13.0  Note balance
Every note of a guitar has a loudness and a brightness of its own, by string and
fret. Some chords therefore came out harsh and others dark. Note balance works
out both for each note from the knobs of the guitar, before the string is
struck. Notes that stand out get a little softer or duller, weak ones the other
way. The aim is the guitar's own average, so a dark guitar stays dark.

The button is in String Setup on the Synthesis page: Off, Half or Full. A new
instance starts with Half. It belongs to the running instance and is saved with
the project, not with a style or sound. A project from before opens with Off and
sounds as it did. Distorted guitars change less, because much of their harshness
arises in the amplifier, after the strings.

New in 0.12.0  The Synthesis workspace
Play, Synthesis and Effects are the three main pages. Open Synthesis and
choose a section. When you return from Play or Effects, the same section
opens. This choice stays with the running instance and does not change
the sound file or the DAW project. The sound engine is unchanged from 0.11.0.
A lamp on Hand and Wavetable shows that they are switched on.

  Strings     Click a string on the neck or an open note in String Setup.
  Picking     Pick material, contact banks, string attack and imported WAVs.
  Hand        Percussion gestures, palm muting and fret noise.
  Body        Acoustic response or the internal electric amp and cabinet.
  Pickups     Drag along the strings to set the magnetic sensing position.
  Release     Decay, release and a timing example for a downstroke.
  Wavetable   Two table selectors, oscillator, filter and both envelopes.
  Output      Drive, tone, stereo width and the main filter.

String Setup stays visible on Strings, Body, Pickups, Release and Output.
Use Strum open to hear all open strings. Double-click a knob to reset it.
On Picking and Hand, A and B recall the contact and percussion settings
together. The green String rows belong to the instrument across both banks.
Reset on Picking resets the pick and Reset on Hand the hand, both in the
selected bank. Before imported WAVs would be replaced or removed, a question
comes first. Hold Shift to move the pickup in finer steps.

Save keeps a style in its place
Settings in the Genre window saves a style with its guitar.
Save     Saves the style in its place, a built-in one too: the seven Parts with
         their fills, tempo, swing, time signature and the guitar. From then on
         it comes like this in every new project. Reset Part goes back to it.
Save as  Makes a new style in the User genre. The one it came from stays.
Back to the original  Deletes your version of a built-in style and brings the
         one of the program back.
A project from before you saved keeps the style it was made with. When two
instances are open, the other one has the saved style the next time you choose
it there. A style in use, or one you changed there, stays as it is.

A new instance opens with the first style of the list. Once you saved that
style or its guitar, the instance opens with them, instead of the instrument
of Save as default.

The rhythm of a built-in style is in Styles and its guitar in Style sounds, both
below %APPDATA%\Fanan\Strum Live and under the genre.

New in 0.11.0  Every style brings its guitar
Click a style and its guitar comes with it: the instrument, everything on the
Synthesis page, the Performance knobs and the effects. Volume,
Velocity limit, Footprint, Bass, Speed, Latch and the keys stay as you set them.

All built-in styles have a guitar now: an instrument with a setting of knobs
and effects around it.

The installer brings a file for every style and every instrument, in three
folders. Windows has them in C:\ProgramData\Fanan\Strum Lab, macOS in
/Library/Application Support/Fanan/Strum Lab and Linux in
~/.local/share/Fanan/Strum Lab or /usr/local/share/Fanan/Strum Lab.
  Styles          the rhythms, by genre (.fstyle)
  Style sounds    the guitars of the styles, by genre (.fpluck)
  Default sounds  the 30 instruments as a new instance has them (.fpluck)
An update replaces them. What you save goes to folders of your own, which no
installer touches, and has priority. 352 styles are also in the plugin itself.
The 101 from the MIDI library come from their files only.

A guitar you change belongs to the style you changed it in. It waits there when
you try other styles, and the project keeps it, but the files stay as they are
until you save.

Your own styles have two files with one name below %APPDATA%\Fanan\Strum Live,
the rhythm in User styles and the guitar in Style sounds\User.
Load takes the .fstyle file and finds the guitar there or right beside it. If
you rename one, rename the other. A style without a guitar, like those from
0.10.1, plays the one in use. Save adds it. Clear starts the empty style with
the guitar in use.

Load sound  Lists the guitars of all styles by genre, with their instruments.
         Pick "Ska Express" to play its guitar in the present style. The first
         line brings back the guitar of the present style as it was saved.
         From a file loads a .fpluck file from anywhere.
Save sound  Saves your own style with its guitar. For a built-in style, "Use
         this guitar" keeps only the guitar and leaves the rhythm.
         The file goes to Style sounds, under its genre. From then on Load
         sound also has the guitar "as it came". Save that one to undo it.
Save as default is still the starting point of an instrument and of every new
instance. It does not change the guitars of the styles.

Strengths of the strings
A pick loses force on its way through the strings, so the first string of a
stroke is the loudest and the next ones are softer and duller. Four small bars
beside Down, Up, Brush, Mute and Accent in the strum roll show it. Click them
for four sliders, 0 to 100 percent of the velocity of the hit.
  1, 2, 3   the first three strings the pick meets. That is the bass side in a
            downstroke and the treble side in an upstroke.
  4 to 6    all strings after them
Listen plays the stroke with the last chord. All equal sets 100 for all. Reset
brings back the values it came with. At 0 a string is not played.
Every Part has its own strengths, and its fill plays with the same. They are
saved in the project, with a Part and with a style. The stroke as a whole keeps
its loudness while one slider stays up. Lower all four for a softer one.
Projects, Parts and styles from before have all strings alike, as they sounded.
Reset Part brings the new ones.

The picking roll
The buttons at the left above the lower window change between the strum roll and
a picking roll. It holds single notes, for arpeggios and picked lines. Both play
at the same time, so a Part can have strokes, notes or a mix of them. A dot
shows which of the two has anything in it.
Write the notes over a C chord. They follow every chord you play: C goes to the
root, E or Eb to its third, G to its fifth, B or Bb to its seventh. A chord
without a seventh plays the root there. "Bass: as played" also moves the lowest
root to the bass of the chord.
  Click              adds a note. Hold and drag for its length.
  Drag a note        moves it. Drag its right end for the length.
                     The next new note gets the same length.
  Double-click       removes a note, a right-click does too.
  Velocity           drag in the lane below the notes
  Wheel or arrows    up and down, from E2 to C6
  Keys at the left   click to hear a note
Clear notes empties the bar on display. Reset Part resets strokes and notes.
A second, hidden guitar plays the notes with the same instrument, sound and
effects. So the notes ring on while the first one strums. It picks the string
itself, as close as it can to the grip of the chord. A string stays with its
note for the full length. When all of them are busy, a third guitar helps out.
A note above its reach is played an octave lower.
A Part and its fill have their own notes, up to 256 each. The swing, Timing,
the drawn pitch and volume lines and the velocity limiter apply to them too.
They are saved in the project, with a Part and with a style. The arpeggios of
the built-in styles are notes too, see New in 0.16.0.

Sounds, Parts and styles saved with this version, and projects made with it,
need this version. Older sound files load as before and leave the effects
and the Performance knobs alone.

New in 0.10.1  Strum Lab: your own styles, velocity limiter
The plugin is now called Strum Lab. A DAW still finds it in older projects,
because its identifier is the same. Remove "Fanan Strum Live.vst3" from the
VST3 folder, so that there is only one. Saved sounds, styles and the window
size stay where they were, in %APPDATA%\Fanan\Strum Live.

No stroke of a built-in style is harder than 95 any more. Strokes above 60
were moved closer together, so accents are still accents. Projects saved
before keep the velocities they had. Reset Part brings the new ones.

Settings, in the right corner of the Genre window, is for whole styles: the
seven Parts with their fills, tempo, swing and time signature.
Save     Saves the style in its place. See New in 0.12.0 for built-in ones.
Save as  Saves under another name in the User genre, the last one in the list.
Load     Adds a style from a .fstyle file to the User genre.
Clear    Leaves the style as it is and starts an empty one in the User genre.
         An empty or unsaved style is marked with * until it is saved.
The files are in %APPDATA%\Fanan\Strum Live\User styles. To remove a style,
delete its file. There is room for 64. A project keeps a copy of the style it
plays, so it also opens where the file is missing.

Velocity limit, in the Performance window, sets the hardest stroke a style
may play, 1 to 127. The lamp above it switches it on. It also holds back hard
playing on the keys, when Velocity is on. It is off in a new project.

Footprint and Bass are narrower, and the two lists of the time signature
stand beside them, below the styles.

Projects that use your own styles or the limiter need this version.

Also in 0.10.1  Hand percussion at high sample rates
The attacks are as strong at 88.2, 96 and 192 kHz as at 48 kHz. They were 3 to
8 dB weaker in the treble. At 44.1 and 48 kHz the sound is the same as before.
A first note no longer slides into a pitch bend that is already held.

New in 0.10.0  Hand percussion
Open Synthesis and choose Hand. Press a gesture
to load its starting values and hear the impact on its own. Use Hand only to
repeat the isolated strike or Strum to check it with the instrument. The
waveform shows a representative impact before the body and effects.

The eight gestures are synthesized. Nail and Flesh emphasize finger contact.
String slap and Palm include damping. Knuckle and Body tap excite the lower
modes of the instrument. Rake spreads a series of contacts over its courses.
Snap includes a second impact. Each gesture sets the ten knobs in the current
bank. A and B store the pick and hand together. Reset on the hand page only
resets the hand, and Reset on Picking only the pick.

Impact is the hand level. Wood, Slap, Nail and Flesh mix its components.
Damping shortens selected strings, both ringing and newly struck. Length
sets the nominal impact time in ms. Velocity controls sensitivity to playing
strength. Variation changes time, level and colour between hits. Body feed
routes a share through the instrument body or amplifier. Performance Pick
controls the pick separately. The hand still works with the pick source Off.
Layer adds percussion to the instrument. Tap only replaces all strokes in
that bank with percussion. Use zero Damping to leave earlier notes ringing.

The Strum Roll has two more lanes. Impact scales the hand level for that hit.
100 percent follows the knob. At zero in Layer mode only the string and pick
remain. Right-click an Impact bar to turn just that hit into a tap, marked in
blue. Right-click again to return it to normal. Damp closes the strings in
the chosen Strings zone. Zero adds nothing to the bank's Damping. At 100
percent the selected strings are choked even if the impact is silent.
For a tap over a ringing chord, use Layer, a nonzero Impact knob and a
right-clicked Impact bar with both Damp and Damping at zero.

Existing sounds have Impact and Damping off. Existing Parts use full Impact
and zero Damp. Sounds, Parts and projects that use the new controls require
0.10.0 or later. Keep copies for use in earlier builds.

New in 0.9.9  Louder
The whole sound is 7 dB louder at the same Volume, so the meter shows about
-6 dB at 68 %. Saved projects get louder too. Peaks above -2 dB are rounded
off softly.

New in 0.9.8  Strum roll in sixteenths, Georgian styles in 3/4
The roll shows four cells to a beat, with a button for 32nds. The Georgian
styles are written again around their true figure in 3/4.

New in 0.9.7  Time signatures, longer Parts and sorted genres
Every style has a time signature of its own, chosen from two lists where
Shuffle used to be. Parts can have eight bars. The five Georgian styles are
new. Genres hold as many styles as belong together.

Style browser and performance library, since 0.9.6
55 built-in styles, including Georgian Panduri and Chonguri. 0.20.0 has 275 more
and 0.22.0 another 22.
Use the arrows to browse genres or click the name for the full menu.
Turn the wheel over the list, or drag the bar at its right edge, to see more
than five. Click a style to load its Parts, suggested tempo and swing, and its
guitar. Keep playing your own chords. Sync follows your DAW.
The internal tempo control now covers 40 to 240 BPM.

101 more styles stand in these genres and six genres of their own. The
installer brings them as files since 0.11.0, see above. Without the files the
player falls back to the first factory style and skips unavailable patterns.
Avoid resaving a project while they are missing.
Projects from before 0.11.0 take these styles from Local097.fbank, and those
made with 0.9.6 from Local096.fbank, if they are present in
%APPDATA%\Fanan\Strum Live\Styles. Leave them there if you have them.
"node bank.cjs" in the Project folder makes the bank from the MIDI files.

New in 0.9.5  Pick design, embedded contact takes and the Pick lane.

New in 0.9.4: a picture of its own for each of the 30 instruments. Sounds and
projects are the same as in 0.9.3.

New in 0.9.3: seven Parts instead of fourteen, so chords start at key 48. Projects
from 0.9 keep their keys, with the user Parts from 48 to 59, until you choose the
new keys in the Keyboard scale list. The app always uses the new ones. Buttons
for the sound are in the Performance window, genres in a list. Every string has
an Octave control. A wavetable layer can play along with the strings. Projects
and sounds saved with this version do not open in older ones.

New in 0.9.2: the Effects page with cabinet, wah, phaser, chorus, delay and
reverb, a second header, a level meter at the right, and a window that keeps
the size you give it. All effects start switched off, so saved projects sound
as before.

New in 0.9.1: in On press mode the chord starts and stops the pattern, also while
the DAW plays. Drive is a real drive on every instrument. The sequencer shows
the bar that is playing, and every style has a time signature. The factory
sounds have not changed, but a sound saved with Drive turned up has.

New in 0.9: a keyboard along the bottom, Release that rings on after the keys,
your own default sounds, Part files, Sync to the DAW tempo, and a stop key.
The keys have moved, see 0.9.3. Projects saved by older versions keep their
old keys in a DAW, so recorded clips still work: user Parts 24 to 35, Parts 36
to 47, chords from 48, no stop key. The Keyboard scale list in the second
header moves such a project to the current keys. The standalone app always does.

New in 0.8: Decay and Release for the whole instrument, 17 filters, and two
lines to draw in the sequencer, Pitch and Volume. Distorted Electric is
smoother, Metal Resonator less bright, and the Mandolin has its 0.7.1 sound
back with longer overtones and less edge. The other instruments sound as in
0.7.2. Sounds saved by older versions load as before.

Click Strum open in the Performance window. In Synthesis / Strings, click a note in the
Open column to excite a single course without MIDI. Click the name beneath the guitar
to browse 15 guitars and 15 plucked instruments. Every model has its own
full-length picture. The name and controls sit below the instrument.
Use the arrows to switch while playing. Try Pop / Open Road on Play.

Drag controls vertically. Shift gives fine adjustment. Double-click resets
one value. Reset sound restores only the selected instrument. Its
settings stay in the host state along with the 29 other instruments.
Save sound and Load sound are described above. Sound files never touch the
rhythm, the MIDI settings or the sequencer.
Save as default makes the current sound the starting point of its
instrument in every new instance, and opens new instances with that
instrument. Each instrument can have its own default. To undo one, use Reset
sound and save the default again. Saved projects keep their own sounds,
and the standalone app reopens as you left it. The defaults are stored in
%APPDATA%\Fanan\Strum Live\Default sounds.
Six examples are in Sounds. Save changes you want to keep before loading
a new sound for the same instrument.

Synthesis
Strings
  Waveguide blends the damped harmonic oscillators with a fractional
  delay loop. Low settings favour the harmonic model. High settings give
  a more pronounced travelling string vibration.
  Stiffness stretches upper partials. Brilliance adjusts their energy.
  Ring changes the vibration loss rate within the duration set by the roll.
  Drift changes small pitch differences and course separation. Bend adds
  an initial pitch displacement that relaxes after plucking.

Picking
  Pick edge sets the hardness of the synthetic attack. Pick point moves the contact point along
  the string. Scrape controls the short contact noise. Spread sets the
  reference downstroke duration in milliseconds. Reach sets how many
  playable courses the pick catches.
  Try Reach 30 for bass strokes with small treble replies, then 100 for
  full sweeps. The performance Pick knob also affects excitation.

Hand
  Choose a gesture to set the hand percussion controls. Palm increases
  string damping and Fret noise adds friction on chord changes.

Body
  Electric guitars play through an amplifier and speaker instead. There the
  four body controls become Cab size, Cabinet (0 is the direct signal, for use
  with your own amp simulation), Cab bite and Cab punch.
  Size scales the resonant frequencies. Body mix sets the soundboard
  contribution. Bridge shapes higher resonances and the resonator cone.
  Resonance changes filter bandwidth. Sympathy feeds a bank of passive
  open-string resonances. The graph shows a quiet impulse through the
  instrument body or internal amplifier at 48 kHz, before external effects.
  Output includes the main filter at rest, and what Drive does to the level
  and tone of each string. These are reference curves. Distortion adds
  overtones that no such curve shows.

Pickups
  Magnetic and Pickup pos. colour the modal partials. Click or drag across
  the diagram to move the pickup. Double-click to restore its position.

Output
  Drive distorts
  every string by itself, with more grit, sustain and level the further you
  turn it. The curve comes from Cayman. On Rock Crunch, Distorted Electric and
  Semi Hollow 335 Drive first overdrives the amplifier, and adds this drive
  above the factory setting of the guitar. The more drive, the closer an electric guitar gets to mono. Low
  cut and Tone filter the output. Stereo controls course separation
  together with Width on the Play page.

Release
  The graph illustrates the gate for a standard downstroke before damping.
  Roll edits, articulation and string decay affect the sound you hear.
  Decay and Release scale the whole instrument from 10 to 300 percent. They
  multiply the Decay and Release sliders of every hit, so the differences
  between hits stay. Decay also changes how long the strings themselves ring.
  Above 100 Release also decides how long the strings ring once you let go of
  the keys while Latch is off: about 5 seconds at 213 and 8.8 at 300.
  Release shape decides how: 0 drops fast like a bell, 100 goes down in a line.
  Muted strokes stay short. A latched pattern keeps its own note lengths.

Output filter
  Filter is off by default. Drag it to step through 17 types: low, high and
  band pass, notch, peak, shelves, Dirty LP, Ladder, Formant, combs, Phaser
  and Acid. Cutoff and Filter reso. set its frequency and resonance. Pick
  sweep lets every stroke push the cutoff up, or down with negative values,
  by up to five octaves. It returns within about a second.

Wavetable
  A second sound that plays the same strokes as the strings, note for note,
  with the pitch of each string and its Octave, Fine, Level and Pan. It is off
  until you click Off, and it is saved with the instrument's sound.
  A and B choose one of 20 tables each. Morph sets how far the sound stands
  between them. With Morph fall every stroke starts at A and slides to that
  point in the time shown. At 0 the sound stands still.
  The layer is added to the strings and never turns them down. Gain sets how
  loud it is by itself: at 0 dB about as loud as the strings, up to 12 dB more,
  and silent at the far left. Its Octave is its own too. Amp attack, decay, sustain and
  release shape each note. Decay drops fast and then trails off, like a bell.
  Release follows the Release shape knob of the Release section. It starts when
  the stroke ends or you let go of the keys. After a decay to a sustain of 0 there is nothing left to release.
  Filter has the same 17 types as the Output filter. Env amount moves the cutoff
  by up to five octaves with the four filter envelope knobs below it.
  Muted strokes play it very short, chucks not at all. It passes the volume,
  the tone knobs, phaser, chorus, delay and reverb, but not the body, the
  amplifier, the wah or the cabinet.

String setup
  Courses run in physical playing order. A course can have one or more
  strings, including unisons, octave pairs and triples. Course count and
  pairing belong to the model. Tune moves the open pitch up or down by
  12 semitones. Fine adjusts it by up to 50 cents. Level, Damping, Force
  and Pan shape each course separately. M excludes that course. Octave, the
  square at the end, moves what the string sounds by up to two octaves up or
  down. Drag it vertically. The hand keeps the same grip. Tuning
  changes affect new strokes. The fingering solver looks for the
  grip a hand would use, with barres and at most four fingers. The fifth
  of larger chords can be left out, and short instruments omit more.
  This is a strumming engine. The audition controls play the open tuning.

Synthesis / Picking
Each instrument has two banks. A starts on Synthetic and B starts on Hybrid.
Switch between them as you play. A > B or B > A replaces the other bank
with a copy and selects it, pick and hand together. Reset restores the pick of
the selected bank, including its take slots. Reset sound on Play restores both banks and synthesis.

Source
  Synthetic keeps the original excitation and scrape. Recorded substitutes
  a short contact sample for the noise component. Hybrid crossfades that
  component with the sample using Blend. Hybrid + Body allows the full
  Body feed range. Off removes the scrape and contact, leaving the string.
  The Performance / Pick slider follows the Play page Pick knob. It still shapes
  excitation, and at zero no recorded attacks are added to the strings.

Material
  The amber, blue and red picks are modeled profiles. Auto follows the
  selected instrument. Material, direction, hardness and velocity shape
  the response of the source recordings. The recordings themselves are
  48 filtered attacks from the six open strings of the FreePats FSBS
  Electric Guitar Direct bridge bank, four soft and four regular takes
  per string. There are no separate recordings of each pictured accessory
  or stroke direction. Paired strings use one contact per course.
  Source and edit notes are in Project/Art/Contact/Source.txt.
  https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html
  FreePats published the source bank under CC0 1.0.

Editing
  Drag the knobs vertically. Shift for finer changes, double-click to reset.
  Gain trims the contact. Brightness and Hardness shape its edge. Variation
  changes timing within the sample and level. Robin sets the chance of
  moving to another take. Velocity changes the response to playing strength.
  Body feed routes the attack into the instrument. Width follows string pan.
  The waveform shows the selected take with gain and its envelope, before
  timbre processing. Drag start, rise, fade and end horizontally. Length
  sets the end point. Pick only monitors the selected sample independently
  of source and the Performance knob. One string and Strum use the chosen
  source, direction and take. These preview controls use open strings.
  Click a take to hear it, double-click to lock or unlock it, right-click to
  exclude or re-enable it. The gold underline marks the last triggered take.
  Import WAV replaces the selected take on all courses in this bank. Use a
  tightly trimmed mono or stereo attack starting immediately. Only the first
  80 ms is stored, mono at 48 kHz. Imported slots have a star. Restore
  brings back the factory take. Save sound or save your host project to
  keep both banks and embedded imports. The external WAV is not needed.
  In the Strum Roll, Pick scales contact per stroke. At 100 percent the
  whole contact is used. At zero the string still rings.
  Older projects, sounds and Parts load with their previous behavior.
  Keep copies before saving. New Parts and files with Pick Design edits
  require version 0.9.5 or later.

The Effects tab
The effects belong to the project, not to the instrument, so they stay when
you change the guitar. The sound passes wah, cabinet, volume, phaser, chorus,
delay and reverb in this order. Drag a knob, double-click to reset it.
Reverb
  Plate or Hall. Early / Late balances the first reflections and the tail.
Delay
  Time is a note value and follows the tempo. The first button steps through
  the characters, the second through Single, Ping-pong and Dual. Groove moves
  every second echo. Mix adds the echoes to the untouched sound.
Chorus
  Classic, or Super with a choice of voices and spread.
Phaser
  A slow sweep through the sound, sharper with Feedback.
Wah
  Opens with the strength of your playing. LFO depth adds a steady sweep.
Cabinet
  A metal amplifier with its loudspeakers, Heavy or Bright. While it is on,
  electric guitars leave out their own amplifier. Other instruments go
  through it as they are.
  Power chords plays every chord as its root and fifth, low on the neck. A
  diminished or augmented chord keeps its own fifth. Without it full chords
  go through the amplifier, which is much rougher.
  Punch lets the low end swell when the speaker is hit hard. Gate silences
  what is quieter than the playing. Double adds a second take on the right.

The Play tab
Route both tracks of Fanan_Live.mid to the same instance. No chord
progression is built in. Channel 1 works for both tracks.

Enable your MIDI device in the standalone audio/MIDI settings. The first
chord starts playback. Drag the tempo vertically. Sync takes the
tempo from the DAW. Switch it off to use the tempo of the plugin. Stop,
or key 35, clears held keys and active voices.
Latch keeps playing the last chord after releasing the keys. While the DAW
plays, the pattern follows the position in the song.
With Latch off the chord starts and stops the pattern. It begins at bar 1 with
the chord, wherever the song is, and stops and returns to the start when the
last key lifts. The sustain pedal and the Hold key keep it going. A new chord
before the old one is released changes the harmony without a restart.

GUI size shows how large the window is. Drag its corner to change it, from 50
percent upwards. Double-click the display for 100. New windows open in the
size you used last. It is kept in %APPDATA%\Fanan\Strum Live\Window size.txt.

The keyboard at the bottom plays with the mouse and shows incoming MIDI. The
white key is Stop, light green keys choose Parts, light blue keys
play chords. The short keys among the green ones are labelled with their use.

Default chord zone    48 to 127
A alone (57) plays A major. Repeating A stays major. A C E (57 60 64)
plays Am. Notes at a shared time are recognized together. Releasing part
of a chord never reinterprets the remaining fingers. A short 18 ms window
helps gather the initial live chord when playing without DAW transport.
Use aligned note starts for chord changes in a running DAW.

Default Part triggers
36 Main   38 Drive   40 Chop   41 Brush   43 Pulse   45 Lift   47 Break
35 Stop

Keyboard scale in the second header moves all of these keys and the start of
the chord zone by octaves. 36 is the default.
The BPM and speed determine the step length. Part changes wait for the next
32nd-note step and retain the playing position in the bar.
37   Transition
39   Release
42   Switch to this Part's fill. Hold to repeat, release to return at
          the next bar. A short tap requests the remainder of this bar.
44   Hold the gate open while Latch is off.
46   Toggle latch.
A click on the words Main / Part / Down above the strum roll shows and plays the
fill of the Part for editing. A second click returns to the Part.
Each fill starts like its Part and ends with a fill of the style.

Click a role label to hear a gesture in your current chord. Select its row
and drag the bars below. Double-click a step to add or remove a hit.
Right-click a step to audition its articulation. The edits are per style,
Part and fill. Guitar changes preserve this data. Save the DAW project to
recall edits. The artwork and background are embedded in the binaries.


Sequencer
A step is a 32nd note: 32 in a bar of 4/4, 24 in 3/4 or 6/8, 48 in 12/8.
The roll shows them in pairs, as sixteenths: four cells to a beat of 3/4 or
4/4. The 1/16 button at its left changes to single 32nds and back. A Part with
strokes on the 32nds between opens that way by itself.
The bar button sets a Part to 1, 2, 4 or 8 bars. Eight need bars of 32 steps
or less.
New bars start as a copy. Click a bar number to edit that bar. While
a pattern plays the display follows it from bar to bar. The small
line marks the bar being played. Fills always last one bar.
Time signature: two lists below the styles, the number of notes in a
bar and their length. Every style has its own, for all its Parts, and the
roll always shows one true bar of it. Choose it before you write a style.
The bars follow the song position of the DAW. If the song has the same time
signature, they also start where its bars start. Hits beyond the end of a
shorter bar are kept and return with the longer one. A bar can last from two
eighths to two whole notes, with up to 16 at the top.
Styles written with a swing keep it. The roll then says "triplets".
Timing loosens each stroke differently in every bar.
Strings chooses what a hit reaches. All follows Reach. Low and High take half
of the grip. Bass is its lowest note and Alt the fifth that answers it. S1 to
S6 pick one string, S1 being the last course in playing order. Hits in
different rows of one step can play different strings together.
Chance is the percentage of times a hit is played.
Pitch and Volume are lines over the whole bar. Drag to draw. Hold Shift for a
straight line. Drag with the right button to bring the line back to rest. Each
bar has its own lines, and a dot on the tab shows that one has been drawn.
Pitch bends all strings by up to two semitones and adds to the pitch wheel.
Volume changes the sound itself, including notes that already ring. It does
not touch Velocity. Reset line clears the bar on display. Both lines swing
along with the hits, and hold their last value when playing stops.
Save Part as stores the Part on display together with its fill in a .fpart
file: bars, hits and both lines. Load Part puts such a file in place of the
Part on display, in any style. Tempo, swing and time signature are
not part of it.
A stroke is never repeated exactly. In a DAW the variation follows the song
position, so playing a song again from the same place sounds the same.

Playing
Velocity on lets the strength of your keys scale the strokes. Velocity 100
plays the pattern as written. It is off in projects from older versions.
The sustain pedal keeps the pattern going while Latch is off. The modulation
wheel adds palm muting. The pitch wheel bends all strings by up to two
semitones and aftertouch adds finger vibrato. Transition slides into the
chord from below. Bass: as played puts your lowest key under the chord,
so E G C gives C/E. Bass: chord root ignores inversions.

Styles
The list shows the time signature and suggested tempo. The
tempo always counts quarters, like a DAW. Each imported Part has the division
of the beat it was played with: straight, its own amount of swing, triplets or
five notes to a beat. The words above the roles of the roll say which.
Projects made with 0.9.6 keep the bundled styles they use as they were.
Every style has seven Part slots and a one-bar fill for each. The first
30 styles keep their original Parts and two kinds of ending.
The next five, for panduri and chonguri, are written by hand. They all grow
from one Georgian figure, a long stroke and four short ones, in 3/4.
The panduri strums it. The chonguri plucks it in Chonguri Air and strums it in
Guria Strings.
The next 20 use timing and dynamics measured from original Sound-generated
performances, put on sixteenths that one hand can strum. The Parts draw from overlapping sections ordered by intensity.
The fills use another bar of the performance. Stroke types, string zones
and timing are estimates. These are accompaniment gestures under your
chords. The recordings and their melodies are not played in the plugin.
Local MIDI styles map the seven source clips to the seven Part keys in
order. A Part can use up to eight bars. Its fill is the closing bar, or that of
another Part if it would only repeat.
Part names are guides. The imported clips differ in role and density.
Use the Strum Roll to adapt any Part to your instrument.
Reset row restores the selected row in the bar on display. Reset Part brings
back the whole Part of the current style, also in projects from older
versions, where it replaces the old rhythm with the new one.

On Down, Up, Brush and Accent the
Decay lane controls duration in ms. Full Decay or Sustain permits up to
five seconds. The actual audible decay also depends on the model and
damping. A new pick on a course replaces the previous vibration. A new
chord damps changed pitches. Mute, Release and Transition remain brief.
Round robin alternates the procedural variation of a gesture. Its slider
sets the switching rate. Latch and held MIDI can continue triggering hits.

Development
Use MSVC x64 with CMake and JUCE 9.0.7. From the folder above Project run
  cmake -S Project -B build -A x64 -DJUCE_DIR=D:/workspace/JUCE
  cmake --build build --config Release --target Live_VST3 Live_Standalone Verify Sequence Probe
The app and the VST3 appear in build/Live_artefacts/Release.
From a test folder with a writable outputs subdirectory, run
  Verify.exe play.png tails.raw funk.raw models.raw Sounds
  Sequence.exe
  Probe.exe "Strum Lab.vst3" demo.raw Fanan_Live.mid
Use full paths for the executables and resources as needed. Raw renders
are interleaved float32 stereo at 48000 Hz. Verify creates six preset
files under the last argument. Use a new folder to avoid overwriting
sounds with matching names.

Presets and installers
"node presets.cjs" in the Project folder writes the folder Presets: a file for
every rhythm, every guitar of a style and every instrument. It takes over what
was saved in the plugin on this computer, with Save as default or with Use this
guitar, so sounds are tuned by ear and then collected. Then run
  Sequence.exe presets Presets
which compares every file with the program. FANAN_PRESETS and FANAN_STYLE_BANK
name other places for the presets and the bank, for tests.
The rhythm of a style that is out must not change, because projects only store
what differs from it.

All three installers take Presets as it is, and are made the way Jay's are.
Windows  dotnet build wix\StrumLab.wixproj -c Release -p:Platform=x64
macOS (.dmg) and Linux (.tar.gz)  the two workflows in .github. GitHub runs them
at every push, or by hand.

Models.h contains the instrument definitions, tuning and patch parameters.
Tone.h contains the acoustic bodies, the amplifier and the speaker.
Synthesis.h contains reusable DSP and internal subtractive, FM, modal and
noise voice templates. These are tested building blocks for future engines.
They have no live MIDI routing, editor or instrument presets in this version.
Fingering.h finds the chord grips and bass notes.
WaveTables.h holds the wavetables and the values of their controls, WaveLayer.h
plays them. Add new tables at the end of the list only.
Reverb.h, Delay.h, Modulation.h and Cabinet.h hold the effects.
Player.h handles the plucked instrument, string zones, excitation and body.
Parts.h contains the two MIDI zones and style grid, and in strumFall the
strengths of the strings that built-in Parts come with. Plugin.cpp schedules
the strokes and persists state. Panel.cpp, Designer.inc and
Keyboard.h draw the views, and Manual.h has the manual with its window.
Keep the first 30 instrument indices and the patch parameter order stable.
Styles.h holds the original rhythms and MoreStyles.h those of 0.20.0, with the
numbers from 156 on. New ones go to its end. Library.h loads Art/Performances.bin
and the preset files, and the bank of the other 101 styles where there is one. Preserve the order and contents of released
banks when adding styles, since project files refer to them by ID. Saved projects
only contain patterns that differ from the factory ones. Before changing a
released Styles.h, read the note about factory sets in Plugin.cpp.
Add a new state schema and sound decoder before changing saved layouts.

Credits
The wavetables Acoustic, Clav, EP, E-guitar, Cheeze, Voice, FM Bell and Kalimba
are made from the Adventure Kid Waveforms (AKWF) by Kristoffer Ekstrand, which
are in the public domain (CC0). Thank you!

The Cabinet follows ideas from GrindAmp and FireAmp by Chris Johnson
(Airwindows), and its loudspeakers are matched to theirs. Their licence:

MIT License

Copyright (c) 2018 Chris Johnson

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
