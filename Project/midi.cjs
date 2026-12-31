// Eight 4/4 bars. Separate named MIDI tracks, channel 1 on both.
const fs=require('fs'),out=process.argv[2]||'Fanan_Live.mid',ticks=480,bar=ticks*4
function num(n,w){let b=Buffer.alloc(w);b.writeUIntBE(n,0,w);return b}
function block(type,data){return Buffer.concat([Buffer.from(type),num(data.length,4),data])}
function delta(n){let v=[n&127];while(n>>=7)v.unshift(128|(n&127));return v}
function track(name,notes,tempo=false){
 const events=[[0,0,[255,3,name.length,...Buffer.from(name)]]]
 if(tempo)events.push([0,0,[255,81,3,7,161,32]],[0,0,[255,88,4,4,2,24,8]])
 for(let [t,k,d] of notes)events.push([t,2,[144,k,98]],[t+d,1,[128,k,0]])
 events.push([bar*8,4,[255,47,0]])
 let last=0,bytes=[]
 for(let [t,,msg] of events.sort((a,b)=>a[0]-b[0]||a[1]-b[1])){
 bytes.push(...delta(t-last),...msg);last=t}
 return block('MTrk',Buffer.from(bytes))
}
// Chords start at key 48, Parts play from 36 to 47.
const chord=[[57],[57,60,64],[53,57,60,64],[55,59,62,65],[52,55,60],[50,53,57],[52,56,59,62],[57,60,64]].map(a=>a.map(k=>k+12))
const keys=[36,38,41,43,40,45,38,36]
const p=keys.map((key,i)=>[bar*i,key,120])
p.push([3*bar+2*ticks,42,400],[6*bar+ticks*2,42,400])
const c=chord.flatMap((a,i)=>a.map((key,k)=>[bar*i,key,bar-60-k*8]))
fs.writeFileSync(out,Buffer.concat([block('MThd',Buffer.concat([num(1,2),num(2,2),num(ticks,2)])),track('Fanan - Parts and fills',p,true),track('Fanan - Chords',c)]))
