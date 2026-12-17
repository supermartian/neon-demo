// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
import {FrameClock, Quality} from "./timing.js";
import {createRenderer} from "./renderer.js";

const byId = id => document.getElementById(id);
const stage=document.querySelector("main"), canvas=document.querySelector("canvas");
const cover=byId("cover"), launch=byId("launch"), status=byId("status");
const toggle=byId("toggle"), bar=byId("bar"), seek=byId("seek"), clock=byId("clock");
const sound=byId("sound"), expand=byId("expand"), message=byId("message");
const length=150;
let audio, pcm, gain, node, renderer, position=0, anchor=0, playing=false, home=true;
let muted=false, raf, sleepTimer, moving=false, quality;
const clockSync = new FrameClock();
const time=()=>playing ? Math.max(0, Math.min(length,audio.currentTime-anchor)) : position;

function wake() {
    stage.classList.remove("sleep");
    clearTimeout(sleepTimer);
    if (playing && !moving) sleepTimer=setTimeout(()=>stage.classList.add("sleep"),2100);
}
function showPosition(t) {
    if (!moving) seek.value=t;
    seek.style.setProperty("--p",(t/length*100)+"%");
    const stamp=[Math.floor(t/60),Math.floor(t%60)].map(v=>String(v).padStart(2,"0")).join(":");
    clock.textContent=stamp+" / 02:30";
    seek.setAttribute("aria-valuetext",stamp);
}
function stopSound() {
    if (node) {
        node.stop();
        node.disconnect();
        node=null;
    }
}
function startSound() {
    stopSound();
    clockSync.reset();
    node=audio.createBufferSource();
    node.buffer=pcm;
    node.connect(gain);
    anchor=audio.currentTime-position;
    node.start(0,position,length-position);
}
function controls() {
    toggle.setAttribute("aria-label",playing?"暂停":"播放");
    toggle.querySelector("path").setAttribute("d",playing?"M6 4h3v16H6zM15 4h3v16h-3z":"M6 4l14 8-14 8z");
    cover.setAttribute("aria-hidden",String(!home));
    cover.inert=!home;
    bar.hidden=home;
    wake();
}
function pause() {
    position=time();
    stopSound();
    playing=false;
    cancelAnimationFrame(raf);
    controls();
}
function end() {
    home=true;
    pause();
    position=0;
    status.textContent="再看一次";
    showPosition(0);
}
function tick(now) {
    if (!playing) return;
    const soundTime=time();
    if(soundTime>=length) return end();
    // Relate the audio observation to the vsync timestamp, excluding dispatch delay.
    const delay=Math.max(0,performance.now()-now)*.001;
    const t=clockSync.sample(now,Math.max(position,soundTime-Math.min(.025,delay)));
    const width=quality.update(now,canvas.width,renderer.maxWidth);
    if (width!==canvas.width) renderer.resize(width);
    renderer.draw(t,clockSync.continuous);
    showPosition(t);
    raf=requestAnimationFrame(tick);
}
async function play() {
    if (launch.disabled || playing) return;
    await audio.resume();
    if (position>=length) position=0;
    if (playing) return;
    home=false;
    playing=true;
    quality=new Quality();
    controls();
    startSound();
    raf=requestAnimationFrame(tick);
}
function jump(t) {
    position=Math.min(length,Math.max(0,t));
    if(playing) startSound();
    else renderer.draw(position);
    showPosition(position);
    wake();
}
function mute() {
    muted=!muted;
    if(gain) gain.gain.value=muted?0:1;
    byId("waves").setAttribute("d",muted?"M16 9l6 6m0-6l-6 6":"M16 8q4 4 0 8m3-11q7 7 0 14");
    sound.setAttribute("aria-label", muted?"开启声音":"静音");
    sound.title=sound.getAttribute("aria-label")+" (M)";
}
const flip=()=>playing?pause():play();
launch.onclick=play;
toggle.onclick=flip;
canvas.onclick=flip;
sound.onclick=mute;
seek.oninput=()=>jump(+seek.value);
seek.onpointerdown=()=>{moving=true;wake()};
window.addEventListener("pointerup",()=>{moving=false;wake()});
window.addEventListener("pointercancel",()=>{moving=false;wake()});
stage.addEventListener("pointermove",wake);
stage.addEventListener("focusin",wake);
expand.hidden=!document.fullscreenEnabled;
expand.onclick=async()=>{
    if(document.fullscreenElement) await document.exitFullscreen();
    else await stage.requestFullscreen();
};
document.addEventListener("fullscreenchange",()=>{
    const full=!!document.fullscreenElement;
    expand.setAttribute("aria-label",full?"退出全屏":"全屏");
    expand.title=expand.getAttribute("aria-label")+" (F)";
    expand.querySelector("path").setAttribute("d",full?"M9 4v5H4m11-5v5h5m-5 11v-5h5M9 20v-5H4":"M4 9V4h5m6 0h5v5m0 6v5h-5m-6 0H4v-5");
});
document.addEventListener("visibilitychange",()=>{if(document.hidden && playing) pause()});
window.addEventListener("keydown",e=>{
    if(e.altKey||e.ctrlKey||e.metaKey||e.repeat) return;
    if(e.code==="Space") flip();
    else if(e.code==="KeyF" && !expand.hidden) expand.click();
    else if(e.code==="KeyM") mute();
    else if(!home && ["ArrowLeft","ArrowRight"].includes(e.code)) jump(time()+(e.code==="ArrowLeft"?-5:5));
    else return;
    e.preventDefault();
    wake();
});
function failure(err) {
    home=true;
    pause();
    console.error(err);
    message.textContent=err.message.length>95?"渲染失败，请使用支持 WebGL 2 的浏览器。":err.message;
    launch.disabled=false;
    status.textContent="重新加载";
    launch.onclick=()=>location.reload();
}
canvas.addEventListener("webglcontextlost",()=>failure(Error("图形设备连接中断")));
// AAC decoders trim priming samples differently. Match a sparse reference
// from the native 48 kHz mix at 10 s, then align both channels before playback.
// The normalized score tolerates differences in decoder gain.
function alignPCM(buffer) {
    const ref=Float32Array.from(atob("mpNuYm6JiYlhRFaPq6CAW1uUrqSIb2tsfnxZP1qWxNKkVUJxusefVEVil5aCZX6PmpCBgZmhjH5gUFFUb6rJrWVRapKeh2VvnKJwMBRTvdi2ZFBxobedXExhgH+Bg42Nm4+GmlOVsLyqRjM+dLirpIiFi2V9bYCUhZN1ZDdOpcPGekA7a9XimTsIRYKzj2qOnLKJaFJcoaKioXVlOWGXsbFzcI6zuHVlTW6UblhUnta8jzA7crPVoXdGPGd6lHtta5DAsHM8R4Out2Y/UHKto5dtYYR+pqqlkWZzamVfU5DD3bBdRlqqxYxQRI2yk1opZKO9pHhyb4aUjXlYSUyAwA=="),c=>c.charCodeAt(0)-128);
    const track=buffer.getChannelData(0);
    const energy=ref.reduce((sum,x)=>sum+x*x,0);
    let best=.92, lag=0;
    for(let offset=-8192;offset<=8192;offset++) {
        let corr=0, power=0;
        for(let i=0;i<ref.length;i++) {
            const x=track[480000+offset+i*16];
            corr+=x*ref[i];
            power+=x*x;
        }
        const score=corr/Math.sqrt(energy*power);
        if(score>best) {best=score; lag=offset}
    }
    for(let i=0;i<buffer.numberOfChannels;i++) {
        const samples=buffer.getChannelData(i);
        if(lag>0) samples.copyWithin(0,lag).fill(0,samples.length-lag);
        if(lag<0) samples.copyWithin(-lag,0).fill(0,0,-lag);
    }
    return buffer;
}
async function soundtrack() {
    const res=await fetch("Song.m4a");
    if (!res.ok) throw Error("原声加载失败");
    // Decode once for sample-accurate seeks. A user gesture starts the output clock.
    const offline=new OfflineAudioContext(2,1,48000);
    const buffer=await offline.decodeAudioData(await res.arrayBuffer());
    if (buffer.duration<149.95) throw Error("原声解码不完整");
    return alignPCM(buffer);
}
try {
    [renderer,pcm]=await Promise.all([createRenderer(canvas,s=>status.textContent=s),soundtrack()]);
    renderer.draw(0);
    audio=new AudioContext({sampleRate:48000,latencyHint:"interactive"});
    gain=audio.createGain();
    gain.connect(audio.destination);
    gain.gain.value=muted?0:1;
    launch.disabled=false;
    status.textContent="开始播放";
} catch (err) { failure(err) }
