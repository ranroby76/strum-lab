#pragma once
#include <iterator>
// The played styles. Each one has seven Parts and two fill endings as text.
//
// One character is a sixteenth, so a bar of 4/4 has sixteen, one of 3/4 or 6/8
// twelve and one of 12/8 twenty-four. "|" starts the next bar and
// "/" a second layer played at the same time, for thumb and fingers. Swung
// styles place eighths on every second character. There, characters 1, 2 and 3
// of a beat are the three notes of a triplet and the fourth stays empty.
//
//   D d  down, soft down          U u  up, soft up
//   A    accented down            B b  brush, soft brush
//   O o  long ringing down, brush S s  short down, short up
//   H h  down on the high half    C c  short down and up on the high half
//   G g  low half, damped chug    M m  muted stroke, soft
//   X x  mute on the high half    K k  high half plucked together by fingers
//   P p  bass note                Q q  alternating bass
//   1-6  one string, 1 = treble   T R  transition, release
//
// After the strokes may follow "/~" and a tune for the picking roll, also with a character for
// a sixteenth and as many bars. Its letters are semitones above the C of the chord it is
// written over: a is C, e is E, h is G, m the next C and y the one above. Capitals are loud.
// "-" holds the note, "." is a rest. It follows the chord like all notes there, so in a power
// chord thirds become fifths, and b, f, g and i give a riff its colour.
//
// The hand keeps swinging: with sixteenths, downs sit on even characters and
// ups on odd ones. With eighths, downs are on the beat and ups between.
// Sequence.exe checks this. Soft ups and soft mutes are left out now and then.
namespace live {
enum Feel {Downbeat,Backbeat,Even};
struct Style{
 const char* name;int bpm,swing,sixteenths,ring;Feel feel;
 // Main, Drive, Chop, Brush, Pulse, Lift, Break
 const char* part[7];
 // The second half of the fill bar: for calm Parts, for Drive / Chop / Lift. With
 // three beats in a bar it is the last one.
 const char* fill[2];
 // The time signature. Decide on it before writing a style.
 const char* meter="4/4";
};
inline constexpr Style styles[]={
// ---- Blues
{"Delta Shuffle",104,67,0,620,Backbeat,{
 "P.u.A.u.P.u.A.U.|P.U.A.u.Q.U.A.U.",
 "D.U.A.U.D.U.A.U.|D.U.A.U.DUD.A.U.",
 "D.m.M.u.D.m.M.U.",
 "B...b...B.u.b...",
 "G.g.G.g.G.g.G.g.|G.g.G.g.G.g.A.U.",
 "D.U.A.U.A.U.A.U.|A.U.A.U.AUD.A.U.",
 "A.............U.|A..............."},
 {"1.2.3.P.","DUD.A.T."}},
{"Back Porch",85,60,0,1100,Downbeat,{
 "P...Q...P...Q...|P...Q...P...Q.../..2...1.2...1...|2.1...2...1.2.1.",
 "P.U.D.U.Q.U.D.U.|P.U.D.U.Q.U.A.U.",
 "P.u.M.u.Q.u.M.u.",
 "B.......b.....u.|B.......b...b...",
 "P.p.Q.p.P.p.Q.p.",
 "D.U.D.U.D.U.A.U.|D.U.A.U.DUD.A.U.",
 "O...........1.2.|O..............."},
 {"2.1.3.P.","D.U.DUD."}},
{"River Bend",96,30,1,760,Backbeat,{
 "P...D..UP.dUD..u|P...D..UP..UD.dU",
 "D..UA..UD.DUA..U|D..UA.DUD.DUA.DU",
 "P..uM..uP.duM..u",
 "B...b..uB...b...",
 "G.g.G.g.G.g.G.gU",
 "D.DUA.DUD.DUA.DU|A.DUA.DUA.DUAUDU",
 "A.....A.........|A.....A.....D.DU"},
 {"D.DUM.DU","DUDUA.DU"}},
{"Midnight Train",114,0,0,480,Downbeat,{
 "P.DuQ.DuP.DuQ.DU",
 "P.DUQ.DUP.DUQ.DU|P.DUQ.DUPUDUQUDU",
 "P.M.Q.M.P.M.Q.Mu",
 "P.b.Q.b.P.b.Q.b.",
 "G.g.G.g.G.g.G.g.",
 "A.DUD.DUA.DUD.DU|A.DUA.DUA.DUAUDU",
 "A...............|A.......A...A..."},
 {"P.Q.P.DU","DUDUDUAU"}},
{"Slow Burn",70,67,0,1600,Backbeat,{
 "P...A.u.Q.u.A...|P.u.A...Q.u.Adu.",
 "Ddu.Adu.Ddu.Adu.|Ddu.Adu.DdU.AdU.",
 "P.m.M.m.P.m.M.u.",
 "O.......b...b...|O.......b...1.2.",
 "Ggg.Ggg.Ggg.Ggg.",
 "Ddu.Adu.DdU.AdU.|Adu.Adu.AdU.AdU.",
 "A...............|A.......1.2.3..."},
 {"123.1.P.","AdU.DdT."}},
// ---- Pop
{"Open Road",118,0,0,900,Backbeat,{
 "D...D.U...U.D.U.|D...A.U...U.D.U.",
 "D.U.A.U.D.U.A.U.|D.U.A.U.d.U.A.U.",
 "D...M.U...U.M.U.",
 "O.......B.....u.|O.......B...b.u.",
 "G.g.g.g.G.g.g.g.",
 "D.D.D.D.D.D.D.D.|A.D.A.D.A.U.A.U.",
 "A...............|A...........D.U."},
 {"D.U.M.U.","DUDUA.DU"}},
{"Sunrise",105,0,0,1700,Downbeat,{
 "P.3.2.1.2.3.2.1.|Q.3.2.1.2.3.1.2.",
 "D...D.U.D.U.D.U.|D...D.U.D.U.A.U.",
 "P.3.M.1.2.3.M.1.",
 "O.......b.......|O.......b...1.2.",
 "P.p.p.p.P.p.p.p.",
 "D.U.D.U.D.U.D.U.|D.U.D.U.A.U.A.U.",
 "O...............|O.......3.2.1..."},
 {"3.2.1.2.","D.DUDUDU"}},
{"City Lights",124,0,0,620,Even,{
 "D..U..D.d.dU..D.|D..U..D.d.dU..DU",
 "D.dUd.D.D.dUd.DU|A.dUd.D.A.dUd.DU",
 "S..s..S.m.ms..S.",
 "B.....b.b.....b.",
 "C.C.C.C.C.C.C.C.",
 "D..UD..UD..UD.DU|D.DUD.DUDUDUDUDU",
 "A..U..A.........|A..U..A.....D.DU"},
 {"m.DUm.DU","D..UD.DU"}},
{"Radio Waves",112,0,0,760,Backbeat,{
 "D.dUA..u.UdUA..u|D.dUA..u.UdUA.dU",
 "D.DUA.DU.UDUA.DU|D.DUA.DUDUDUA.DU",
 "D.muM.mu.UmuM.mu",
 "B...b...B..ub...",
 "G.G.G.G.G.G.G.G.",
 "A.DUA.DUA.DUA.DU|A.DUA.DUAUDUAUDU",
 "A..UA...........|A..UA.......A.DU"},
 {"DUM.DUM.","DUDUAUDU"}},
{"After Hours",90,40,1,1200,Backbeat,{
 "P...h..uP.p.h..u|P...h..uP..uh.du",
 "D..uA..uD.duA..u|D..uA.duD.duA.dU",
 "P.m.C..uP.muC..u",
 "o.......b.......|o.......b.....h.",
 "P..pP...P..pP.p.",
 "D.duA.duD.duA.dU|D.dUA.dUD.dUAUDU",
 "O...............|O.....h...h....."},
 {"h..uh.du","D.dUA.DU"}},
// ---- Funk
{"Pocket 16",107,20,1,300,Backbeat,{
 "S.mmMmms.mS.M.ms|S.mmMmms.mSsM.mm",
 "S.msMmmsSmmsMmms|S.msMmmsSmSsMsms",
 "MmmmMmmmMmmmMmms",
 "C..c..C...C.....",
 "C.m.C.m.C.m.C.mc",
 "C.CcM.CcC.CcM.Cc|CcCcMcCcCcCcMcCc",
 "A...............|A..s..S........."},
 {"mmS.mmSs","CcMcCcA."}},
{"Side Chain",112,0,1,300,Even,{
 "C.mcm.CcmmCcm.Cc|C.mcm.CcmmCcmcCc",
 "CcmcMcCcCcmcMcCc",
 "MmmmMmmcMmmmMmCc",
 "C.....C...C.....",
 "..C...C...C...C.",
 "C.CcC.CcC.CcC.Cc|CcCcCcCcCcCcAcCc",
 "A..c............|A..c......C.CcA."},
 {"mcCcmcCc","CcCcA.Cc"}},
{"Clean Cut",98,35,1,300,Backbeat,{
 "S..s....m.S.m..s|S..s..m.m.Ssm...",
 "S..sM.msm.SsM.mm|S..sM.msm.SsMsmm",
 "m.mmM.mmm.msM.mm",
 "C..........c....",
 "P.m.P.m.P.mmP.m.",
 "S.SsM.SsS.SsM.Ss|S.SsM.SsSsSsMsSs",
 "S..s............|S..s........C.Cc"},
 {"m.Ssm.Ss","SsmsSsA."}},
{"Gold Dust",122,0,1,320,Downbeat,{
 "C.mcM.mcC.mcM.Cc|C.mcM.mcCcmcM.Cc",
 "CcmcMcmcCcmcMcCc",
 "M.mmM.mmM.mmM.mc",
 "B.......C.....C.",
 "C...C...C...C.C.",
 "C.CcC.CcC.CcC.Cc|CcC.CcC.CcCcAcCc",
 "A.....C.........|A.....C.....CcCc"},
 {"C.mcC.Cc","CcCcMcA."}},
{"Snap Back",104,25,1,300,Backbeat,{
 "S.....ms..S.m..s|S.....ms..Ssm.S.",
 "S.m.M.ms.mS.M.ms|S.m.M.msSmSsM.S.",
 "M.m.M.mmM.m.M.mm",
 "C......c..C.....",
 "P.m.m.p.P.m.m.p.",
 "S.msS.msS.msS.Ss|S.SsS.SsSsSsAsSs",
 "A...........m.mm|A......s..S....."},
 {"..S.m.Ss","SsmsA.mm"}},
// ---- Folk
{"Highland Reel",116,0,0,760,Downbeat,{
 "D.duA.duD.duA.du|D.duA.duDuduA.dU",
 "DuduAuduDuduAudu|DuduAuduDUduAUDU",
 "D.muM.muD.muM.mu",
 "B...b...B...b.b.",
 "P.p.Q.p.P.p.Q.p.",
 "D.DUD.DUD.DUD.DU|DUDUDUDUAUDUAUDU",
 "A.......A.......|A.......A...D.DU"},
 {"D.duDudu","DUDUAUA."}},
{"Wood Smoke",90,0,0,1600,Downbeat,{
 "P...Q...P...Q...|P...Q...P...Q.../1.....2...1...2.|......1...2...1.",
 "P.d.Q.dUP.d.Q.dU",
 "P...M...Q...M.../..2...1...2...1.",
 "O...........b...|O.......1.2.3...",
 "P.3.Q.3.P.3.Q.3.",
 "P...Q...P...Q...|D...D.dUD.dUD.dU/..1.2.1...1.2.1.|................",
 "O...............|O...........P.Q."},
 {"3.2.1.P.","D.dUD.dU"}},
{"Mountain Run",126,0,0,700,Downbeat,{
 "P...D.U.Q...D.U.|P...D.U.Q.p.D.U.",
 "P.U.D.U.Q.U.D.U.|P.U.D.U.Q.D.DUDU",
 "P...M...Q...M...|P...M...Q...M.u.",
 "P...b...Q...b...",
 "P...Q...P...Q...",
 "D.U.A.U.D.U.A.U.|D.U.A.U.DUDUAUDU",
 "A...............|A.......P.p.Q.p."},
 {"5.4.3.P.","D.DUDUDU"}},
{"Round Trip",110,0,0,900,Backbeat,{
 "D...d.dUd..Ud.dU|D...d.dUd..UD.DU",
 "D.dUA.dUD.dUA.dU|D.dUA.dUDUdUA.dU",
 "D...M.dUd..UM.dU",
 "O.......b...b...",
 "P.d.d.d.Q.d.d.d.",
 "D.D.D.D.D.DUD.DU|D.DUD.DUDUDUAUDU",
 "A.......b.......|A...........D.dU"},
 {"d.dUd..U","DUdUA.DU"}},
{"Lanterns",94,0,0,2200,Downbeat,{
 "P.......Q.......|P.......Q......./..3.2.1...3.2.1.|..3.1.2...3.2.1.",
 "P...b...Q...b..u|P...b..uQ...b.du",
 "P.3.M.1.Q.3.M.1.",
 "O...............|O.......1...2...",
 "P...p...Q...p...",
 "P.3.2.1.D...D.dU|D...D.dUD.dUD.dU",
 "O...............|O.......o......."},
 {"2.3.1.2.","D...D.dU"}},
// ---- Latin
{"Bossa Breeze",96,0,0,520,Even,{
 "P...Q...P...Q...|P...Q...P...Q.../K..K..K...K..K..|..K...K..K..K...",
 "P..pQ..pP..pQ..p/K..K.KK...KK.K..",
 "P...Q...P...Q.../x.xKx.Kxx.Kx.Kx.",
 "P.......Q......./k.....k.....k...",
 "P..pQ..pP..pQ..p",
 "P...Q...P...Q...|P...Q...P...Q.../K.K.K.KK.K.KK.K.|K.KK.KK.KKKK.KK.",
 "P.............../K..K..K........."},
 {"P...Q.../..K..K.K","P...Q.../K.KKK.KK"}},
{"Café Luna",108,0,0,1100,Even,{
 "P.......Q.....p.|P.......Q.....p./..3.2.1.2.3.1.2.|..3.2.1.2.1.2.3.",
 "P.d.d.dUQ.d.d.dU",
 "P.......Q......./..x.K.x...x.K.x.",
 "O.......b...b...",
 "P.....p.Q.....p.",
 "D...d.dUD.dUD.dU",
 "O.......K.K.K..."},
 {"3.2.1.3.","D.dUdUD."}},
{"Rumba Walk",114,0,0,480,Even,{
 "A.dUm.Dud.dUM.du|A.dUm.DuduDUM.dU",
 "A.DUM.DUDUDUM.DU|A.DUMUDUDUDUMUDU",
 "M.muM.muM.muM.mu",
 "P..k..k.P..k..k.",
 "P..p..p.P..p..p.",
 "A.DUA.DUA.DUA.DU|AUDUAUDUAUDUAUDU",
 "A..U..A.........|A..U..A...A.A..."},
 {"m.dUM.dU","DUDUAUA."}},
{"Copacabana",126,0,0,420,Even,{
 "P...Q...P...Q...|P...Q...P...Q.../K.K.KK.K.K.KK.K.|K.K.KK.K.K.KK.KK",
 "D.dUd.DUD.dUd.DU|D.dUdUDUD.dUdUDU",
 "P...Q...P...Q.../x.K.xK.Kx.K.xKx.",
 "P.......Q......./..k..k....k..k..",
 "P..PQ..QP..PQ..Q",
 "D.DUD.DUD.DUD.DU|DUDUDUDUDUDUAUDU",
 "A.....A.........|A..U..A..UA....."},
 {"P...Q.../K.KK.K.K","DUDUDUA."}},
{"Rio Nights",102,0,0,800,Even,{
 "P.....p.Q.....p.|P.....p.Q.....p./..K..K....K..K..|..K..K...K..K...",
 "P..pQ..pP..pQ..p/K..K..K...K.K...",
 "P...Q...P...Q.../..xK..xK..xK..xK",
 "O.......1.2.3...",
 "P...Q..qP...Q..q",
 "P...Q...P...Q.../K..K.KK.K..K.KK.",
 "O...............|K..K..K........."},
 {"P...Q.../.K.K..K.","P...Q.../K.KKK.K."}},
// ---- Rock
{"Copper Wire",120,0,0,900,Downbeat,{
 "D.g.g.D.g.g.D.g.|D.g.g.D.g.D.A.U.",
 "D.D.A.D.D.D.A.D.|D.D.A.D.D.D.A.U.",
 "G.g.M.g.G.g.M.g.",
 "O...............|O.........d.d.U.",
 "G.g.g.g.G.g.g.g.",
 "G.G.G.G.D.D.D.D.|D.D.D.D.DUDUDUDU",
 "A...............|A.....A........."},
 {"g.g.D.D.","DUDUA.A."}},
{"Low Rider",102,0,0,900,Backbeat,{
 "D..gg.D...ggD...|D..gg.D...ggD.DU",
 "D.ggA.ggD.ggA.gg|D.ggA.ggDUDUA.DU",
 "G.ggM.ggG.ggM.gg",
 "O.......b.......",
 "G.g.G.ggG.g.G.gg",
 "D.ggD.ggD.ggD.gg|D.D.D.D.DUDUAUDU",
 "A.....A.........|A.....A.....G.GG"},
 {"G.ggD.D.","DUDUA..."}},
{"Redline",146,0,0,620,Downbeat,{
 "D.D.D.D.D.D.D.D.|D.D.D.D.D.D.D.U.",
 "A.D.D.D.A.D.D.D.|A.D.D.D.A.D.A.U.",
 "G.g.M.g.G.g.M.M.",
 "O...............|O.......D.......",
 "G.g.g.g.g.g.g.g.",
 "G.G.G.G.G.G.G.G.|D.D.D.D.A.A.A.A.",
 "A.......A.......|A...A...A.A.A.A."},
 {"D.D.M.M.","DUDUDUDU"}},
{"Velvet Drive",87,0,0,1400,Backbeat,{
 "D...d..uD.d.A..u|D...d..uD.dUA.du",
 "D.duA.duD.dUA.du|D.dUA.duD.dUA.DU",
 "D...M..uD.m.M..u",
 "P.4.3.2.1.2.3.2.",
 "G...g.g.G...g.g.",
 "D.d.D.d.D.dUD.dU|D.dUD.dUDUDUAUDU",
 "O...............|O...........D.dU"},
 {"d..uD.dU","D.DUA.DU"}},
{"Hot Rails",130,0,0,760,Downbeat,{
 "D.g.g.D.D.g.A.g.|D.g.g.D.D.D.A.U.",
 "A.D.D.A.D.D.A.D.|A.D.D.A.D.D.A.U.",
 "M.ggM.ggM.ggM.GG",
 "O...............|O.......O.......",
 "G.ggG.ggG.ggG.gg",
 "A.ggA.ggA.ggA.gg|A.A.A.A.DUDUDUDU",
 "A.....A...A.....|A.....A........."},
 {"G.ggD.A.","DUDUDUA."}}};
// Factory rhythms of versions 0.3 to 0.5. Projects saved with them still use
// this table, so do not edit it.
inline constexpr const char* classicRhythm[]={
"D..U..M.D..U..M.","D..B..U.D.T.B.U.","D.U.M..UD.U.M.U.","A..U.DM.D..U.DM.","D.....B.T..U..M.",
"D..UD.U..U.UD.U.","D.B.M.U.D.B.M.U.","D..U..MUD..U..MU","A.U.M.U.D.UBM.U.","D...B.U.D..U..T.",
"D.MU.M.UM.U.M.DU","A..M.U.M.DU.M.U.","M.UD.MU..UD.M.UB","A.UMM.U.D.UMM.B.","D..UM.MU..U.M.BU",
"D.U.DBU.D.U.A.U.","D...B.U.D.U.B..U","D.U.A.U.D.U.A.U.","D.U.B..UD.U.B.U.","B..UD.B..UB.D..T",
"D..B..M..U..B.M.","A..U..D.M..U..D.","D.UBM.U.A.UBM.U.","D..M.B.U..M.B.U.","B..U..D..B.M..U.",
"A.D.M.D.A.D.M.D.","D.M.M.U.A.M.M.T.","A.U.D.U.D.UMA.U.","D...M..UD.B.M..U","D.D.A.D.D.U.A.DU"};
inline constexpr int styleCount=int(std::size(styles));
// The Georgian styles, which take the first places after the ones above. They all
// grow from one figure, a long stroke and four short ones: "x...x.x.x.x." in a bar
// of 3/4, as in "panduri architype.mid" from the user. The first Part of each keeps
// it in every bar, without strokes left to chance. The panduri strums it on all strings.
// The chonguri plucks it in Chonguri Air: the thumb has the bass, the fingers single
// strings and small chords. In Guria Strings it strums.
inline constexpr Style georgian[]={
{"Panduri Run",120,0,0,420,Downbeat,{
 "D...D.U.D.U.",
 "A...D.U.D.U.|A...D.U.DUDU",
 "A...M.u.M.u.",
 "B...b.u.b.u.|B...b...b...",
 "G...g.g.g.g.",
 "A.U.A.U.A.U.|A.U.A.U.DUDU",
 "O...........|A...D.U.A..."},
 {"A.U.","DUDU"},"3/4"},
{"Chonguri Air",84,0,0,1200,Downbeat,{
 "P...3.2.1.2.|P...3.2.1.3.",
 "P...K.2.K.2.|P...K.2.1.2.",
 "P...k...k...",
 "B...........|B...b...b...",
 "P...p.3.p.3.",
 "P.3.K.2.K.2.|P.3.K.2.1.2.",
 "O...........|P...3.2.1..."},
 {"1.3.","1.K."},"3/4"},
{"Tbilisi Steps",126,0,0,700,Downbeat,{
 "P...D.U.D.U.|Q...D.U.D.U.",
 "A...D.U.D.U.|Q...D.U.A.U.",
 "P...M.u.M.u.",
 "B...b...b...|B...b...b.u.",
 "P...G.g.G.g.",
 "A.U.D.U.D.U.|A.U.D.U.A.U.",
 "A...........|D...D...A..."},
 {"D.U.","DUDU"},"3/4"},
{"Guria Strings",180,0,0,500,Downbeat,{
 "D...A.U.D.U.|D...A.U.A.U.",
 "A...D.U.A.U.|A.U.D.U.A.U.",
 "P...C.c.C.c.",
 "B...b...b...|B...b.2.b...",
 "P...p.2.p.2.",
 "D.U.1.2.D.U.|A.U.D.U.DUDU",
 "O...........|D...D.U.A..."},
 {"DUD.","DUA."},"3/4"},
{"Mountain Echo",104,0,0,1100,Downbeat,{
 "O...D.U.D.U.|A...D.U.D.U.",
 "A...D.U.D.U.|A.U.D.U.D.U.",
 "A...m.u.m.u.",
 "B...........|B...b.u.b...",
 "G...G.g.G.g.",
 "A.U.D.U.A.U.|A...A.U.DUDU",
 "O...........|D...D.U.O..."},
 {"D.O.","DUO."},"3/4"},
};
// What was written before 0.17, for the projects up to 0.15 that play these Parts. "part"
// is 0 to 6, or 7 for the first of the two fill endings.
struct Former{int style,part;const char* text;};
inline constexpr Former formerTexts[]={
{33,0,"P...1.2.1.2.|Q...1.2.K.2."},
{33,1,"D...1.2.D.U.|D...1.2.1.2."},
{33,6,"K...........|P...1.2.K..."},
{33,7,"1.2."},
};
inline constexpr const char* formerText(int style,int part){
 for(const auto& x:formerTexts)if(x.style==style&&x.part==part)return x.text;
 return nullptr;
}
}
