// Writes the preset files of all built-in styles, one for each:
//   node presets.cjs [folder with the data of the user]
//   Presets/Styles/<genre>/<name>.fstyle        the rhythm
//   Presets/Style sounds/<genre>/<name>.fpluck  its guitar
//   Presets/Default sounds/<number> <name>.fpluck  the 30 instruments
// The installers copy the three folders as they are, with the 101 styles from the MIDI
// library. The program itself does not have those, so it needs their files.
//
// The rhythms come from Styles.h, MoreStyles.h, Performances.bin and Local097.fbank, the guitars from
// StyleSounds.h. What was saved in the plugin on this computer goes first: "Save as
// default" for an instrument, and "Use this guitar" for a style. So a sound is tuned by
// ear in the plugin, and this script takes it over.
// "Sequence.exe presets Presets" compares it all with the program.
const fs=require('fs'),path=require('path');
const top=path.join(__dirname,'..'),user=process.argv[2]||path.join(process.env.APPDATA||'','Fanan/Strum Live');
const source=f=>fs.readFileSync(path.join(__dirname,'Source',f),'utf8').replace(/\r\n/g,'\n').replace(/\/\/.*$/gm,'');
const fail=text=>{throw Error(text)};
const need=(text,re,what)=>(text.match(re)||fail('not found: '+what));
const numbers=text=>text.split(',').map(x=>+x);
// ---- What the headers say
const enumOf=(file,name)=>need(source(file),new RegExp('enum '+name+'\\s*\\{([^}]*)\\}'),name)[1].split(',').map(x=>x.trim()).filter(x=>!/^\w*[cC]ount$|=/.test(x));
const arrayOf=(file,re,names)=>numbers(need(source(file),re,String(re))[1].replace(/[A-Za-z]\w*/g,x=>names&&x in names?names[x]:fail('unknown value '+x)));
const genres=[...need(source('Library.h'),/order=\{([\s\S]*?)\}\};/,'genres')[1].matchAll(/\{"([^"]+)",\{([\d,\s]+)/g)].map(m=>[m[1],numbers(m[2])]);
const legal=x=>x.replace(/["#@,;:<>*^|?\\/]/g,'').trim();
const tidy=x=>legal(x).slice(0,40).trim().replace(/[. ]+$/,'');
const shelf=id=>{for(;id>=0;id--)for(const [name,ids] of genres)if(ids.includes(id))return legal(name);fail('no genre')};
// ---- The rhythms. A page is {bars, feel, hits}, a hit [place, row, eleven values].
const steps=32,cells=256,hardest=95;
const spot=(bar,i)=>i<steps?bar*steps+i:4*steps+bar*steps+i-steps;
const gentle=(v,most)=>most<=hardest||v<=60?v:60+Math.trunc(((v-60)*(hardest-60)+Math.trunc((most-60)/2))/(most-60));
const tail=[255,155,300,65,315,110,150],rings=k=>k==0||k==1||k==2||k==4;
const meterOf=text=>text.split('/').map(Number);
function written(text,list){// the styles of a table in Styles.h
 const body=need(text,new RegExp('Style '+list+'\\[\\]=\\{([\\s\\S]*?)\\};'),list)[1];
 const item=/\{"([^"]+)",(\d+),(\d+),(\d),(\d+),(Downbeat|Backbeat|Even),\{([\s\S]*?)\},\s*\{([\s\S]*?)\}(?:,"([^"]+)")?\}/g;
 return [...body.matchAll(item)].map(m=>({name:m[1],bpm:+m[2],swing:+m[3],six:+m[4],ring:+m[5],feel:['Downbeat','Backbeat','Even'].indexOf(m[6]),
  part:[...m[7].matchAll(/"([^"]*)"/g)].map(x=>x[1]),fill:[...m[8].matchAll(/"([^"]*)"/g)].map(x=>x[1]),meter:meterOf(m[9]||'4/4')}));
}
function spell(c,layer,ring){
 const pick=Math.min(5000,Math.trunc(ring*6/5)),open=Math.min(5000,Math.max(2400,Math.trunc(ring*8/5))),short=Math.min(ring,420);
 const [Down,Up,Brush,Muted,Accent,Let,Slide]=[0,1,2,3,4,5,6],[All,Low,High,Bass,Alt]=[0,1,2,3,4];
 // Row, velocity, strings, decay, release, chance, round robin
 const table={D:[Down,102,All,ring],d:[Down,74,All,ring],U:[Up,86,All,ring],u:[Up,60,All,ring,255,85],A:[Accent,114,All,ring],B:[Brush,86,All,ring,300,100,0],b:[Brush,64,All,ring,300,100,0],
  O:[Down,100,All,open,500],o:[Brush,80,All,open,500,100,0],S:[Down,114,All,130,45],s:[Up,96,All,120,45],H:[Down,90,High,ring],h:[Down,70,High,ring],C:[Down,114,High,130,45],c:[Up,96,High,120,45],
  G:[Down,104,Low,140,55],g:[Down,80,Low,130,55],M:[Muted,96,All,9,65],m:[Muted,62,All,9,65,85],X:[Muted,88,High,9,65],x:[Muted,62,High,9,65,85],K:[Accent,86,High,short,90],k:[Accent,64,High,short,90],
  P:[Down,104,Bass,pick],p:[Down,78,Bass,pick],Q:[Down,98,Alt,pick],q:[Down,74,Alt,pick],T:[Slide,87,All,9,150],R:[Let,68,All,9,110]};
 const x=/[1-6]/.test(c)?[layer?Up:Down,86,5+(+c-1),pick]:table[c]||fail('unknown stroke '+c);
 return {row:x[0],velocity:x[1],zone:x[2],decay:x[3],release:x[4]??255,chance:x[5]??100,robin:x[6]??100};
}
// How hard each string is struck, by its place in the stroke. A fill plays with those of its Part.
const falls=[...need(source('Parts.h'),/strumFall\[strums\]\[places\]=\{([\s\S]*?)\};/,'strengths')[1].matchAll(/\{([^{}]*)\}/g)].map(m=>numbers(m[1]));
if(falls.length!=5||falls.some(x=>x.length!=4||x.some(v=>!(v>=0&&v<=100))))fail('the strengths were not understood');
const strengths=falls.flatMap((x,k)=>x.some(v=>v!=100)?[1<<k]:[]).reduce((a,b)=>a|b,0),strengthBytes=falls.flatMap(x=>x.some(v=>v!=100)?x:[]);
const accents=[[6,-4,2,-4],[-3,6,-4,6],[2,-1,1,-1]];
function* strokes(text){for(const [layer,line] of text.split('/').entries())if(line[0]!='~')for(const [bar,x] of line.split('|').entries())for(const [i,c] of [...x].entries())if(c!='.')yield {layer,bar,i,c}}
// The tunes for the picking roll behind them, as readTune in Parts.h.
function* tunes(text){for(const line of text.split('/'))if(line[0]=='~')for(let bar=0,i=0,k=1;k<line.length;k++){
 const c=line[k];if(c=='|'){bar++;i=0;continue}
 if(/[a-z]/i.test(c)){let n=1;for(let t=k+1;line[t]=='-'||line[t]=='|';t++)n+=line[t]=='-'?1:0;const loud=c<'a';yield {bar,i,tone:c.toLowerCase().charCodeAt(0)-97,force:loud?102:80,n}}
 i++}}
function fromText(s){
 const [over,under]=s.meter,size=over*steps/under,three=under>=8&&over%3==0&&over>=6;
 const beat=Math.max(1,Math.trunc(steps/under*(three?3:1)/2)),turn=Math.trunc((over/(three?3:1)+1)/2)*beat;
 const weigh=(n,i)=>Math.min(127,Math.max(1,n.velocity+accents[s.feel][Math.trunc(i/beat)%4]));
 let most=0;const take=(x,shift)=>{const n=spell(x.c,x.layer,s.ring);most=Math.max(most,weigh(n,x.i+shift))};
 for(const t of s.part)for(const x of strokes(t))take(x,0);
 for(const t of s.fill)for(const x of strokes(t))take(x,turn);
 for(const t of s.part)for(const x of tunes(t))most=Math.max(most,weigh({velocity:x.force},x.i));
 for(const t of s.fill)for(const x of tunes(t))most=Math.max(most,weigh({velocity:x.force},x.i+turn));
 const pages=[];
 for(let p=0;p<7;p++)for(const fill of [0,1]){
  const bars=fill?1:s.part[p].split('/')[0].split('|').length,at=new Map(),put=(x,bar,i)=>{const n=spell(x.c,x.layer,s.ring);if(i*2>=2*steps||bar>=bars)return;const place=spot(bar,i*2);
   at.set(n.row*cells+place,[place,n.row,[1,n.decay,n.release,gentle(weigh(n,i),most),n.robin,n.zone,n.chance,100,100,0,0]])};
  for(const x of strokes(s.part[p]))if(!fill||(x.bar==0&&x.i<turn))put(x,x.bar,x.i);
  if(fill)for(const x of strokes(s.fill[+(p==1||p==2||p==5)]))put(x,0,x.i+turn);
  for(const [place] of at.values())if(place%steps>=size&&size<=steps)fail(s.name+': a stroke behind the bar');
  const notes=new Map(),sing=(text,shift,end)=>{for(const x of tunes(text)){const i=x.i+shift;if(i*2>=2*steps||x.bar>=bars||i>=end)continue;const place=spot(x.bar,i*2),pitch=48+x.tone;
   notes.set(place*128+pitch,{at:place,pitch,velocity:gentle(weigh({velocity:x.force},i),most),length:Math.min(x.n*2,(end-i)*2,256)})}};
  sing(s.part[p],0,fill?turn:256);if(fill)sing(s.fill[+(p==1||p==2||p==5)],turn,256);
  pages.push({bars,feel:0,hits:[...at.values()],tones:[...notes.values()].sort((a,b)=>a.at-b.at||a.pitch-b.pitch)});
 }
 return {name:s.name,bpm:s.bpm,swing:s.swing,six:s.six,meter:s.meter,pages};
}
// Files with the magic word Fanan096 or Fanan097, as Library.h reads them.
function bank(file,count){
 const b=fs.readFileSync(file);let p=0;const byte=()=>b[p++],short=()=>{p+=2;return b.readInt16LE(p-2)},word=()=>{const e=b.indexOf(0,p),t=b.toString('utf8',p,e);p=e+1;return t};
 const now={Fanan096:false,Fanan097:true}[word()]??fail('no bank');if(short()!=count)fail('wrong number of styles');
 const all=[];
 for(let n=0;n<count;n++){
  const e={name:word()};word();const sign=word();e.bpm=short();e.swing=e.six=0;e.meter=now?meterOf(sign):[4,4];e.clips=[];
  for(let i=0;i<14;i++){const c={bars:byte(),feel:now?byte():0,hits:[]};for(let k=short();k>0;k--)c.hits.push({at:now?short():byte(),row:byte(),zone:byte(),velocity:byte(),ms:short()});e.clips.push(c)}
  all.push(e);
 }
 if(p!=b.length)fail('the bank is longer than it says');return all;
}
function straighten(e,shift){// Library::tidy
 for(const c of e.clips){
  const size=steps*c.bars,hits=[],taken=at=>hits.findIndex(h=>h.at==at);
  const put=(h,at)=>{h={...h,at};const up=at%4==2;if(up&&(h.row==0||h.row==4))h.row=1;else if(!up&&h.row==1)h.row=0;const same=taken(at);if(same<0)hits.push(h);else if(h.velocity>hits[same].velocity)hits[same]=h};
  for(const h of c.hits)h.at=(h.at+shift+size)%size;
  for(const h of c.hits)if(h.at%2==0)put(h,h.at);
  c.hits.sort((x,y)=>y.velocity-x.velocity);
  for(const h of c.hits)if(h.at%2){const step=h.at%4==1?-1:1;for(const at of [(h.at+step)%size,(h.at-step)%size])if(taken(at)<0){put(h,at);break}}
  c.hits=hits.sort((x,y)=>x.at-y.at);
 }
}
function fromClips(e){
 const most=Math.max(...e.clips.flatMap(c=>c.hits.map(h=>h.velocity)));
 return {name:e.name,bpm:e.bpm,swing:e.swing,six:e.six,meter:e.meter,
  pages:e.clips.map(c=>({bars:c.bars,feel:c.feel,hits:c.hits.map(h=>[h.at,h.row,[1,rings(h.row)?h.ms:9,tail[h.row],gentle(h.velocity,most),100,h.zone,100,100,100,0,0]])}))};
}
const first=source('Styles.h'),texts=written(first,'styles').map(fromText),georgian=written(first,'georgian');
if(texts.length!=30||georgian.length!=5)fail('Styles.h was not understood');
const embedded=bank(path.join(__dirname,'Art/Performances.bin'),25).map((e,i)=>{if(i<5)return fromText(georgian[i]);straighten(e,e.name=='Aegean Tide'?-2:0);return fromClips(e)});
const styles=[...texts,...embedded,...bank(path.join(top,'Local styles/Local097.fbank'),101).map(fromClips),...written(source('MoreStyles.h'),'moreStyles').map(fromText)];
// All of them have a genre, so none was overlooked. 91 is a copy of 90 and stands on no list.
if(genres.reduce((n,x)=>n+x[1].length,0)!=styles.length-1)fail('the genres and the styles do not agree');
// A number from 254 on has a 254 before it.
const numberOf=(b,p)=>b[p]==254?b.readInt16LE(p+1):b[p];
class Out{constructor(){this.all=[]}byte(...v){for(const x of v)this.all.push(x&255);return this}number(id){return id<254?this.byte(id):this.byte(254).short(id)}short(...v){for(const x of v)this.byte(x,x>>8);return this}int(x){return this.byte(x,x>>8,x>>16,x>>24)}text(t){return this.byte(...Buffer.from(t),0)}get data(){return Buffer.from(this.all)}}
function styleFile(id,s){// StyleFile::encode, with the number of the style after its name
 const o=new Out().int(0x32545346).text(tidy(s.name)).number(id).short(s.bpm).byte(s.swing,s.six,...s.meter);
 for(const [n,page] of s.pages.entries()){o.byte(page.bars).short(page.hits.length);for(const [at,row,v] of [...page.hits].sort((x,y)=>x[1]-y[1]||x[0]-y[0]))o.short(row*cells+at,...v);o.byte(0,page.feel);if(n%2)o.byte(0);else o.byte(strengths,...strengthBytes);const tones=page.tones||[];o.short(tones.length);for(const t of tones)o.int(t.at|t.pitch<<8|t.velocity<<15|t.length-1<<22)}
 return o.data;
}
// ---- The sounds
const models=[...need(source('Models.h'),/instruments\[\]=\{([\s\S]*?)\n\};/,'instruments')[1].matchAll(/\{"([^"]+)",(\w+),(std6|\{[^}]*\}),([^"}]*)(?:"(\w*)")?(?:,([\d.]+))?\}/g)]
 .map(m=>{const v=m[4].split(',').map(Number);return {name:m[1],type:m[2],count:m[3]=='std6'?6:m[3].split(',').length,pluck:v[5],drive:+(m[6]||0)}});
if(models.length!=30)fail('Models.h was not understood');
const wave=arrayOf('WaveTables.h',/layerDefault\(int i\)\{\s*constexpr int v\[wvCount\]=\{([^}]*)\}/),globals=30,edits=7,octaves=globals+6*edits,layerAt=octaves+6,controls=layerAt+wave.length;
function factory(g){
 const m=models[g],mag=m.type=='Mag',gut=m.type=='Gut',v=[18,gut?17:43,50,52,34,25,gut?31:58,Math.trunc(m.pluck*145),32,mag?31:43,61,6,50,mag?92:62,50,45,32,17,mag?88:3,47,Math.trunc(Math.min(100,m.drive*15)),16,77,61,100,100,0,70,20,0];
 for(let n=0;n<6;n++)v.push(0,0,80,30,65,Math.trunc(44*n/(m.count-1))-22,0);
 return [...v,0,0,0,0,0,0,...wave];
}
const pickOf=()=>{const c=arrayOf('Contact.h',/contactDefault\[\]=\{([^}]*)\}/,{Original:0});const hand=arrayOf('Hand.h',/handDefaults\[\]=\{([^}]*)\}/);
 return {side:0,bank:[0,2].map(kind=>({values:c.map((x,i)=>i==10?kind:x),hand:[...hand],takes:Array(8).fill(null)}))}};
const shapeMark=0x5352,attackMark=0x4741;
// The kinds of sound files since 0.7: what each one holds.
function readSound(b){
 const kind=b.length<8?-1:[0x33504c46,0x34504c46,0x35504c46,0x36504c46,0x37504c46,0x38504c46].indexOf(b.readInt32LE(0)),g=kind<0?-1:b.readInt32LE(4);if(g<0||g>29)return null;
 const values=factory(g),stored=kind?controls:octaves;let p=8;for(let i=0;i<stored;i++,p+=2)values[i]=b.readInt16LE(p);
 const pick=pickOf(),hands=kind>=3;let stage=null;
 if(kind>=2){pick.side=b[p++];for(const x of pick.bank){x.values=x.values.map(()=>{p+=2;return b.readInt16LE(p-2)});if(hands)x.hand=x.hand.map(()=>b[p++]);for(let j=0;j<8;j++)if(b[p++]){x.takes[j]=b.subarray(p,p+7680);p+=7680}}}
 // A release shape below 100 is at the very end, behind its mark. With Aggression both are
 // there behind another one, a byte each. SoundFile::check in Plugin.h reads the same.
 let shape=100,edge=0,end=b.length;
 if(kind&&(kind>=4||end==p+4)&&end>=p+4){const mark=b.readInt16LE(end-4);
  if(mark==shapeMark){end-=4;shape=b.readInt16LE(end+2);if(shape<0||shape>=100)return null}
  else if(mark==attackMark){end-=4;shape=b[end+2];edge=b[end+3]-100;if(shape>100||!edge||edge>100)return null}}
 if(kind>=4){stage=[];for(;p<end;p+=2)stage.push(b.readInt16LE(p))}
 return p==end?{g,values,pick,stage,shape,edge}:null;
}
// The level in dB is only written if there is one.
function wholeSound(g,values,pick,stage,level,shape=100,edge=0){
 const o=new Out().int(level?0x38504c46:0x37504c46).int(g).short(...values).byte(pick.side);
 for(const x of pick.bank){o.short(...x.values).byte(...x.hand);for(const t of x.takes)if(t)o.byte(1,...t);else o.byte(0)}
 o.short(...stage,...(level?[level]:[]));
 return (edge?o.short(attackMark).byte(shape,edge+100):shape<100?o.short(shapeMark,shape):o).data;
}
const load=file=>fs.existsSync(file)?fs.readFileSync(file):null;
const soundName=g=>String(g+1).padStart(2,'0')+' '+models[g].name+'.fpluck';
const report={instruments:[],guitars:[],rhythms:[],unread:[]};
const defaults=models.map((m,g)=>{
 const own=load(path.join(user,'Default sounds',soundName(g))),x=own&&readSound(own);
 if(x&&x.g==g&&!x.stage){report.instruments.push(m.name);return {file:own,...x}}
 if(own)report.unread.push('Default sounds/'+soundName(g));
 const values=factory(g);return {g,values,pick:pickOf(),file:new Out().int(0x34504c46).int(g).short(...values).data};
});
// The scenes of StyleSounds.h, on top of the usual setting of the knobs and effects.
const units={OnKnobs:['StyleSounds.h','StageKnob'],OnReverb:['Reverb.h','ReverbControl'],OnDelay:['Delay.h','DelayControl'],OnMod:['Modulation.h','ModControl'],OnCab:['Cabinet.h','CabControl']};
for(const x in units)units[x]=enumOf(...units[x]);
const usual={OnKnobs:arrayOf('Parts.h',/initKnob\[\]=\{([^}]*)\}/)};
for(const [x,file,name] of [['OnReverb','Reverb.h','reverb'],['OnDelay','Delay.h','delay'],['OnMod','Modulation.h','mod'],['OnCab','Cabinet.h','cab']])usual[x]=arrayOf(file,new RegExp(name+'Default\\(int i\\)\\{constexpr int v\\[\\w+\\]=\\{([^}]*)\\}'));
for(const x in units)if(units[x].length!=usual[x].length)fail(x+' has '+units[x].length+' names and '+usual[x].length+' values');
const sounds=source('StyleSounds.h'),sceneNames=enumOf('StyleSounds.h','Scene');
const scenes=(()=>{// The lists between the outer brackets, one for each scene.
 const text=need(sounds,/all=\{\{([\s\S]*?)\}\};\n return all/,'scenes')[1];const all=[];let depth=0,from=0;
 for(let i=0;i<text.length;i++)if(text[i]=='{'&&depth++==0)from=i;else if(text[i]=='}'&&--depth==0)all.push([...text.slice(from,i+1).matchAll(/\{(\w+),(\w+),(-?\d+)\}/g)].map(m=>[m[1],m[2],+m[3]]));
 return all;
})();
if(scenes.length!=sceneNames.length)fail('StyleSounds.h was not understood');
const chosen=new Map([...need(sounds,/styleGuitars\[\]=\{([\s\S]*?)\};/,'guitars')[1].matchAll(/\{(\d+),(\d+),(\w+)\}/g)].map(m=>[+m[1],[+m[2],sceneNames.indexOf(m[3])]]));
// What trims.cjs found for the style, on top of its scene.
const trims=new Map([...source('StyleTrims.h').matchAll(/\{(\d+),(-?\d+),(-?\d+)\}/g)].map(m=>[+m[1],{level:+m[2],presence:+m[3]}]));
// Parts that pick single strings from start to end go to the picking roll, with the notes
// those strings have over a C chord. Pattern::picked, write and shorten do the same.
const stringTones=(()=>{const all=[...need(source('Picked.h'),/stringTones\[2\]\[modelCount\]\[pickedZones\]=\{([\s\S]*?)\}\};\n/,'tones of the strings')[1].matchAll(/\{((?:\d+,){7}\d+)\}?/g)].map(m=>numbers(m[1]));if(all.length!=2*models.length)fail('the tones of the strings were not understood');return [all.slice(0,models.length),all.slice(models.length)]})();
function sing(id,s){
 const [g,scene]=chosen.get(id)||fail('no guitar for style '+id),cab=(name)=>{const i=units.OnCab.indexOf(name),x=scenes[scene].filter(x=>x[0]=='OnCab'&&x[1]==name).pop();return x?x[2]:usual.OnCab[i]};
 const tones=stringTones[cab('CbOn')&&cab('CbPower')?1:0][g],size=s.meter[0]*steps/s.meter[1],lone=([,row,v])=>(row<3||row==4)&&v[5]>=3,parts=[];
 for(let p=0;p<7;p++){
  const main=s.pages[2*p].hits;if(!main.length||!main.every(h=>lone(h)&&h[2][6]>=100)||main.filter(h=>h[2][5]>=5).length*10<main.length*3)continue;
  parts.push(p);
  for(const page of [s.pages[2*p],s.pages[2*p+1]]){
   if(page.tones?.length)fail(s.name+': a tune behind single strings');
   const notes=new Map(),whole=page.bars*size,start=at=>page.bars>4?at:(at>>5)%4*size+at%32+(at>=128?32:0);
   for(const [at,,v] of page.hits.filter(lone)){const pitch=tones[v[5]-3],same=notes.get(at*128+pitch);if(!same||same.velocity<v[3])notes.set(at*128+pitch,{at,pitch,velocity:v[3],length:Math.max(1,Math.min(256,Math.trunc((v[1]*s.bpm+3750)/7500)))})}
   if(notes.size>256)fail(s.name+': too many notes');
   page.hits=page.hits.filter(h=>!lone(h));page.tones=[...notes.values()].sort((a,b)=>a.at-b.at||a.pitch-b.pitch);
   for(const t of page.tones){t.length=Math.min(t.length,whole);for(const o of page.tones)if(o.pitch==t.pitch){const gap=(start(o.at)-start(t.at)+whole)%whole;if(gap>0)t.length=Math.min(t.length,gap)}}
  }
 }
 return parts.length;
}
report.sung=styles.reduce((n,s,id)=>n+sing(id,s),0);
function guitar(id,place){
 const own=load(path.join(user,'Style sounds',place+'.fpluck')),x=own&&readSound(own);if(x&&x.stage){report.guitars.push(styles[id].name);return own}
 if(own)report.unread.push('Style sounds/'+place.replace(/\\/g,'/')+'.fpluck');
 const [g,scene]=chosen.get(id)||fail('no guitar for style '+id),stage=Object.fromEntries(Object.entries(usual).map(([k,v])=>[k,[...v]]));
 for(const [unit,control,value] of scenes[scene]){const i=units[unit].indexOf(control);if(i<0)fail('unknown control '+control);stage[unit][i]=value}
 const trim=trims.get(id)||fail('no trim for style '+id),bright=units.OnKnobs.indexOf('KnPresence');stage.OnKnobs[bright]=Math.max(0,Math.min(100,stage.OnKnobs[bright]+trim.presence));
 stage.OnKnobs.splice(units.OnKnobs.indexOf('KnSwing'),1);
 return wholeSound(g,defaults[g].values,defaults[g].pick,Object.values(stage).flat(),trim.level,defaults[g].shape,defaults[g].edge);
}
// The rhythm as it was saved over in the plugin, or as it is in the source.
function rhythm(id,place){
 const own=load(path.join(user,'Styles',place+'.fstyle')),end=own?own.indexOf(0,4):-1;
 if(end>0&&own.readInt32LE(0)==0x32545346&&own.toString('utf8',4,end)==tidy(styles[id].name)&&numberOf(own,end+1)==id){report.rhythms.push(styles[id].name);return own}
 return styleFile(id,styles[id]);
}
// ---- Out with it. Only the three folders are replaced.
const folder='Presets',used=new Set(),files=new Map();
{
 for(let id=0;id<styles.length;id++){
  const place=path.join(shelf(id),tidy(styles[id].name));if(used.has(place.toLowerCase()))fail('two styles named '+place);used.add(place.toLowerCase());
  files.set(path.join('Styles',place+'.fstyle'),rhythm(id,place));files.set(path.join('Style sounds',place+'.fpluck'),guitar(id,place));
 }
 defaults.forEach((x,g)=>files.set(path.join('Default sounds',soundName(g)),x.file));
 for(const kind of ['Styles','Style sounds','Default sounds'])fs.rmSync(path.join(top,folder,kind),{recursive:true,force:true});
 for(const [name,data] of files){const file=path.join(top,folder,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,data)}
 console.log(`${folder}: ${styles.length} styles with their guitars and ${defaults.length} instruments, ${[...files.values()].reduce((n,x)=>n+x.length,0)} bytes`);
}
// For Sequence.exe on a computer without what was saved here.
fs.writeFileSync(path.join(__dirname,'Saved rhythms.txt'),report.rhythms.map(x=>x+'\n').join(''));
console.log('Parts in the picking roll: '+report.sung);
console.log('Instruments as saved on this computer: '+(report.instruments.join(', ')||'none'));
console.log('Guitars saved for a style: '+(report.guitars.join(', ')||'none'));
console.log('Rhythms saved for a style: '+(report.rhythms.join(', ')||'none'));
if(report.unread.length)console.log('NOT UNDERSTOOD, so the original is used instead: '+report.unread.join(', '));
