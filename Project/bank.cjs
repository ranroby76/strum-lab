// Makes the private style bank from the original MIDI files:
//   node bank.cjs [folder with "Factory" and "Factory Electric"] [output file]
// Every file is one Part, "Name 120-bpm A.mid", A to G. The order of the styles is
// the one of the first bank, because projects refer to styles by their number.
const fs=require('fs'),path=require('path');
const from=process.argv[2]||path.join(__dirname,'../assets/MIDI Library'),to=process.argv[3]||path.join(__dirname,'../Local styles/Local097.fbank');
const order=`Bluegrass Basics|Country Farm Jam|Country Funk|Country Pickin|Country Shuffle|Folk Arp|Folk Pop|Folk Rock|Folk Swing|Hip Hop 1|Hip Hop 2|Hip Hop 3|Hip Hop Swing|Jazz Bossa Nova|Jazz Bossa Nova 2|Jazz Swing|Latin|Simple Swing|Pop Arp 1|Pop Arp 2|Pop Arp 3|Pop Arp 4|Pop Traffic Arp|Pop Indie 1|Pop Indie 2|Pop Indie 3|Pop Indie 4|Pop Them vs Us|Pop 16th Strums|Pop Simple 1|Pop Simple 2|Pop Simple 3|Pop Simple 4|Pop Offbeat|Pop Pocket|Pop Two Step|Pop Two Step Half-Speed|Pop Flamingos|Pop Ballad|Pop Daisy|Pop Landslide|Pop Sheeran|Pop Slow Morning|Pop Alternative 1|Pop Alternative 2|Pop Surf Rock|Pop Johannesburg 1|Pop Johannesburg 2|Pop Simple 3 Swing|Pop Smooth Shuffle|Pop Triplet|Pop Tuplet|Kids TV Show Shuffle|Pop Fast|Pop Fast Tap|Pop Upbeat 1|Pop Upbeat 2|Heeyaa|RNB 1|RNB 2|RNB 3|RNB 4 Shuffle|RNB|Blues|County Blues 6-8|Texas shuffle|Backstage Jam|Busy Funk|House Funk|Tuner Funk|World|Chorus Mood 3-8|Mellow Groove 12-8|Mellow Mood 12-8|Dreamer|Eclectic|Soft Rock|Twelves Of Rock|Rock 1|Rock 2|Teen Rock|Young Rock|Fast Light Rock|Crunchy Gerry|Dirty Meal|Ferdinand|Hard Rock Day|Static|Djent 1|Djent 2|Metal 1|Metal 2|Metal 3 Double-Time|Black Metal 1|Black Metal 2|Death Metal 1|Death Metal 2|Doom Metal 1|Doom Metal 2|Thrash Metal 1|Thrash Metal 2`.split('|');
function midi(file){
 const b=fs.readFileSync(file);let p=0;const u=n=>{p+=n;return b.readUIntBE(p-n,n)};
 if(b.toString('latin1',0,4)!='MThd')throw Error('not a MIDI file: '+file);
 p=4;const head=u(4);u(2);const tracks=u(2),div=u(2),notes=[];p=8+head;
 for(let t=0;t<tracks&&p<b.length;t++){
  const id=b.toString('latin1',p,p+4);p+=4;const len=u(4),end=p+len;let at=0,run=0;const on={};
  const v=()=>{let x=0,c;do{c=b[p++];x=x<<7|c&127}while(c&128);return x};
  while(id=='MTrk'&&p<end){
   at+=v();let s=b[p];if(s&128)p++;else s=run;
   if(s==255){p++;const l=v();p+=l}else if(s==240||s==247){const l=v();p+=l}
   else{run=s;const k=s>>4,a=b[p++],c=k==12||k==13?0:b[p++];
    if(k==9&&c){const n={t:at/div,n:a,vel:c,len:0};notes.push(n);(on[a]??=[]).push(n)}
    else if(k==8||k==9){const n=(on[a]||[]).shift();if(n)n.len=at/div-n.t}}
  }p=end;
 }
 return notes.sort((x,y)=>x.t-y.t||x.n-y.n);
}
// Keys: C down, D up, C# low mute, F# and G# mutes, A# release, D# alternate bass,
// the others one string each. A few files have them four octaves lower.
const D=0,U=1,B=2,M=3,A=4,R=5,keys={72:[D,0],74:[U,0],73:[M,1],78:[M,0],80:[M,0],82:[R,0],75:[D,4],76:[D,10],77:[D,9],79:[D,8],81:[U,7],83:[U,6],84:[U,5]};
// Where the eight steps of a beat are played. Has to agree with stepDelay().
const warp=feel=>{const w=[];for(let x=0;x<=8;x++){
 if(feel==255)w.push([0,1.6,2.4,3.2,4.8,5.6,6.4,7.2,8][x]/8);
 else{const six=feel>=128,s=feel?six?feel-128:feel-1:0,r=.5+.0025*s,span=six?4:8,h=span/2,q=x%span,o=x-q;w.push((o+(q<=h?q*2*r:span*r+(q-h)*2*(1-r)))/8)}}return w};
const feels=[0,255];for(let s=16;s<=75;s++)feels.push(s+1,s+128);const warps=new Map(feels.map(f=>[f,warp(f)]));
// A hit costs its squared distance, and a little more off the sixteenths.
const nearest=(t,w)=>{let best=[9,0];const b=Math.floor(t),f=t-b;for(let x=0;x<=8;x++){const c=(f-w[x])**2+(x%2?.0009:0);if(c<best[0])best=[c,b*8+x]}return best};
const cost=(notes,feel)=>notes.reduce((s,n)=>s+nearest(n.t,warps.get(feel))[0],0)/notes.length;
function feelOf(notes){
 const plain=cost(notes,0);let best=[plain,0];for(const f of feels){const c=cost(notes,f);if(c<best[0]-1e-9)best=[c,f]}
 // Swing has to explain far more than human timing does, and on several hits.
 const w=warps.get(best[1]),moved=notes.map(n=>nearest(n.t,w)[1]%8).filter(x=>Math.abs(w[x]-x/8)>.02);
 if(best[1]==255&&(new Set(moved).size<3||moved.length<8||best[0]>.3*plain))return 0;
 return plain>.0004&&best[0]<.5*plain&&moved.length>=3?best[1]:0;
}
const sum={strokes:0,kept:0,err:[],bars:{},feel:{},padded:[],cut:[],dropped:0};
function convert(notes,meter,bpm,name){
 notes=notes.map(n=>({...n,n:n.n<72?n.n+48:n.n})).filter(n=>keys[n.n]);sum.strokes+=notes.length;
 const size=meter[0]*32/meter[1],swings=meter[1]==4,feel=swings?feelOf(notes):0,w=warps.get(feel);
 for(const n of notes){n.at=swings?nearest(n.t,w)[1]:Math.round(n.t*8);const x=swings?Math.floor(n.at/8)+w[n.at%8]:n.at/8;sum.err.push(Math.abs(n.t-x)*60000/bpm)}
 let bars=Math.floor(Math.max(...notes.map(n=>n.at))/size)+1;
 // A last hit on the next downbeat is an early first one.
 if(bars>1&&notes.every(n=>n.at<=(bars-1)*size)&&[1,2,4,8,16].includes(bars-1)){--bars;for(const n of notes)if(n.at==bars*size)n.at=0}
 let all=Array.from({length:bars},()=>[]);
 for(const n of notes)all[Math.floor(n.at/size)].push({at:n.at%size,key:keys[n.n],vel:n.vel,ms:Math.min(5000,Math.max(1,Math.round(n.len*60000/bpm)))});
 const like=(a,b,exact)=>{const k=x=>x.map(h=>h.at+':'+h.key).sort().join();if(k(a)!=k(b))return false;if(!exact)return true;return a.every((h,i)=>Math.abs(h.vel-b[i].vel)<=6)};
 const target=[1,2,4,8,16,32].find(n=>n>=all.length);if(target!=all.length)sum.padded.push(name+' '+all.length);
 for(let i=all.length;i<target;i++)all.push(all[i-target/2].map(h=>({...h})));
 while(all.length>1){const h=all.length/2;if(!all.slice(h).every((b,i)=>like(b,all[i],all.length<=8)))break;all=all.slice(0,h)}
 if(all.length>8){sum.cut.push(name+' '+all.length);all=all.slice(0,8)}
 // One hit for each step and row. Strings struck together share out the rows.
 const place=bar=>{const used=new Map(),out=[];for(const h of bar.sort((a,b)=>a.at-b.at||b.vel-a.vel)){
  const rows=h.key[1]>3?[h.key[0],h.key[0]^1,B,A]:[h.key[0]];const row=rows.find(r=>!used.has(h.at*8+r));if(row===undefined){sum.dropped++;continue}
  used.set(h.at*8+row,1);out.push({at:h.at,row,zone:h.key[1],vel:h.vel,ms:h.ms})}return out};
 return{feel,bars:all.map(place),size};
}
const files=new Map();for(const d of fs.readdirSync(from))for(const f of fs.readdirSync(path.join(from,d))){const m=f.match(/^(.*) (\d+)-bpm ([A-G])\.mid$/);if(m)files.set(m[1].replace('Trash','Thrash')+'|'+m[3],[path.join(from,d,f),+m[2]])}
const out=[],byte=x=>out.push(Buffer.from([x])),short=x=>{const b=Buffer.alloc(2);b.writeInt16LE(x);out.push(b)},text=x=>out.push(Buffer.from(x+'\0','utf8'));
const same=(a,b)=>a.length==b.length&&a.every((h,i)=>h.at==b[i].at&&h.row==b[i].row&&h.zone==b[i].zone);
text('Fanan097');short(order.length);
for(const name of order){
 const sign=name.match(/ (\d+)-(\d+)$/),meter=sign?[+sign[1],+sign[2]]:[4,4],title=name.replace(/ \d+-\d+$/,'').replace('shuffle','Shuffle');
 const list=[...'ABCDEFG'].map(k=>{const f=files.get(name+'|'+k);if(!f)throw Error('missing '+name+' '+k);return f}),bpm=list[0][1];
 const parts=list.map((f,i)=>convert(midi(f[0]),meter,bpm,title+' '+'ABCDEFG'[i]));
 text(title);text('Local');text(meter.join('/'));short(bpm);
 parts.forEach((p,i)=>{
  // The fill is the closing bar of the Part if it says something new, or else the
  // busiest closing bar among the other Parts with the same feel.
  const last=p.bars.at(-1);let fill=last;
  if(p.bars.length==1||!last.length||p.bars.slice(0,-1).some(b=>same(b,last))){
   const others=parts.filter((o,j)=>j!=i&&o.feel==p.feel).map(o=>o.bars.at(-1)).filter(b=>b.length&&!p.bars.some(x=>same(x,b))).sort((a,b)=>b.length-a.length);
   fill=others[0]||(last.length?last:p.bars.find(b=>b.length));
  }
  sum.bars[p.bars.length]=(sum.bars[p.bars.length]||0)+1;sum.feel[p.feel]=(sum.feel[p.feel]||0)+1;
  for(const bars of [p.bars,[fill]]){
   byte(bars.length);byte(p.feel);short(bars.reduce((n,b)=>n+b.length,0));
   bars.forEach((b,n)=>b.forEach(h=>{short(h.at<32?n*32+h.at:128+n*32+h.at-32);byte(h.row);byte(h.zone);byte(h.vel);short(h.ms)}));
  }
 });
 if(process.argv.includes('-v'))console.log(title.padEnd(24),meter.join('/').padEnd(5),String(bpm).padStart(3),'bars',parts.map(p=>p.bars.length).join(''),'feel',parts.map(p=>p.feel).join(' '));
}
fs.mkdirSync(path.dirname(to),{recursive:true});fs.writeFileSync(to,Buffer.concat(out));
sum.err.sort((a,b)=>a-b);const q=x=>sum.err[Math.floor(x*(sum.err.length-1))].toFixed(1);
console.log(order.length+' styles,',sum.strokes,'strokes,',sum.dropped,'dropped. Off the grid, ms: median',q(.5),'90 %',q(.9),'99 %',q(.99));
console.log('Parts by bars',sum.bars,'\npadded',sum.padded.join(', '),'\ncut',sum.cut.join(', '));
