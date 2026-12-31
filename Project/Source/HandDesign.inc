// Hand view occupies the same four panels as the contact editor.
auto& h=b.hand;
const int kind=h[HKind];
title("H A N D   P E R C U S S I O N",1060,196,264,1364,gold);
bankKeys();
title("S T R I K E",1050,276,104,1178,gold);
title("R E S P O N S E",1050,402,135,1188,blue);
for(int i=0;i<10;i++){
 drawKnob(g,bankX(i),bankY(i),float(h[i]-handMin(i))/(100-handMin(i)),i<5?gold:blue,
  String(h[i])+(i==HLength?" ms":"%"),handNames[i],18,138);
}
title("S T R I N G",1050,528,110,1178,mint);
patchKnob(g,sel,Palm,bankX(10),bankY(10),mint,138);patchKnob(g,sel,Fret,bankX(11),bankY(11),mint,138);
text("Palm and fret noise apply to both banks.",1470,512,394,70,muted,18);
key("Layer",1062,643,137,52,!h[HTap]);key("Tap only",1208,643,143,52,h[HTap]);
text(h[HImpact]==0?"Raise Impact or choose a gesture":h[HTap]?"Hits the body without restriking strings":"Adds one impact to each stroke",1364,642,498,54,h[HImpact]==0?gold:muted,19);
// Concentric rosette and strings with the course count of the active model.
{
 Graphics::ScopedSaveState save(g);
 g.reduceClipRegion(627,181,390,175);
 g.addTransform(AffineTransform::translation(0.f,36.f));
 g.setGradientFill(ColourGradient(Colour(0xff986039),812,100,Colour(0xff160e0b),880,379,true));
 g.fillRect(627,109,390,247);
 for(int x=627;x<1017;x+=4)line(x,109,x+11,357,Colours::black.withAlpha(.05f+.035f*std::sin(float(x))),1.2f);
 for(int r=126;r>=90;r-=3){
  g.setColour(r%2?Colour(0xff48200e):gold.withAlpha(.65f));
  g.drawEllipse(float(823-r),float(238-r),2.f*r,2.f*r,r%3?1.f:2.f);
 }
 g.setColour(Colour(0xff0e0c0c));g.fillEllipse(731,146,184,184);
 for(int i=0;i<n;i++){
  int y=236+(2*i+1-n)*12;line(623,y+3,1021,y+3,Colours::black.withAlpha(.65f),4);
  line(623,y,1021,y,gold.withAlpha(.84f),3.8f-.40f*i);
  line(623,y-1,1021,y-1,white.withAlpha(.63f));
 }
 for(int j=0;j<3;j++){
  const float rad=9.f+j*(6.f+.14f*h[HImpact]);
  g.setColour(blue.withAlpha(1.f-.28f*j));g.drawEllipse(822-rad,236-rad,2*rad,2*rad,2.f);
 }
 g.setColour(white);g.fillEllipse(817,231,10,10);
}
text(gestures[kind],640,363,364,44,white,28);
text("G E S T U R E S",642,408,360,28,gold,15);
for(int i=0;i<8;i++)key(gestures[i],644+(i%2)*184,451+(i/2)*65,173,54,kind==i,false,19);
title("I M P A C T   W A V E F O R M",53,784,292,630,gold);
text("Before body and effects",637,778,271,46,muted,17);
key("Hand only",919,777,148,46,false,true);
key(h[HTap]?"Play hit":"Strum",1080,777,152,46,true);
box(53,840,1182,227,ink,ink);
for(int j=0;j<=10;j++){
 int x=plotX+j*plotW/10;
 line(x,854,x,1026,Colour(0xff2a404d));text(j==10?"100 ms":String(j*10),x-33,1029,66,29,muted,15);
}
line(plotX,940,plotX+plotW,940,stroke);
dsp::HandVoice voice;Params params;params.read(s.patches[sel]);
voice.start(h,m,params,48000,.85,h[HImpact]*.01,113u);
for(int i=0,j=0;i<plotW;i++){
 double lo=0,hi=0;
 for(;j<(i+1)*4800/plotW;++j){const double sample=voice.tick();lo=std::min(lo,sample);hi=std::max(hi,sample);}
 if(hi>0||lo<0)line(plotX+i,940-roundToInt(std::min(82.,hi*480)),plotX+i,941+roundToInt(std::min(82.,-lo*480)),i<plotW/6?gold:blue,1.35f);
}
text("One stroke   /   "+String(h[HLength])+" ms   /   "+String(instruments[sel].name),55,1082,686,40,muted,18,Justification::centredLeft);
text("Body feed   "+String(h[HFeed])+"%",858,1082,368,40,blue,19,Justification::centredRight);
title("S T R U M   R O L L",1303,784,205,1858,gold);
text("Impact",1305,840,550,40,gold,23,Justification::centredLeft);
text("Scale the hand sound on each hit.",1305,883,550,36,white,20,Justification::centredLeft);
text("Right-click a bar for a tap without a strum.",1305,921,550,34,muted,18,Justification::centredLeft);
line(1305,973,1856,973,stroke);
text("Damp",1305,988,550,40,blue,23,Justification::centredLeft);
text("Shorten the selected strings on that hit.",1305,1031,550,36,white,20,Justification::centredLeft);
text("Use Tap only with zero damping to let notes ring.",1305,1069,550,34,muted,18,Justification::centredLeft);
text("Choose a gesture to load its settings. Drag vertically to edit. Double-click a knob to reset. A and B store the pick and hand together.",42,1159,1510,32,blue,17,Justification::centredLeft);
text("STRUM LAB   " JucePlugin_VersionString,1590,1159,275,32,gold,17,Justification::centredRight);
