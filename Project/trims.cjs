// Works out the level and the Presence of every built-in style, so that they are equally
// loud and none is much harsher or duller than its genre:
//   node trims.cjs            writes Source/StyleTrims.h
// It plays each style with its guitar from Presets/Style sounds through Sequence.exe, over
// C, Am, F and G at Note balance Half, and measures the loudness as broadcasters do. The
// trims in use are taken out first, so it can be run again at any time. Afterwards run
// presets.cjs and build.
const fs=require('fs'),path=require('path'),os=require('os'),{execFileSync,spawn}=require('child_process');
const top=path.join(__dirname,'..'),exe=path.join(top,'build/Release/Sequence.exe'),header=path.join(__dirname,'Source/StyleTrims.h');
const wholeKind=0x37504c46,levelKind=0x38504c46,rate=48000,aim=-20,highest=-2;
const inUse=new Map(fs.existsSync(header)?[...fs.readFileSync(header,'utf8').matchAll(/\{(\d+),(-?\d+),(-?\d+)\}/g)].map(m=>[+m[1],{level:+m[2],presence:+m[3]}]):[]);
// The Performance knobs are the first values behind the pick design, and Presence is the
// sixth of them. The values around the instrument are counted from the end of the file.
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),mean=a=>a.reduce((x,y)=>x+y,0)/a.length;
const values=()=>{// How many values stand around an instrument, without the level.
 const text=f=>fs.readFileSync(path.join(__dirname,'Source',f),'utf8');
 const count=(file,name)=>{const list=text(file).match(new RegExp('enum '+name+'\\s*\\{([^}]*)\\}'))[1].split(',').map(x=>x.trim());return list.findIndex(x=>/[cC]ount$/.test(x))};
 return 7+count('Reverb.h','ReverbControl')+count('Delay.h','DelayControl')+count('Modulation.h','ModControl')+count('Cabinet.h','CabControl')};
function styles(){const all=[];for(const genre of fs.readdirSync(path.join(top,'Presets/Styles')))for(const f of fs.readdirSync(path.join(top,'Presets/Styles',genre))){
 const b=fs.readFileSync(path.join(top,'Presets/Styles',genre,f)),name=f.replace(/\.fstyle$/,''),at=b.indexOf(0,4)+1;all.push({id:b[at]==254?b.readInt16LE(at+1):b[at],name,genre,sound:path.join(top,'Presets/Style sounds',genre,name+'.fpluck')})}
 return all.sort((a,b)=>a.id-b.id)}
// The sound of a style without its trims.
function plain(x,to){
 let b=fs.readFileSync(x.sound);const kind=b.readInt32LE(0);if(kind!=wholeKind&&kind!=levelKind)throw Error('no guitar of a style: '+x.sound);
 // A release shape below 100 stands behind everything else, and so does Aggression.
 const shaped=[0x5352,0x4741].includes(b.readInt16LE(b.length-4)),shape=b.subarray(b.length-4);if(shaped)b=b.subarray(0,b.length-4);
 if(kind==levelKind){b=Buffer.from(b.subarray(0,b.length-2));b.writeInt32LE(wholeKind,0)}
 const at=b.length-2*values()+2*5,now=inUse.get(x.id);if(now)b.writeInt16LE(clamp(b.readInt16LE(at)-now.presence,0,100),at);
 fs.writeFileSync(to,shaped?Buffer.concat([b,shape]):b);return b.readInt16LE(at)}
function play(x,dir){const sound=path.join(dir,x.id+'.fpluck'),raw=path.join(dir,x.id+'.raw'),presence=plain(x,sound);execFileSync(exe,['render',raw,sound,String(x.id),'8','1']);
 const b=fs.readFileSync(raw);return {presence,d:new Float32Array(b.buffer.slice(b.byteOffset,b.byteOffset+b.length))}}
// Loudness after ITU-R BS.1770 with its two gates, the peak, and the share of 2 to 5 kHz.
const weight=[[1.53512485958697,-2.69169619938638,1.19839281085285,-1.69065929318241,.73248077421585],[1,-2,1,-1.99004745483398,.99007225036621]];
function measure(d){
 const n=d.length/2,z=new Float64Array(8),hop=rate/10,parts=[];let sum=0,peak=0;
 for(let t=0;t<n;t++){for(let c=0;c<2;c++){let x=d[2*t+c];peak=Math.max(peak,Math.abs(x));for(let k=0;k<2;k++){const q=weight[k],w=k*4+c*2,y=q[0]*x+z[w];z[w]=q[1]*x-q[3]*y+z[w+1];z[w+1]=q[2]*x-q[4]*y;x=y}sum+=x*x}if((t+1)%hop==0){parts.push(sum/hop);sum=0}}
 const loud=a=>-.691+10*Math.log10(mean(a)+1e-12);let blocks=[];for(let k=0;k+4<=parts.length;k++)blocks.push(mean(parts.slice(k,k+4)));
 blocks=blocks.filter(x=>loud([x])>-70);const gate=loud(blocks)-10;blocks=blocks.filter(x=>loud([x])>gate);
 // Four poles on each side of the range.
 const biquad=(high,f,q)=>{const w=2*Math.PI*f/rate,c=Math.cos(w),a=Math.sin(w)/(2*q),s=high?-1:1,m=(1-s*c)/2;return [m/(1+a),s*2*m/(1+a),m/(1+a),-2*c/(1+a),(1-a)/(1+a)]};
 const range=[biquad(true,2000,.54),biquad(true,2000,1.31),biquad(false,5000,.54),biquad(false,5000,1.31)],s=new Float64Array(8);let all=0,sharp=0;
 for(let t=0;t<n;t++){let x=.5*(d[2*t]+d[2*t+1]);all+=x*x;range.forEach((q,k)=>{const y=q[0]*x+s[2*k];s[2*k]=q[1]*x-q[3]*y+s[2*k+1];s[2*k+1]=q[2]*x-q[4]*y;x=y});sharp+=x*x}
 return {loud:loud(blocks),peak:20*Math.log10(peak),sharp:10*Math.log10((sharp+1e-12)/(all+1e-12))}}
// What Presence does behind the instrument, as in Live::processBlock.
const air=v=>10**((v-50)*.008)-1;
function brighten(d,from,to){const k=1-Math.exp(-16336/rate),low=[0,0],a=(1+air(to))/(1+air(from))-1;for(let i=0;i<d.length;i++){const c=i&1;low[c]+=k*(d[i]-low[c]);d[i]+=(d[i]-low[c])*a}}
const workers=Math.max(1,Math.min(14,os.cpus().length-4));
async function shared(job,input){const dir=fs.mkdtempSync(path.join(os.tmpdir(),'trims'));fs.writeFileSync(path.join(dir,'in.json'),JSON.stringify(input));
 await Promise.all(Array.from({length:workers},(_,i)=>new Promise((ok,bad)=>spawn(process.execPath,[__filename,job,dir,String(i)],{stdio:'inherit'}).on('exit',c=>c?bad(Error('a worker failed')):ok()))));
 const all=[];for(let i=0;i<workers;i++)all.push(...JSON.parse(fs.readFileSync(path.join(dir,'out'+i+'.json'))));fs.rmSync(dir,{recursive:true});return all.sort((a,b)=>a.id-b.id)}
async function main(){
 const first=await shared('listen',styles()),total=mean(first.map(x=>x.sharp)),genres={};for(const x of first)(genres[x.genre]??=[]).push(x.sharp);
 for(const x of first){// Two dB beside the aim are left alone, and half of the rest, so every style keeps its character.
  const off=x.sharp-(.65*mean(genres[x.genre])+.35*total),change=clamp(-.5*Math.sign(off)*Math.max(0,Math.abs(off)-2),-4,4);
  x.to=clamp(x.presence+Math.round(change/.7/.16),0,100)}
 const last=await shared('level',first),spread=(a,f)=>{const v=a.map(f).sort((x,y)=>x-y);return [0,.1,.5,.9,1].map(p=>v[Math.floor((v.length-1)*p)].toFixed(1)).join('  ')};
 const rows=last.map(x=>'{'+[x.id,x.level,x.to-x.presence]+'}'),lines=[];while(rows.length)lines.push(' '+rows.splice(0,12).join(','));
 fs.writeFileSync(header,('#pragma once\nnamespace live {\n// The level in dB and the change of Presence that every built-in style gets on top of its\n// scene. Measured and written by trims.cjs, so do not edit this by hand.\nstruct StyleTrim{int style,level,presence;};\ninline constexpr StyleTrim styleTrims[]={\n'+lines.join(',\n')+'};\ninline constexpr StyleTrim styleTrim(int id){for(auto& x:styleTrims)if(x.style==id)return x;return {id,0,0};}\n}\n').replace(/\n/g,'\r\n'));
 console.log(last.length+' styles          least  10%  middle  90%  most');console.log('loudness before  '+spread(first,x=>x.loud));console.log('loudness after   '+spread(last,x=>x.loud+x.level));
 console.log('peak after       '+spread(last,x=>x.peak+x.level));console.log('2-5 kHz before   '+spread(first,x=>x.sharp));console.log('2-5 kHz after    '+spread(last,x=>x.sharp))}
const [,,job,dir,part]=process.argv;
if(!job)main().catch(e=>{console.error(e.message);process.exit(1)});
else{const mine=JSON.parse(fs.readFileSync(path.join(dir,'in.json'))).filter((_,i)=>i%workers==+part),out=[];
 for(const x of mine){const {presence,d}=play(x,dir);if(job=='level')brighten(d,presence,x.to);const m=measure(d);if(job=='level')m.level=Math.round(clamp(Math.min(.85*(aim-m.loud),Math.max(0,highest-m.peak)),-8,12));out.push({...x,presence,...m})}
 fs.writeFileSync(path.join(dir,'out'+part+'.json'),JSON.stringify(out))}
