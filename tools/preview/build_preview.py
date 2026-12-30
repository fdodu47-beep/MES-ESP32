#!/usr/bin/env python3
"""
Baut eine eigenständige HTML-Vorschau der Weboberfläche, die ohne Gerät im
Browser läuft. Die Klangerzeugung und der Sequencer sind der echte C-Code des
Synths, für WebAssembly übersetzt; sie laufen in einem AudioWorklet.

Benötigt: gcc, clang mit wasm32-Ziel, wasm-ld.
Aufruf (im Projektordner):  python3 tools/preview/build_preview.py docs/webinterface-vorschau.html
"""
import base64, json, os, subprocess, sys, tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
MAIN = os.path.join(ROOT, 'main')
T = os.path.dirname(os.path.abspath(__file__))
SRCS = ['synth.c'] + sorted(f for f in os.listdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'main')) if f.startswith('eng_') and f.endswith('.c')) + ['seq.c', 'seq_factory.c', 'presets_factory.c', 'demo.c']
EXPORTS = ['synth_midi', 'synth_set_param', 'synth_get_param', 'synth_active_voices', 'preset_factory_apply',
           'seq_play', 'seq_set_cell', 'seq_set_flag', 'seq_set_bpm', 'seq_set_swing', 'seq_set_gate',
           'seq_set_length', 'seq_set_base', 'seq_current_step', 'seq_clear',
           'seq_set_vel', 'seq_set_prob', 'seq_set_ratchet',
           'demo_start', 'demo_stop', 'demo_current', 'demo_position', 'demo_audible']


def run(cmd):
    subprocess.run(cmd, check=True)


def build(tmp):
    # 1) Daten (Parameter je Engine, Presets, Patterns) mit dem PC-Build erzeugen
    gen = os.path.join(tmp, 'gen_state')
    run(['gcc', '-O1', '-DSYNTH_HOST', '-I' + MAIN, os.path.join(T, 'gen_state.c')] +
        [os.path.join(MAIN, s) for s in SRCS] + ['-lm', '-o', gen])
    data = subprocess.run([gen], check=True, capture_output=True, text=True).stdout
    json.loads(data)

    # 2) WebAssembly
    objs = []
    fl = ['--target=wasm32', '-O2', '-ffreestanding', '-fno-builtin-memset', '-nostdlib', '-DSYNTH_HOST',
          '-I' + os.path.join(T, 'shim'), '-I' + MAIN]
    for s in [os.path.join(MAIN, x) for x in SRCS] + [os.path.join(T, 'glue.c')]:
        o = os.path.join(tmp, os.path.basename(s) + '.o')
        run(['clang'] + fl + ['-c', s, '-o', o])
        objs.append(o)
    o = os.path.join(tmp, 'shim.o')
    run(['clang', '--target=wasm32', '-O2', '-ffreestanding', '-fno-builtin', '-nostdlib',
         '-I' + os.path.join(T, 'shim'), '-c', os.path.join(T, 'shim', 'shim.c'), '-o', o])
    objs.append(o)
    wasm = os.path.join(tmp, 'synth.wasm')
    run(['wasm-ld', '--no-entry', '--strip-all', '-z', 'stack-size=65536'] +
        ['--export=' + e for e in EXPORTS] + objs + ['-o', wasm])
    return data, open(wasm, 'rb').read()


HOSTCLASS = r'''class{
  constructor(x,send){this.x=x;this.send=send;this.last=-2;this.n=0}
  h(m){const x=this.x;
    if(m.t=='p')x.synth_set_param(m.id,m.v);
    else if(m.t=='all')m.v.forEach((v,i)=>x.synth_set_param(i,v));
    else if(m.t=='midi')x.synth_midi(m.a,m.b,m.c);
    else if(m.t=='call')x[m.f](...m.a);
    else if(m.t=='layer'){if(m.v){new Float32Array(x.memory.buffer,x.layer_ptr(),64).set(m.v);x.layer_apply(1)}else x.layer_apply(0)}
    else if(m.t=='next')this.next=m.s;   /* Pattern-Wechsel am Ende des Durchlaufs */
    else if(m.t=='seqsync'){this.sync(m.s)}
    else if(m.t=='rec'){this.rec=m.on;this.pb=[];this.pn=0;this.blk=0}}
  sync(s){const x=this.x;{x.seq_clear();x.seq_set_bpm(s.bpm);x.seq_set_swing(s.swing);x.seq_set_gate(s.gate);
      x.seq_set_length(s.length);x.seq_set_base(s.base);
      s.steps.forEach((st,i)=>{for(let r=0;r<25;r++)if(st[0]&(1<<r))x.seq_set_cell(i,r,1);if(st[1]&1)x.seq_set_flag(i,1,1);if(st[1]&2)x.seq_set_flag(i,2,1);
        if(st[2])x.seq_set_vel(i,st[2]);if(st[3])x.seq_set_prob(i,st[3]);if(st[4])x.seq_set_ratchet(i,st[4])});
      x.seq_play(s.playing?1:0)}}
  run(L,R){const x=this.x;for(let o=0;o<L.length;o+=128){const n=Math.min(128,L.length-o);x.render(n);
      const b=new Int16Array(x.memory.buffer,x.out_ptr(),n*2);
      for(let k=0;k<n;k++){L[o+k]=b[2*k]/32768;if(R)R[o+k]=b[2*k+1]/32768}
      /* Demo-Aufnahme: Ausgang wie das Gerät in Blöcken zu 2041 Frames an die Oberfläche */
      if(this.rec){const au=x.demo_audible();
        if(au){this.pb.push(b.slice(0,n*2));this.pn+=n}
        if(this.pn>=2041*6||(!au&&this.pn)){const d=new Int16Array(this.pn*2);let q=0;for(const c of this.pb){d.set(c,q);q+=c.length}
          const nb=Math.ceil(this.pn/2041);this.send({t:'pcm',first:this.blk,nb,d},[d.buffer]);this.blk+=nb;this.pb=[];this.pn=0}
        if(!au&&this.was){this.send({t:'pcmend',n:this.blk});this.rec=false}
        this.was=au}}
    const dc=x.demo_current();if(dc!=this.dc||++this.dn%375==0){this.dc=dc;this.send({t:'demo',c:dc,p:x.demo_position()})}
    const s=x.seq_current_step();if(s!=this.last){if(s==0&&this.last>0){if(this.next){const nx=this.next;this.next=null;this.sync(nx);this.send({t:'switched',slot:nx.slot})}else this.send({t:'wrap'})}
      this.last=s;this.send({t:'step',s})}
    if(++this.n%120==0)this.send({t:'voices',n:x.synth_active_voices()})}
}'''

WORKLET = r'''
const Host=__HOST__;
class SynthProc extends AudioWorkletProcessor{
  constructor(){super();this.host=null;this.q=[];
    this.port.onmessage=e=>{const m=e.data;
      if(m.t=='init'){WebAssembly.instantiate(m.bytes,{env:{exp:Math.exp,pow:Math.pow,log:Math.log,sin:Math.sin,cos:Math.cos,tan:Math.tan}})
        .then(r=>{const x=r.instance.exports;x.init();x.perf_init();this.host=new Host(x,(m,tr)=>this.port.postMessage(m,tr||[]));for(const q of this.q)this.host.h(q);this.q=[]})}
      else if(this.host)this.host.h(m);else this.q.push(m)}}
  process(inp,out){if(this.host)this.host.run(out[0][0],out[0][1]);return true}}
registerProcessor('esp32-synth',SynthProc);
'''

MOCK = r'''<script>
/* ---- Vorschau ohne Gerät: simuliert die Schnittstellen des Synths. Klang und
   Sequencer sind der Original-C-Code (WebAssembly) und laufen im AudioWorklet. ---- */
(function(){
const D=__DATA__,EB=D.ebase,WASM='__WASM__',WORKLET=__WORKLET__,HOSTCLASS=__HOSTJS__;
let V=D.presets[0].vals.slice(),voices=0,emit=()=>{};
const BS=128,NE=D.engines.length,PR={};      /* PR[nr] = {name, vals}: Werksklänge + in der Vorschau gespeicherte */
D.presets.forEach(p=>PR[p.index]={name:p.name,vals:p.vals});
const ST={cur:0,wifi:{mode:'sta',ssid:'Heimnetz',ip:'192.168.178.42',host:'mes.local'}};
const defs=e=>D.shared.concat(D.engines[e]);
const bankList=b=>Array.from({length:BS},(_,i)=>PR[b*BS+i]?PR[b*BS+i].name:null);
const state=()=>{const e=Math.round(V[0]);return{params:defs(e).map((d,i)=>Object.assign({id:i,val:V[i]},d)),ebase:EB,bank:e,banksize:BS,presets:bankList(e),preset:ST.cur,wifi:ST.wifi,version:'__VERSION__ (Vorschau)',built:'Web-Vorschau'}};
const pat=i=>Object.assign(JSON.parse(JSON.stringify(D.patterns[i])),{slot:i});
const PAT={};D.patterns.forEach(p=>PAT[p.index]=Object.assign(JSON.parse(JSON.stringify(p)),{slot:p.index}));
let SQ=Object.assign(JSON.parse(JSON.stringify(PAT[0])),{slot:0,playing:false,ext:false});
const seqState=()=>{const b=Math.round(V[0]);return Object.assign({},SQ,{pbank:b,pbs:128,patterns:Array.from({length:128},(_,i)=>PAT[b*128+i]?PAT[b*128+i].name:null)})};
const bankJSON=b=>({mes_bank:1,engine_id:b,engine:D.engines.length?D.shared[0].opts.split('|')[b]:'',presets:Object.keys(PR).map(Number).filter(n=>Math.floor(n/BS)==b).sort((x,y)=>x-y)
  .map(n=>{const d=defs(b),vals={};PR[n].vals.forEach((v,i)=>{if(i>0&&d[i].name)vals[d[i].name]=v});return{slot:n%BS,name:PR[n].name,values:vals}})});
const realFetch=window.fetch.bind(window);
window.fetch=(u,o)=>{u=String(u);
  if(u.includes('/api/state'))return Promise.resolve(new Response(JSON.stringify(state())));
  if(u.includes('/api/seq'))return Promise.resolve(new Response(JSON.stringify(seqState())));
  const q=k=>+(new URL(u,location.href).searchParams.get(k)||0);
  if(u.includes('/api/defs'))return Promise.resolve(new Response(JSON.stringify({engine:q('e'),params:defs(q('e')).map(d=>({name:d.name,def:d.def}))})));
  if(u.includes('/api/bank'))return Promise.resolve(new Response(JSON.stringify(bankJSON(q('b')))));
  if(u.includes('/api/perf'))return Promise.resolve(new Response(JSON.stringify(PF)));
  if(u.includes('/api/swarm'))return Promise.resolve(new Response(JSON.stringify({available:true,on:0,ok:1,role:2,group:0,prio:100,mode:0,send:0,accept:1,id:'00000000',name:'mes-preview',channel:6,ap:1,act:'off',leader:'00000000',synced:0,offset:0,rtt:0,resp:0,char:1,prob:60,delay:4,depth:2,oct:0,root:0,scale:1,kroot:0,kscale:1,answers:0,autokey:1,maxbar:4,filt:1,detected:0,espnow:1,udp:1,members:[]})));
  if(u.includes('/api/demo'))return Promise.resolve(new Response(JSON.stringify({songs:D.demos,cur:DEMO.cur,pos:DEMO.pos,rec:1,preview:1})));
  if(u.includes('/api/names'))return Promise.resolve(new Response(JSON.stringify(Array.from({length:NE},(_,b)=>bankList(b)))));
  if(u.includes('/api/patterns'))return Promise.resolve(new Response(JSON.stringify(Object.values(PAT).filter(p=>p.user))));
  return realFetch(u,o)};

/* --- Audio: AudioWorklet mit der Klangerzeugung, sonst ScriptProcessor (z. B. bei file://) --- */
let ac=null,node=null,starting=null,direct=null;
function post(m){if(node)node.port.postMessage(m);else if(direct)direct.h(m)}
let LOOPS=0;
function onMsg(m){if(m.t=='step'){if(SQ.playing||m.s<0)emit('seqstep '+m.s);
    /* Kette: im letzten Durchlauf das nächste Pattern vormerken */
    if(SQ.playing&&m.s==Math.max(0,SQ.length-2)&&!QUEUED&&SQ.chain>=0&&PAT[SQ.chain]&&LOOPS+1>=(SQ.repeats||1))queueNext(SQ.chain)}
  else if(m.t=='wrap')LOOPS++;
  else if(m.t=='switched'){LOOPS=0;const i=m.slot;QUEUED=null;Object.assign(SQ,JSON.parse(JSON.stringify(PAT[i])),{slot:i});emit('seqreload')}
  else if(m.t=='voices')voices=m.n
  else if(m.t=='demo'){DEMO.cur=m.c;DEMO.pos=m.p;emit(`demo ${m.c} ${m.p.toFixed(1)}`)}
  else if(m.t=='pcm'){const ab=new ArrayBuffer(12+m.d.byteLength),u=new Uint8Array(ab),dv=new DataView(ab);u.set([77,69,83,80]);dv.setUint32(4,m.first,true);dv.setUint16(8,m.nb,true);
    u.set(new Uint8Array(m.d.buffer,m.d.byteOffset,m.d.byteLength),12);emit(ab)}
  else if(m.t=='pcmend')emit(`demo recend ${m.n} 0`)}
const DEMO={cur:-1,pos:0};
let QUEUED=null;
function queueNext(i){QUEUED=i;post({t:'next',s:Object.assign(JSON.parse(JSON.stringify(PAT[i])),{slot:i})});emit('seqqueued '+i)}
const PF={arp:0,arpmode:0,arprate:3,arpoct:1,arpgate:0.5,arplatch:0,layer:0,split:60,layeroct:0,layerlvl:1,layerb:-1,layerbname:'',layereng:-1,midiout:0,din:1,dinout:0,dinthru:0,fxoff:0,revlite:0,vlimit:0,learnarm:-1,learn:[]};
const PFK=['arp','arpmode','arprate','arpoct','arpgate','arplatch','layer','split','layeroct','layerlvl','fxoff','revlite','vlimit'];
const IMPORTS={env:{exp:Math.exp,pow:Math.pow,log:Math.log,sin:Math.sin,cos:Math.cos,tan:Math.tan}};
const wasmBytes=()=>Uint8Array.from(atob(WASM),c=>c.charCodeAt(0));
async function viaWorklet(){
  const urls=[URL.createObjectURL(new Blob([WORKLET],{type:'application/javascript'})),'data:application/javascript;base64,'+btoa(unescape(encodeURIComponent(WORKLET)))];
  let err;for(const u of urls){try{await ac.audioWorklet.addModule(u);err=null;break}catch(e){err=e}}
  if(err)throw err;
  node=new AudioWorkletNode(ac,'esp32-synth',{numberOfInputs:0,outputChannelCount:[2]});node.connect(ac.destination);
  const bytes=wasmBytes();node.port.postMessage({t:'init',bytes:bytes.buffer},[bytes.buffer]);
  node.port.onmessage=e=>onMsg(e.data)}
async function viaScriptProcessor(){
  const {instance}=await WebAssembly.instantiate(wasmBytes(),IMPORTS);const x=instance.exports;x.init();x.perf_init();
  const H=new Function('return '+HOSTCLASS)();direct=new H(x,onMsg);
  const sp=ac.createScriptProcessor(1024,0,2);sp.onaudioprocess=e=>direct.run(e.outputBuffer.getChannelData(0),e.outputBuffer.getChannelData(1));
  sp.connect(ac.destination)}
function audio(){
  if(ac){if(ac.state!='running')ac.resume();return starting}
  ac=new (window.AudioContext||window.webkitAudioContext)({sampleRate:48000});
  starting=(ac.audioWorklet?viaWorklet():Promise.reject()).catch(()=>{node=null;return viaScriptProcessor()})
    .then(()=>{post({t:'all',v:V});post({t:'seqsync',s:SQ})});
  return starting}
['pointerdown','keydown'].forEach(t=>addEventListener(t,()=>audio(),{capture:true}));

const LASTP={};   /* zuletzt gewähltes Preset je Engine (wie presets.c) */
function setEngine(e){const old=Math.round(V[0]);
  if(e!==old){const f=LASTP[e]??0;for(const k of [f,...Array.from({length:BS},(_,i)=>i).filter(i=>i!==f)]){const r=loadPreset(e*BS+k);if(r){emit(r);return}}}
  V[0]=e;if(e!==old)for(let i=EB;i<64;i++)V[i]=D.engines[e][i-EB].def;
  post({t:'all',v:V});let s='';V.forEach((v,i)=>s+=`p ${i} ${v}\n`);emit(s)}
function loadPreset(i){const p=PR[i];if(!p)return false;V=p.vals.slice();V[0]=Math.floor(i/BS);ST.cur=i;LASTP[Math.floor(i/BS)]=i%BS;post({t:'all',v:V});
  let s='';V.forEach((v,k)=>s+=`p ${k} ${v}\n`);return s+'preset '+i}

class FakeWS{
  constructor(){this.readyState=0;emit=s=>setTimeout(()=>this.onmessage&&this.onmessage({data:s}),5);
    setTimeout(()=>{this.readyState=1;this.onopen&&this.onopen()},120);setInterval(()=>emit(`stat ${voices} 1 ${ac&&ac.state=='running'?1:0}`),700)}
  send(msg){for(const line of msg.split('\n')){if(!line)continue;const a=line.split(' ');
    if(a[0]=='p'){const id=+a[1],v=+a[2];if(id==0)setEngine(Math.round(v));else{V[id]=v;post({t:'p',id,v})}}
    else if(a[0]=='n'){audio();const n=+a[1],v=+a[2];post({t:'midi',a:v>0?0x90:0x80,b:n,c:v})}
    else if(a[0]=='load'){const r=loadPreset(+a[1]);emit(r||'err Speicherplatz ist leer')}
    else if(a[0]=='save'){const s=+a[1];if(Math.floor(s/BS)!=Math.round(V[0])){emit('err Nur in die Bank der aktuellen Engine speicherbar');continue}
      PR[s]={name:a.slice(2).join(' ')||('Preset '+(s%BS+1)),vals:V.slice()};ST.cur=s;emit(`preset ${s}\npresets\nmsg Gespeichert auf Platz ${s%BS+1} (nur in der Vorschau)`)}
    else if(a[0]=='erase'){delete PR[+a[1]];emit('presets')}
    else if(a[0]=='bput'){const [head,name]=line.split('\t'),f=head.split(' ').slice(1).map(Number),n=f[0],vals=f.slice(1);
      if(vals.length==64&&n>=0&&n<NE*BS){vals[0]=Math.floor(n/BS);PR[n]={name:name||'Import',vals};emit('bok')}else emit('err Preset-Import fehlgeschlagen')}
    else if(a[0]=='pput'){const [head,name]=line.split('\t'),f=head.split(' ').slice(1).map(Number),sl=f[0];
      if(sl>=0&&sl<NE*128&&f.length>=7+32){PAT[sl]={slot:sl,user:1,name:name||'Import',bpm:f[1],swing:f[2],gate:f[3],length:f[4],base:f[5],preset:f[6],
        steps:Array.from({length:16},(_,i)=>[f[7+2*i],f[8+2*i]])};emit('pok')}else emit('err Pattern-Import fehlgeschlagen')}
    else if(a[0]=='pput2'){const [head,name]=line.split('\t'),f=head.split(' ').slice(1).map(Number),sl=f[0],N=f[9];
      if(sl>=0&&sl<NE*128&&N>0&&N<=32&&f.length>=10+5*N){const st=Array.from({length:32},(_,i)=>i<N?f.slice(10+5*i,15+5*i):[0,0,0,0,0]);
        PAT[sl]={slot:sl,user:1,name:name||'Import',bpm:f[1],swing:f[2],gate:f[3],length:f[4],base:f[5],preset:f[6],chain:f[7],repeats:f[8],steps:st};emit('pok')}else emit('err Pattern-Import fehlgeschlagen')}
    else if(a[0]=='perf'){const k=a[1],v=+a[2];if(k in PF){PF[k]=v;const i=PFK.indexOf(k);if(i>=0)post({t:'call',f:'perf_set',a:[i,v]});
        if(k=='layerb'){const pr=PR[v];PF.layerbname=pr?pr.name:'';post({t:'layer',v:pr?Object.assign(pr.vals.slice(),{0:Math.floor(v/BS)}):null})}emit('perf')}}
    else if(a[0]=='learn'){if(+a[1]>=0)emit('msg Vorschau: MIDI-Learn braucht einen Controller am Gerät')}
    else if(a[0]=='unlearn'){emit('perf')}
    else if(a[0]=='panic'){SQ.playing=false;post({t:'call',f:'seq_play',a:[0]});post({t:'midi',a:0xB0,b:120,c:0});emit('seq stop')}
    else if(a[0]=='seq'){const c=a[1];
      if(c=='play'||c=='stop'){audio();SQ.playing=c=='play';LOOPS=0;post({t:'call',f:'seq_play',a:[SQ.playing?1:0]});emit(line)}
      else if(c=='bpm'||c=='swing'||c=='gate'){SQ[c]=+a[2];post({t:'call',f:'seq_set_'+c,a:[+a[2]]});emit(line)}
      else if(c=='len'){SQ.length=+a[2];post({t:'call',f:'seq_set_length',a:[+a[2]]});emit(line)}
      else if(c=='base'){SQ.base=+a[2];post({t:'call',f:'seq_set_base',a:[+a[2]]});emit(line)}
      else if(c=='cell'){const s=+a[2],r=+a[3],on=+a[4];SQ.steps[s][0]=on?SQ.steps[s][0]|(1<<r):SQ.steps[s][0]&~(1<<r);post({t:'call',f:'seq_set_cell',a:[s,r,on]});emit(line)}
      else if(c=='flag'){const s=+a[2],b=a[3]=='a'?1:2,on=+a[4];SQ.steps[s][1]=on?SQ.steps[s][1]|b:SQ.steps[s][1]&~b;post({t:'call',f:'seq_set_flag',a:[s,b,on]});emit(line)}
      else if(c=='vel'||c=='prob'||c=='rat'){const s=+a[2],v=+a[3],k={vel:2,prob:3,rat:4}[c];SQ.steps[s][k]=v;post({t:'call',f:{vel:'seq_set_vel',prob:'seq_set_prob',rat:'seq_set_ratchet'}[c],a:[s,v]});emit(line)}
      else if(c=='chain'){SQ.chain=+a[2];SQ.repeats=+a[3]||1;emit(line)}
      else if(c=='queue'){const i=+a[2];if(!PAT[i]){emit('err Pattern-Platz ist leer');continue}if(SQ.playing)queueNext(i);else{Object.assign(SQ,JSON.parse(JSON.stringify(PAT[i])),{slot:i});post({t:'seqsync',s:SQ});emit('seqreload')}}
      else if(c=='clear'){SQ.steps.forEach(s=>{s.fill(0)});post({t:'call',f:'seq_clear',a:[]});emit('seqreload')}
      else if(c=='load'){const i=+a[2];if(!PAT[i]){emit('err Pattern-Platz ist leer');continue}
        Object.assign(SQ,JSON.parse(JSON.stringify(PAT[i])),{slot:i});let out='seqreload';if(!line.includes('nosound')&&PAT[i].preset>=0)out+='\n'+(loadPreset(PAT[i].preset)||'');
        post({t:'seqsync',s:SQ});emit(out)}
      else if(c=='save'){const i=+a[2],nm=a.slice(3).join(' ')||('Pattern '+(i%128+1));SQ.slot=i;
        PAT[i]={slot:i,user:1,name:nm,bpm:SQ.bpm,swing:SQ.swing,gate:SQ.gate,length:SQ.length,base:SQ.base,preset:ST.cur,chain:SQ.chain??-1,repeats:SQ.repeats||1,steps:JSON.parse(JSON.stringify(SQ.steps))};emit(`seqreload\nmsg Pattern auf Platz ${i%128+1} gespeichert (nur in der Vorschau)`)}
    }
    else if(a[0]=='demo'){audio();if(a[1]=='play'){SQ.playing=false;emit('seqstep -1');post({t:'rec',on:a.includes('rec')});post({t:'call',f:'demo_start',a:[+a[2]]})}
      else if(a[1]=='stop')post({t:'call',f:'demo_stop',a:[]})}
    else if(a[0]=='wifi'||a[0]=='wififorget')emit('msg Vorschau: WLAN wird nur am Gerät geändert');
  }}
  close(){}
}
window.WebSocket=FakeWS;
document.addEventListener('DOMContentLoaded',()=>{const b=document.createElement('div');
  b.textContent='Vorschau ohne Gerät: Klangerzeugung und Sequencer sind der Original-Code des Synths und laufen hier im Browser. Der erste Klick oder Tastendruck startet den Ton.';
  b.style.cssText='background:#2f7fd8;color:#fff;font:13px system-ui;padding:6px 14px;text-align:center';document.body.prepend(b)});
})();
</script>
'''


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'docs', 'webinterface-vorschau.html')
    with tempfile.TemporaryDirectory() as tmp:
        data, wasm = build(tmp)
    html = open(os.path.join(MAIN, 'web', 'index.html'), encoding='utf-8').read()
    mock = (MOCK.replace('__DATA__', data.strip())
                .replace('__WASM__', base64.b64encode(wasm).decode())
                .replace('__WORKLET__', json.dumps(WORKLET.replace('__HOST__', HOSTCLASS)))
                .replace('__HOSTJS__', json.dumps(HOSTCLASS))
                .replace('__VERSION__', open(os.path.join(ROOT, 'VERSION')).read().strip()))
    marker = "<script>\n'use strict';"
    assert marker in html, 'Skript-Anfang in index.html nicht gefunden'
    html = html.replace(marker, mock + marker, 1)
    html = html.replace('<title>MES – Multi-Engine Synth</title>', '<title>MES – Vorschau</title>')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, 'w', encoding='utf-8').write(html)
    print(f'{out}: {len(html) // 1024} KB (WebAssembly {len(wasm) // 1024} KB)')


if __name__ == '__main__':
    main()
