// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Keep the six helices in actor space through immersion.
#include "mesh.h"
#include "engine.h"

enum { PARTS=6, STEPS=24, N=PARTS*STEPS, SIDES=14 };
typedef struct {
    float front,pitch,top,radius,anchor,bearing,start,stop;
} Coil;
// Height of first crossing, handed lead per turn, last turn, gauge, root.
static const Coil coil[]={
    {244, 451,138,15,473,-2.06f,22.1f,27.2f},
    {318,-523,160,17,518,  .32f,23.3f,27.6f},
    {479, 487,276,12,509, 1.03f,22.7f,27.1f},
    {566,-554,390,13,445,-2.76f,23.6f,27.9f},
    {382, 553,184,12,527, -.51f,24.3f,28.0f},
    {204,-396,119,11,404, 2.88f,23.9f,27.5f}
};
static Vert vertex(V3 p,V3 color){
    V3 s=project3(p);
    return (Vert){s.x,s.y,s.z,color.x,color.y,color.z};
}
static V3 rotate(V3 p,V3 axis,float a){
    float c=cosf(a),s=sinf(a);
    return add3(add3(mul3(p,c),mul3(cross3(axis,p),s)),mul3(axis,(1-c)*dot3(p,axis)));
}
// Uncoil the lower quarter as opposing helices tighten.
BUFFER(float,opening);
#define opening GET(opening)
static V3 path(int i,float u,float t,float grown,float taut){
    Coil c=coil[i];
    float y=mixf(1000,c.top,u);
    float belly=smooth(612,306,y);
    float loose=1-taut;
    float a=2*PI*(c.front-y)/c.pitch;
    float stride=sinf(u*15+3*i-t*2);
    float r=(58+47*stride)*loose+118*(1-grown)*smooth(0,.23f,u);
    a+=loose*u*(1-grown);
    float end=fourth(fourth(u));
    float rx=97+112*belly+r,rz=76+38*belly+r;
    // Freeze the forearm stretch at rupture for fragment launch.
    float load=fmaxf(0,y-210)*belly;
    rx+=load*sinf(opening);
    y-=load*(1-cosf(opening))*fabsf(sinf(a));
    y+=(10+27*loose)*sinf(16*u+2.81f*i)*u+end*41;
    float sink=smooth(30,33,t);
    float root=c.anchor*(1-.59f*sink);
    float base=c.bearing+loose*stride;
    // Extend the foot leader downwards without moving its upper knot.
    float join=smooth(0,.32f,u);
    float r0=mixf(root,99,join);
    y+=(1-join)*(1-join)*1092*sink;
    V3 p=blend3(v3(r0*sinf(base),y,r0*cosf(base)),v3(rx*sinf(a),y,rz*cosf(a)),smooth(.135f,.31f,u));
    return blend3(p,posed(0,p),smooth(788,452,y));
}
static float green(float u,float t,int i){
    float time=34.88f+2.23f*u+.11f*(i%3);
    return smooth(time,time+.86f,t);
}
// After rupture both ends recoil before the segment tumbles.
typedef struct {V3 pivot,axis,shift;float age,angle;} Break;
static Break burst(V3 pivot,float t,int id){
    float seed=fract(id*.61803399f);
    float age=fmaxf(0,t-40.247f-.073f*seed);
    float a=atan2f(pivot.x,pivot.z)+.39f*sinf(id*9.78f);
    V3 axis=unit3(v3(cosf(a),sinf(id*3.9f),-sinf(a)));
    float speed=(818+470*seed)*age/(1+.35f*age);
    float high=smooth(526,205,pivot.y);
    float side=pivot.x<0?-1:1;
    V3 shift=v3((sinf(a)+side*.75f*high)*speed,
        age*(292*age-(206+521*seed)*(1-.61f*high)),
        cosf(a)*speed*(1-high*(side>0?.54f:.11f)));
    if(side>0)shift.y-=(high*732+158)*age;
    float angle=age*(2.3f+1.8f*seed)*(id&1?-1:1);
    return (Break){pivot,axis,shift,age,angle};
}
static V3 moved(V3 p,Break b,float local){
    V3 r=sub3(p,b.pivot);
    float curl=smooth(0,.28f,b.age);
    r=mul3(r,1-.35f*curl);
    return add3(add3(b.pivot,b.shift),rotate(r,b.axis,b.angle+local*curl*.68f));
}
// Cool and warm strips on rubber become daylight on bark.
static V3 surface(V3 n,V3 eye,int i,int j,float plant,float twist){
    float facing=sat(dot3(n,eye)),rim=1-facing;
    float sky=sat(.48f-.54f*n.y+.26f*n.x);
    float strip=sat(1-fabsf(2*facing*n.y-eye.y+.69f)*3);
    float grey=14+sky*18+strip*strip*138;
    V3 tint=n.x<0?v3(6,133,177):v3(184,24,48);
    V3 cable=add3(v3(grey-7,grey-5,grey+6),mul3(tint,fabsf(n.x)*(sq(n.x)+rim)));
    if(j%7==0)cable=add3(cable,i&1?v3(145,43,36):v3(14,126,148));
    float lit=sky*sky*(.71f+.42f*twist)+rim*rim*.29f;
    V3 bark=add3(v3(19,35,15),mul3(v3(155,173,56),lit));
    return blend3(cable,bark,plant);
}
// Reuse folded leaf geometry from bud to free flight.
static void leaf(V3 p,V3 dir,V3 side,float length,float variation){
    if(length<1.4f)return;
    V3 n=unit3(cross3(dir,side));
    V3 tint=blend3(v3(12,75,41),v3(95,142,39),variation);
    Vert last[3];
    for(int j=0;j<=4;j++){
        float u=j*.25f,shape=u*(1-u)*length;
        V3 c=add3(add3(p,mul3(dir,u*length)),mul3(n,shape*.28f));
        V3 v=mul3(side,.64f*shape);
        Vert ring[3]={vertex(sub3(c,v),mul3(tint,.48f)),
                      vertex(add3(c,mul3(n,.26f*shape)),add3(tint,v3(67,76,23))),
                      vertex(add3(c,v),tint)};
        for(int k=0;k<3;k++){
            if(j&&k<2)quad3(last[k],last[k+1],ring[k+1],ring[k]);
            last[k]=ring[k];
        }
    }
}
static void bud(V3 origin,V3 tangent,int id,float growth,float age,float fade){
    if(growth<.01f)return;
    float seed=fract(id*.61803399f),w=fract(id*.3321f);
    V3 radial=unit3(v3(origin.x,0,origin.z));
    V3 around=cross3(v3(0,1,0),radial);
    float distance=age*(558+993*seed)/(1+age*.59f);
    V3 shift=mul3(radial,distance); shift.x*=1.62f;
    shift.y=age*(311*age-722*w);
    for(int j=0;j<2;j++){
        V3 d=unit3(add3(add3(mul3(around,j?-.91f:.74f),mul3(radial,.39f+.67f*w)),v3(0,seed-(j?.99f:.24f),0)));
        d=rotate(d,around,age*(5+seed*6));
        V3 n=unit3(cross3(d,tangent));
        float len=(46+seed*62)*growth*fade*smooth(1.1f,.55f,age)*(j?.72f:1);
        leaf(add3(origin,mul3(shift,j?.77f:1)),d,n,len,w);
    }
}

// Shared parallel-transport sweep for the coils and the street feeders.
static __attribute__((noinline)) void tube(Vert *prev,int first,int cap,V3 point,V3 north,V3 east,
        float radius,float plant,float twist,int i,int sides){
    V3 eye=view3(point);
    Vert ring[SIDES];
    for(int j=0;j<sides;j++){
        float a=2*PI*j/sides;
        V3 n=add3(mul3(north,cosf(a)),mul3(east,sinf(a)));
        float ridge=cosf(3*a-twist);
        float r=radius*(1+.23f*plant*ridge);
        V3 color=surface(n,eye,i,j,plant,ridge);
        if(sides!=SIDES)color=mul3(color,.47f);
        ring[j]=vertex(add3(point,mul3(n,r)),color);
    }
    Vert cut=vertex(point,blend3(v3(238,230,206),v3(250,223,99),plant));
    for(int j=0;j<sides;j++){
        int next=(j+1)%sides;
        if(!first)quad3(prev[j],prev[next],ring[next],ring[j]);
        if(cap)tri3(ring[j],ring[next],cut);
    }
    for(int j=0;j<sides;j++)prev[j]=ring[j];
}
static void cables(const Frame *f){
    float surface=1000-f->sink;
    uint32_t seed=7137287;
    float tension=smooth(27.35f,28.86f,f->t);
    float retract=smooth(31.08f,32.12f,f->t);
    if(retract>=1)return;
    for(int i=0;i<34;i++){
        float start=22+5.4f*rnd(&seed),speed=3.25f+2.85f*rnd(&seed);
        float offset=rnd(&seed)*2*PI;
        float spread=384+632*rnd(&seed);
        float twist=rnd(&seed),amp=47+149*rnd(&seed),rad=5+13*rnd(&seed);
        float base=2*PI*(i*.381966f)+.12f*offset;
        float end=360+417*rnd(&seed);
        float p=mixf(smooth(start,start+speed,f->t),1,tension)*(1-retract);
        if(p<=0)continue;
        float rx=spread*cosf(base),rz=spread*sinf(base);
        // Route slack outside the knees and lock the ends to the back plates.
        float side=copysignf(1,rx);
        V3 root=v3(rx,surface,rz),lock=posed(0,v3(side*(73+64*twist),165+(end-360)*.61f,-51));
        V3 last=root,north=v3(cosf(base),0,sinf(base));
        Vert prev[SIDES];
        enum { POINTS=38 };
        for(int k=0;k<=POINTS;k++){
            float z=p*k/POINTS;
            float theta=base+z*(2+twist*2+.4f*(f->t-start));
            float tail=offset+z*(4+twist*4)+f->t*.83f;
            float r=mixf(spread,208,smooth(0,1,z))+
                amp*sinf(z*PI)*sinf(tail);
            float high=end*z+147*sinf(z*PI*2)+95*sinf(offset+z*5)*sinf(PI*z);
            if(i%4==0)high+=540*z;
            // Pull taut along the grate-to-lock vector.
            V3 path=blend3(root,lock,z);
            float arc=sinf(PI*z)*(1-retract);
            path.x+=side*arc*(150+amp);
            path.y-=arc*(i%4?amp*.8f:495+amp);
            path.z-=arc*309;
            V3 q=blend3(v3(r*cosf(theta),surface-high+f->sink*z,r*sinf(theta)),path,tension);
            V3 tangent=k?unit3(sub3(q,last)):v3(0,-1,0),east=unit3(cross3(tangent,north));
            north=cross3(east,tangent);
            tube(prev,!k,0,q,north,east,rad,0,0,0,6);
            last=q;
        }
    }
}
static void tendril(const Frame *f,int i){
    Coil c=coil[i];
    float t=f->t,progress=smooth(c.start,c.stop,t);
    if(progress<=0)return;
    float taut=smooth(28.5f,29.93f,t),fade=smooth(44,42,t);
    V3 center[N+1];
    int limit=(int)ceilf(progress*N);
    for(int k=0;k<=limit;k++)center[k]=path(i,fminf(progress,(float)k/N),t,progress,taut);
    V3 normal=v3(cosf(c.bearing),0,-sinf(c.bearing));
    for(int part=0;part<PARTS;part++){
        int start=part*STEPS;
        if(start>=limit)break;
        Break b=burst(center[limit==N?start+STEPS/2:start],t,i*PARTS+part);
        Vert prev[SIDES];
        for(int m=0;m<=STEPS&&start+m<=limit;m++){
            int k=start+m;
            float u=fminf(progress,(float)k/N),local=m*(2.f/STEPS)-1;
            V3 p=center[k],tangent=unit3(sub3(center[k<limit?k+1:k],center[k?k-1:k]));
            V3 side=unit3(cross3(tangent,normal));
            normal=cross3(side,tangent);
            float plant=green(u,t,i),h=sinf(29*u+i*3),twist=53*u+2*i+1.32f*h;
            float grow=sat(progress*17);
            float radius=c.radius*grow*fade*(1-u*.16f)*(1+.21f*plant*h+.04f*plant);
            radius*=mixf(1,.07f,smooth(.13f,0,u)*smooth(30,33,t));
            if(k%6==3&&k<N-4){
                float growLeaf=plant*smooth(35.7f,38.7f,t+.37f*h);
                V3 pos=add3(p,mul3(unit3(v3(p.x,0,p.z)),.82f*radius));
                bud(pos,tangent,i*N+k,growLeaf,b.age,fade);
            }
            V3 point=moved(p,b,local);
            float angle=b.angle+.68f*local*smooth(0,.28f,b.age);
            V3 north=rotate(normal,b.axis,angle);
            V3 east=rotate(side,b.axis,angle);
            int cut=(m==0||m==STEPS)&&b.age>0;
            tube(prev,!m,cut||!k||k==limit,point,north,east,radius,plant,twist,i,SIDES);
        }
    }
}
void tether(const Frame *f){
    opening=pose(fminf(f->t,40.247f));
    cables(f);
    for(int i=0;i<COUNT(coil);i++)tendril(f,i);
}
