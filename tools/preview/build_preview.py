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
SRCS = ['synth.c', 'eng_va.c', 'eng_mono.c', 'eng_acid.c', 'eng_dco.c', 'eng_fm.c', 'eng_drum.c', 'eng_str.c', 'seq.c', 'seq_factory.c', 'presets_factory.c']
EXPORTS = ['synth_midi', 'synth_set_param', 'synth_get_param', 'synth_active_voices', 'preset_factory_apply',
           'seq_play', 'seq_set_cell', 'seq_set_flag', 'seq_set_bpm', 'seq_set_swing', 'seq_set_gate',
           'seq_set_length', 'seq_set_base', 'seq_current_step', 'seq_clear']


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
    else if(m.t=='seqsync'){const s=m.s;x.seq_clear();x.seq_set_bpm(s.bpm);x.seq_set_swing(s.swing);x.seq_set_gate(s.gate);
      x.seq_set_length(s.length);x.seq_set_base(s.base);
      s.steps.forEach((st,i)=>{for(let r=0;r<25;r++)if(st[0]&(1<<r))x.seq_set_cell(i,r,1);if(st[1]&1)x.seq_set_flag(i,1,1);if(st[1]&2)x.seq_set_flag(i,2,1)});
      x.seq_play(s.playing?1:0)}}
  run(L,R){const x=this.x;for(let o=0;o<L.length;o+=128){const n=Math.min(128,L.length-o);x.render(n);
      const b=new Int16Array(x.memory.buffer,x.out_ptr(),n*2);
      for(let k=0;k<n;k++){L[o+k]=b[2*k]/32768;if(R)R[o+k]=b[2*k+1]/32768}}
    const s=x.seq_current_step();if(s!=this.last){this.last=s;this.send({t:'step',s})}
    if(++this.n%120==0)this.send({t:'voices',n:x.synth_active_voices()})}
}'''

WORKLET = r'''
const Host=__HOST__;
class SynthProc extends AudioWorkletProcessor{
  constructor(){super();this.host=null;this.q=[];
    this.port.onmessage=e=>{const m=e.data;
      if(m.t=='init'){WebAssembly.instantiate(m.bytes,{env:{exp:Math.exp,pow:Math.pow,log:Math.log,sin:Math.sin,cos:Math.cos,tan:Math.tan}})
        .then(r=>{const x=r.instance.exports;x.init();this.host=new Host(x,m=>this.port.postMessage(m));for(const q of this.q)this.host.h(q);this.q=[]})}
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
const ST={presets:D.presets.map(p=>p.name).concat(Array(64-D.presets.length).fill(null)),preset:0,
  wifi:{mode:'sta',ssid:'Heimnetz',ip:'192.168.178.42',host:'esp32-synth.local'}};
const defs=e=>D.shared.concat(D.engines[e]);
const state=()=>{const e=Math.round(V[0]);return{params:defs(e).map((d,i)=>Object.assign({id:i,val:V[i]},d)),ebase:EB,presets:ST.presets,preset:ST.preset,wifi:ST.wifi}};
const pat=i=>Object.assign(JSON.parse(JSON.stringify(D.patterns[i])),{slot:i});
let SQ=Object.assign(pat(0),{playing:false,ext:false,patterns:D.patterns.map(p=>p.name).concat(Array(64-D.patterns.length).fill(null))});
const realFetch=window.fetch.bind(window);
window.fetch=(u,o)=>{u=String(u);
  if(u.includes('/api/state'))return Promise.resolve(new Response(JSON.stringify(state())));
  if(u.includes('/api/seq'))return Promise.resolve(new Response(JSON.stringify(SQ)));
  return realFetch(u,o)};

/* --- Audio: AudioWorklet mit der Klangerzeugung, sonst ScriptProcessor (z. B. bei file://) --- */
let ac=null,node=null,starting=null,direct=null;
function post(m){if(node)node.port.postMessage(m);else if(direct)direct.h(m)}
function onMsg(m){if(m.t=='step'){if(SQ.playing||m.s<0)emit('seqstep '+m.s)}else if(m.t=='voices')voices=m.n}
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
  const {instance}=await WebAssembly.instantiate(wasmBytes(),IMPORTS);const x=instance.exports;x.init();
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

function setEngine(e){const old=Math.round(V[0]);V[0]=e;if(e!==old)for(let i=EB;i<64;i++)V[i]=D.engines[e][i-EB].def;
  post({t:'all',v:V});let s='';V.forEach((v,i)=>s+=`p ${i} ${v}\n`);emit(s)}
function loadPreset(i){const p=D.presets[i];if(!p)return false;V=p.vals.slice();ST.preset=i;post({t:'all',v:V});
  let s='';V.forEach((v,k)=>s+=`p ${k} ${v}\n`);return s+'preset '+i}

class FakeWS{
  constructor(){this.readyState=0;emit=s=>setTimeout(()=>this.onmessage&&this.onmessage({data:s}),5);
    setTimeout(()=>{this.readyState=1;this.onopen&&this.onopen()},120);setInterval(()=>emit(`stat ${voices} 1 ${ac&&ac.state=='running'?1:0}`),700)}
  send(msg){for(const line of msg.split('\n')){if(!line)continue;const a=line.split(' ');
    if(a[0]=='p'){const id=+a[1],v=+a[2];if(id==0)setEngine(Math.round(v));else{V[id]=v;post({t:'p',id,v})}}
    else if(a[0]=='n'){audio();const n=+a[1],v=+a[2];post({t:'midi',a:v>0?0x90:0x80,b:n,c:v})}
    else if(a[0]=='load'){const r=loadPreset(+a[1]);emit(r||'err Speicherplatz ist leer')}
    else if(a[0]=='save'){const s=+a[1];ST.presets[s]=a.slice(2).join(' ')||('Preset '+(s+1));ST.preset=s;emit(`preset ${s}\npresets\nmsg Gespeichert auf Platz ${s+1} (nur in der Vorschau)`)}
    else if(a[0]=='panic'){SQ.playing=false;post({t:'call',f:'seq_play',a:[0]});post({t:'midi',a:0xB0,b:120,c:0});emit('seq stop')}
    else if(a[0]=='seq'){const c=a[1];
      if(c=='play'||c=='stop'){audio();SQ.playing=c=='play';post({t:'call',f:'seq_play',a:[SQ.playing?1:0]});emit(line)}
      else if(c=='bpm'||c=='swing'||c=='gate'){SQ[c]=+a[2];post({t:'call',f:'seq_set_'+c,a:[+a[2]]});emit(line)}
      else if(c=='len'){SQ.length=+a[2];post({t:'call',f:'seq_set_length',a:[+a[2]]});emit(line)}
      else if(c=='base'){SQ.base=+a[2];post({t:'call',f:'seq_set_base',a:[+a[2]]});emit(line)}
      else if(c=='cell'){const s=+a[2],r=+a[3],on=+a[4];SQ.steps[s][0]=on?SQ.steps[s][0]|(1<<r):SQ.steps[s][0]&~(1<<r);post({t:'call',f:'seq_set_cell',a:[s,r,on]});emit(line)}
      else if(c=='flag'){const s=+a[2],b=a[3]=='a'?1:2,on=+a[4];SQ.steps[s][1]=on?SQ.steps[s][1]|b:SQ.steps[s][1]&~b;post({t:'call',f:'seq_set_flag',a:[s,b,on]});emit(line)}
      else if(c=='clear'){SQ.steps.forEach(s=>{s[0]=0;s[1]=0});post({t:'call',f:'seq_clear',a:[]});emit('seqreload')}
      else if(c=='load'){const i=+a[2];if(!D.patterns[i]){emit('err Pattern-Platz ist leer');continue}
        Object.assign(SQ,pat(i));let out='seqreload';if(!line.includes('nosound'))out+='\n'+loadPreset(D.patterns[i].preset);
        post({t:'seqsync',s:SQ});emit(out)}
      else if(c=='save'){const i=+a[2];SQ.patterns[i]=a.slice(3).join(' ')||('Pattern '+(i+1));SQ.slot=i;emit(`seqreload\nmsg Pattern auf Platz ${i+1} gespeichert (nur in der Vorschau)`)}
    }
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
                .replace('__HOSTJS__', json.dumps(HOSTCLASS)))
    marker = "<script>\n'use strict';"
    assert marker in html, 'Skript-Anfang in index.html nicht gefunden'
    html = html.replace(marker, mock + marker, 1)
    html = html.replace('<title>ESP32 Synth</title>', '<title>ESP32 Synth – Vorschau</title>')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, 'w', encoding='utf-8').write(html)
    print(f'{out}: {len(html) // 1024} KB (WebAssembly {len(wasm) // 1024} KB)')


if __name__ == '__main__':
    main()
