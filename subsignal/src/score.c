// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Circular audio, 48 bars at 120 bpm. Notes also drive the LEDs.
#include "engine.h"
#include <string.h>
#define N (DURATION*RATE)
#define TAB 16384

BUFFER(float,sine,[TAB]);
#define sine GET(sine)
static const uint8_t harmony[][5]={
    {37,52,56,63,68}, {33,52,56,61,71}, {40,51,56,64,66}, {35,54,57,61,66},
    {30,52,57,61,68}, {33,52,56,61,71}, {37,51,56,64,68}, {35,51,54,61,66}
};
static const uint8_t pattern[]={1,3,2,4, 2,3,1,2, 4,3,2,3, 1,3,4,2};
static inline float osc(float turns){
    return sine[((int)(turns*TAB))&(TAB-1)];
}
static int arp(int step){
    return harmony[(step/16)%8][pattern[step%16]]+(step%7==0?24:12);
}
static float rhythm(float t){
    return .21f+.79f*smooth(3,9,t)*(1-.82f*smooth(27,34,t))+
           .57f*smooth(39,48,t)-.64f*smooth(56,64,t)+.78f*smooth(65,72,t)-.8522f*smooth(84,94,t);
}
float level(float t,int k){
    int beat=(int)(t*2);
    float v=.10f+.11f*(1+sinf(k*1.64f+t*(2*PI*46/DURATION)))+.07f*cosf(k*.63f-t*(2*PI*61/DURATION));
    float u=t*2-beat;
    v+=expf(-6*u)*(.24f+.51f*rhythm(t))*expf(-.06f*(k-3)*(k-3));
    for(int j=0;j<4;j++){
        int st=((int)(4*t)-j+384)%384;
        float key=6+(arp(st)-60)*.65f;
        v+=.69f*expf(-.14f*(k-key)*(k-key)-1.1f*(t*4-floorf(t*4)+j));
    }
    return sat(v+.11f*cosf(t*PI*4+k*.8f));
}
static inline void put(int i,float v,float pan){
    i=i>=N?i-N:i;
    song[i][0]+=v*(1-pan);
    song[i][1]+=v*(1+pan);
}
static void voice(int at,int note,int type,float gain,float pan){
    float hz=440*exp2f((note-69)/12.f);
    float step=hz/RATE;
    int count=type==0?RATE*6:type==1?RATE*2:RATE*3/4;
    for(int j=0;j<count;j++){
        float t=j*(1.f/RATE),p=step*j,v;
        if(type==0){ // detuned strings
            float e=sat(t*1.3f)*sat((6-t)*.46f)*(.8f+.2f*osc(.19f*t+pan));
            v=(osc(p+.12f*osc(.26f*t))+osc(p*1.002f)+.38f*osc(2*p+.35f*t)+.15f*osc(3*p))*e;
        }else if(type==1){ // struck glass with a falling FM index
            float e=expf(-t*3.3f);
            v=(osc(p+.29f*osc(p*2.003f)*e)+.21f*osc(3.001f*p))*sat(t*155)*e*sat((2-t)*10);
        }else{ // mono sub
            v=(osc(p)+.34f*osc(2*p)+.18f*osc(3*p))*expf(-2.8f*t)*sat(t*65)*sat((.75f-t)*5);
        }
        put(at+j,v*gain,pan);
    }
}
// Sync impacts and the low-pass sweep to the camera.
static void accents(void){
    static const struct {float at,duration,gain,pan;} cue[]={
        {8,1.42f,.72f,0},{15.5f,.93f,.43f,-.54f},{24,1.15f,.63f,.35f},
        {28,1.72f,.42f,-.57f},{30,.72f,.57f,-.33f},{31.5f,.64f,.71f,.23f},
        {33.25f,1.59f,.8f,0},
        {40.25f,2.02f,.87f,.23f},{41.5f,.78f,.39f,-.57f},{48,1.22f,.43f,-.62f},{56,1.56f,.43f,.49f},
        {63,1.45f,.78f,-.36f},{68,1.58f,.58f,.44f},{76,1.3f,.56f,-.41f},
        {84,2,.63f,.16f},{88,1.34f,.62f,-.28f},{94.5f,.84f,.38f,.39f}
    };
    uint32_t seed=3243581;
    for(unsigned k=0;k<COUNT(cue);k++){
        float at=cue[k].at,d=cue[k].duration,gain=cue[k].gain,pan=cue[k].pan;
        float low=0,high=0,carrier=0;
        for(int j=-(int)(RATE*d);j<RATE*2.2f;j++){
            int i=(int)(at*RATE)+j;
            float t=j/(float)RATE,n=2*rnd(&seed)-1;
            float ramp=sat(1+t/d),speed=ramp*ramp,tail=expf(-3.5f*fmaxf(0,t));
            low+=(.005f+speed*.11f*tail)*(n-low);
            high+=.004f*(low-high);
            float wind=low-high;
            if(t<0){
                float gate=1-.79f*smooth(-d*.34f,-.06f,t);
                float key=1-(1-gate)*gain;
                song[i][0]*=key;song[i][1]*=key;
                carrier+=(53+151*speed)/RATE;
                float rise=(.32f*wind+.089f*(osc(carrier)+osc(carrier*1.493f)))*speed*sat(-t*19);
                put(i,gain*rise,pan*(ramp*2-1));
            }else{
                float phase=41.203f*t+2.93f*(1-expf(-39*t));
                float boom=.69f*osc(phase)*expf(-2.8f*t)*sat(t*620);
                float snap=(.33f*n+.28f*osc(1195*t))*expf(-69*t);
                float air=.45f*wind*tail+.14f*osc(phase*1.5f)*tail;
                put(i,gain*(boom+air+snap)*sat(10*(2.2f-t)),pan*.33f);
            }
        }
    }
    // Stereo cable impacts, bubbles and splintering roots.
    for(int k=0;k<390;k++){
        float r=rnd(&seed),start,hz,amp,decay;
        if(k<140){
            start=(k<70?30:31.5f)+.52f*r*r;
            hz=490+1900*rnd(&seed);amp=.011f;decay=28;
        }else if(k<355){
            start=32.64f+4*r*r;
            hz=140+980*rnd(&seed);amp=.022f;decay=18;
        }else{
            start=40.22f+.31f*r*r;
            hz=390+1220*rnd(&seed);amp=.055f;decay=86;
        }
        float pan=1.65f*rnd(&seed)-.825f;
        for(int j=0;j<RATE/3;j++){
            float u=(float)j/RATE;
            float env=amp*sat(1400*u)*expf(-decay*u)*sat((.333f-u)*32);
            float v=k<355?osc(hz*u*(1+1.43f*u)):.57f*osc(hz*u*(1-2*u))+rnd(&seed)*2-1;
            put((int)(start*RATE)+j,v*env,pan);
        }
    }
    float low[2]={0};
    for(int j=0;j<N;j++){
        float t=j*(1.f/RATE);
        float submerged=smooth(32.93f,33.4f,t)*smooth(39,36,t);
        float silence=.67f*smooth(58.2f,60.4f,t)*smooth(63.12f,61.8f,t);
        float suspense=.51f*smooth(6.2f,7.7f,t)*smooth(8.04f,7.96f,t);
        for(int i=0;i<2;i++){
            low[i]+=.065f*(song[j][i]-low[i]);
            song[j][i]=mixf(song[j][i],low[i],.98f*submerged)*(1-silence-suspense);
        }
    }
}
void music_init(void){
    for(int j=0;j<TAB;j++)sine[j]=sinf(2*PI*j/TAB);
    uint32_t s=84271;
    for(int bar=0;bar<24;bar++){
        const uint8_t *ch=harmony[bar%8];
        int time=bar*4*RATE;
        for(int k=1;k<=4;k++)
            voice(time,ch[k],0,.038f,(k%2?.36f:-.36f));
        for(int i=0;i<16;i++){
            int at=time+i*(RATE/4);
            float t=at/(float)RATE,m=rhythm(t);
            if(i%2==0 || m>.4f)
                voice(at,arp(bar*16+i),1,(i%4==0?.14f:.069f)*(.62f+.38f*m),.5f*osc(t*.14f));
            if(i%4==0 || (m>.67f && i%8==3))
                voice(at,ch[0]+(i%2?12:0),2,.21f*(.51f+.49f*m),0);
            float prev=0;
            for(int j=0;j<RATE*2/5;j++){
                float u=j*(1.f/RATE),n=rnd(&s)*2-1,v=0;
                if(!(i&1)){
                    float pitch=48*u+2.22f*(1-expf(-48*u));
                    v=.52f*osc(pitch)*expf(-11*u);
                }
                if(i%4==2)v+=(.21f*n+.11f*osc(183*u))*expf(-18*u);
                if(i&1)v+=(n-prev)*.074f*expf(-u*(i%4==3?39:80));
                put(at+j,v*m*sat((.4f-u)*55),0);prev=n;
            }
        }
    }
    // Wet-only ping-pong taps and a diffuse, crossfed tail.
    const int delay[]={18000,36000,54000,7127,12373,15217,10019,18701};
    for(int k=0;k<8;k++){
        int d=delay[k];
        float l=0,r=0,m=k<3?.275f/(k+1):.136f;
        for(int j=-d*2;j<N;j++){
            int i=j<d?j+N-d:j-d;
            l+=.28f*(song[i][1]-l);r+=.28f*(song[i][0]-r);
            if(j>=0){song[j][0]+=m*l;song[j][1]+=m*r;}
        }
    }
    accents();
    for(int j=0;j<N;j++)for(int k=0;k<2;k++){
        float v=song[j][k]*1.16f;
        song[j][k]=v/(1+.8f*fabsf(v));
    }
}
void music(float *out,int start,int frames){
    start%=N;
    while(frames>0){
        int n=frames<N-start?frames:N-start;
        memcpy(out,song[start],n*2*sizeof(float));
        frames-=n;out+=n*2;start=0;
    }
}
