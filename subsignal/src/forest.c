// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// River in eye-height units, +Y up, +Z downstream.
#include "mesh.h"
#include <arm_neon.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

typedef V3 Pt;
typedef uint32_t Ink;
#define P v3
#define A add3
#define M mul3
#define S sub3
#define U unit3
#define C cross3
#define D dot3
typedef struct {unsigned seed; int ng,nf,farStart,farEnd;} Terrain;
BUFFER(Terrain,grove3);
#define grove3 GET(grove3)
static float rng(float a,float b){return a+(b-a)*randf(++grove3.seed);}
#define R rng
static Pt perturb(float x,float y,float z){return P(R(-x,x),R(-y,y),R(-z,z));}
static Pt polar(float a,float r,float y){return P(cosf(a)*r,y,sinf(a)*r);}
enum { GRAIN=256 };
BUFFER(float,flecks,[GRAIN][GRAIN]);
#define flecks GET(flecks)
#define texture(x,y) noise2(GRAIN,flecks,x,y)
static float axis(float z){return 1.55f*sinf(.180f*z)+.62f*sinf(.35f*z+1);}
static float bank(float z,int side){
    return 1.39f+smooth(18,23,z)*smooth(66,60,z)*.57f
           +side*.31f*sinf(z*.94f);
}
static float cliff(float x){
    return 70.5f+1.28f*sinf(.85f*x)+7.1f*smooth(.1f,-2.8f,x);
}
static float land(float x,float z){
    float w=x-axis(z),d=fabsf(w)-bank(z,w<0?-1:1);
    return -.07f+d*(.32f+.157f*cosf(z*1.6f+x))+.116f*sinf(x*6.58f+z*1.3f);
}
static Ink tint(Ink c,float v){
    return rgb(((c>>16)&255)*v,((c>>8)&255)*v,(c&255)*v);
}
static const Pt up={0,1,0};
enum { MAX_G=18000,MAX_FACE=1100000 };
typedef struct {Pt a,b,c; Ink col;} Face;
typedef struct {Pt lo,hi;int start,end;} Batch;
BUFFER(Batch,groups,[MAX_G]);
#define groups GET(groups)
BUFFER(Face,faces,[MAX_FACE]);
#define faces GET(faces)
static void begin(void){
    assert(grove3.ng<MAX_G);
    groups[grove3.ng++]=(Batch){P(1e5,1e5,1e5),P(-1e5,-1e5,-1e5),grove3.nf,grove3.nf};
}
static inline void bounds(Batch *b,Pt p){
    b->lo=P(fminf(p.x,b->lo.x),fminf(p.y,b->lo.y),fminf(p.z,b->lo.z));
    b->hi=P(fmaxf(p.x,b->hi.x),fmaxf(p.y,b->hi.y),fmaxf(p.z,b->hi.z));
}
static void facet(Pt a,Pt b,Pt c,Ink col){
    assert(grove3.nf<MAX_FACE);
    if(!grove3.farStart)col=composite(0x061328,col,184);
    faces[grove3.nf++]=(Face){a,b,c,col};
    Batch *g=groups+grove3.ng-1;
    g->end=grove3.nf;bounds(g,a);bounds(g,b);bounds(g,c);
}
static void panel(Pt a,Pt b,Pt c,Pt d,Ink col){
    facet(a,b,c,col);facet(a,c,d,col);
}
static void logwood(Pt a,Pt b,float ra,float rb,int n,Ink base){
    Pt dir=U(S(b,a)),u=U(C(dir,fabsf(dir.y)>.9f?P(.8f,0,.4f):up)),v=C(dir,u);
    Pt p=A(a,M(u,ra)),q=A(b,M(u,rb));
    for(int j=1;j<=n;j++){
        float t=j*2*PI/n;
        Pt nor=A(M(u,cosf(t)),M(v,sinf(t)));
        Pt l=A(a,M(nor,ra)),k=A(b,M(nor,rb));
        Ink col=tint(base,(.74f+.47f*nor.x+.38f*nor.y+.28f*nor.z)*R(.89f,1.12f));
        panel(p,q,k,l,col);
        p=l;q=k;
    }
}
// Diamonds folded along the midrib.
static void blade(Pt a,Pt b,float arc,float width,Ink col){
    Pt mid=A(blend3(a,b,.5f),P(0,arc,0));
    Pt d=M(U(C(up,S(b,a))),width);
    Pt m=A(mid,P(0,-.42f*width,0));
    panel(mid,a,A(m,d),b,col);
    panel(mid,a,S(m,d),b,tint(col,.68f));
}
static void orchid(Pt p,float size,int bloom){
    for(int k=0;k<13;k++){
        float a=k*2.4f,s=size*R(.56f,1.1f);
        Pt q=A(p,polar(a,s*(1-k*.052f),s*(R(.09f,.32f)+.062f*k)));
        Ink g=mixc(0x156645,0xb2bd28,R(0,.84f));
        if(bloom&&k>=8)g=0xff4524;
        blade(p,q,s*.3f,size*R(.051f,.14f),g);
    }
}
static void stone(Pt p,float s,Ink base){
    Pt q=A(p,P(R(-.22f,.22f)*s,R(.3f,.74f)*s,0));
    logwood(A(p,P(0,-.43f*s,0)),q,s,s*.64f,7,base);
    logwood(q,A(q,P(0,s*.23f,0)),s*.68f,0,7,mixc(base,0x85ad24,R(.1f,.85f)));
}
static void liana(Pt from,float len,float thick){
    float a=R(0,6);
    Pt p=from;
    for(int i=1;i<=11;i++){
        float u=i/11.f;
        Pt q=A(from,polar(a+5*u,.17f*sinf(u*4.7f),-u*len));
        logwood(p,q,thick,thick*.95f,3,0x37562a);
        if(!(i&1))blade(p,A(p,polar(i*2.4f+a,.21f,-.16f)),.06f,.066f,0x94bd29);
        p=q;
    }
}
// Reuse the same leaf geometry for the crown, the river and epiphytes.
static void crown(Pt p,float r){
    for(int i=0;i<6;i++)orchid(A(p,perturb(.52f*r,.4f*r,.52f*r)),r*.62f,0);
}
static void trunk(Pt p,float r,int dir,int rich){
    Pt top=A(p,P(R(-.86f,.86f),8,R(-.7f,.7f)));
    Ink bark=mixc(0x303035,0x54553b,R(0,1));
    logwood(p,top,r*1.24f,.4f*r,11,bark);
    for(int k=0;k<7;k++){
        Pt foot=A(p,polar(k*.9f,r*R(2.6f,5.2f),-r*.44f));
        logwood(A(p,P(0,r*3,0)),foot,r*.71f,.035f,5,0x52582d);
    }
    for(int k=0;k<(rich?5:3);k++){
        Pt a=blend3(p,top,R(.32f,.85f));
        Pt b=A(a,polar(R(-2.28f,2.28f)+(dir>0?PI:0),R(1.51f,3.28f),R(.45f,1.44f)));
        logwood(a,b,r*.54f,.052f,6,bark);
        crown(b,R(.9f,1.88f));
        if(rich&&k<3)liana(b,R(1.35f,3.6f),.019f);
    }
}
static void terrain(int side,float z){
    Pt prev[15];
    for(int i=0;i<=5;i++){
        float zz=z+i*.2f;
        Pt next[15];
        for(int k=0;k<15;k++){
            float x=axis(zz)+side*k*.593f;
            float y=land(x,zz);
            next[k]=P(x,y,zz);
        }
        for(int k=1;i&&k<15;k++){
            if(zz>cliff(next[k].x))continue;
            Ink b=mixc(0x193a28,0x516229,R(.01f,.61f));
            panel(prev[k-1],next[k-1],next[k],prev[k],b);
        }
        memcpy(prev,next,sizeof next);
    }
}
static void grove(void){
    for(int j=-5;j<80;j++){
        float z=j;
        grove3.seed=hash32(j+2026);
        for(int s=-1;s<=1;s+=2){
            begin();terrain(s,z);
            for(int i=0;i<3;i++){
                float zz=z+R(.05f,.96f);
                float x=axis(zz)+s*(i==0?R(2.18f,3.7f):R(3.67f,8.2f));
                if(zz>=cliff(x)-.6f)continue;
                if(zz>20&&zz<63)x+=s*(3.8f+2.6f*sinf(zz*.51f+s));
                float r=R(.24f,.67f);
                if(i==0&&j%2==0)continue;
                begin();trunk(P(x,land(x,zz)-.19f,zz),r,s,i<2);
            }
            for(int i=0;i<8;i++){
                float zz=z+R(0,1);
                float x=axis(zz)+s*(bank(zz,s)+R(.12f,1.7f));
                if(zz>=cliff(x))continue;
                Pt p=P(x,land(x,zz),zz);
                float size=R(.19f,.54f);
                begin();
                stone(p,size,0x37463d);
                if(i<4){
                    Pt root=A(p,P(0,.18f*size,0));
                    float scale=R(.32f,.83f);
                    orchid(root,scale,R(0,1)<.13f);
                    if(!i)orchid(A(root,P(0,.24f,0)),scale*1.42f,0);
                }
            }
            if(j%2==0&&z<68){
                begin();
                float x=axis(z)+s*R(.06f,1.1f);
                stone(P(x,-.097f,z),R(.13f,.28f),0x394145);
            }
        }
    }
}
static void understory(void){
    grove3.seed=951916;
    static const float arches[][3]={
        {12.82f,1.46f,.95f},{21.15f,1.08f,.83f},{27.72f,1.03f,.39f},{33.79f,1.57f,.54f},
        {40.25f,1.32f,.98f},{47.9f,1.09f,.84f},{55.6f,1.16f,.55f},{59.74f,1.22f,.47f},
        {65.45f,1.55f,1.11f},{72.85f,1.6f,1.56f}};
    for(int i=0;i<COUNT(arches);i++){
        begin();
        float z=arches[i][0],s=i%2?-1:1;
        Pt q=P(axis(z)+s*arches[i][2],arches[i][1]+1.36f,z);
        Pt b=A(q,P(3*s,.74f,.43f));
        logwood(b,q,.19f,.054f,7,0x3f5226);
        for(int j=0;j<8;j++){
            Pt a=blend3(q,b,j*.087f);
            liana(a,R(.84f,1.86f),R(.011f,.024f));
            if(j&1)crown(A(a,P(0,.28f,0)),.74f);
        }
    }
}
// Both shadow coordinates stay constant along a light ray.
enum { SHX=1024, SHZ=4096 };
BUFFER(uint8_t,sunspot,[SHZ][SHX]);
#define sunspot GET(sunspot)
static const float SX=.84f,SZ=1.09f;
static Pt light_vertex(Pt p){
    return P((p.x-p.y*SX+12)*42,(p.z-p.y*SZ+12)*42,p.y);
}
static void dapple(void *ctx,size_t row){
    (void)ctx;
    // Filter canopy at three scales for sun and skylight.
    float y=row/42.f;
    for(int i=0;i<SHX;i++){
        float x=i/42.f;
        float f=.55f*texture(x*1.5f,y*1.5f)+.3f*texture(x*4,y*4)+.15f*texture(x*12,y*12);
        float speck=smooth(.45f,.73f,f);
        sunspot[row][i]=(unsigned char)(255*speck);
    }
}
// Rock and ballistic water sheets share the same terrace lips.
static void falls(float t,float eye){
    static const signed char springs[][2]={{-16,2},{-26,3},{39,4},{49,5},{-61,3}};
    for(int i=0;i<COUNT(springs);i++){
        float z=abs(springs[i][0]),s=copysignf(1,springs[i][0]);
        if(t>=0&&(z>eye+21||eye>z+10))continue;
        grove3.seed=i+341;
        Pt run=P(.57f*s,0,1.50f),span=P(-.79f*s,0,.61f);
        Pt root=P(axis(z)+s*.85f,0,z);
        for(int k=1;k<=springs[i][1];k++){
            float h=.18f*k*k+.09f*k,drop=.18f*(2*k-1)+.09f;
            Pt lip=A(root,M(run,k));lip.y=h;
            begin();
            if(t<0){
                for(int j=-3;j<=2;j++){
                    Pt p=A(A(lip,M(run,.36f)),M(span,.34f*j));
                    p.y-=.21f;
                    logwood(p,P(p.x+s*.59f,-.3f,p.z),.54f,.65f,6,0x405035);
                    stone(p,abs(j)>1?.46f:.22f,0x394737);
                    if(abs(j)>1)orchid(A(p,P(0,.24f,0)),j>0?.43f:.71f,0);
                    if(j==2)liana(A(p,M(span,.51f)),h,.016f);
                }
            }else for(int j=0;j<62;j++){
                float w=(j-31)*.026f,r=R(.22f,.31f),base=R(.14f,.76f);
                Pt a,b;
                for(int l=0;l<=16;l++){
                    // First eight segments fall, then fan out to the next curved lip.
                    float u=fminf(1,l/8.f),p=sinf(t*14-l*1.3f+j),pool=fmaxf(0,l-8)*.125f;
                    float flow=mixf(r*u,1,pool)-.53f*w*w;
                    float width=.95f+1.55f*pool*(1-pool);
                    Pt c=A(S(lip,M(run,flow)),M(span,w*width+.012f*p));
                    c.y-=drop*u*u;
                    if(pool)c.y+=.08f*sq(p)*(1-pool)-(k==1?.08f*pool:0);
                    Pt d=A(c,M(span,.043f+.014f*p));
                    float light=pool?.06f+1.2f*sq(1-pool):base+.14f*u*u;
                    if(l)panel(a,b,d,c,mixc(0x086770,0xf3ffff,light+.25f*p));
                    a=c;b=d;
                }
            }
        }
    }
}
// Three folded ridges behind the grove, outside the local shadow volume.
static void ridges(void){
    for(int i=0;i<3;i++){
        float r=1+1.4f*i;
        Pt prev[5];
        for(int j=-320;j<=320;j++){
            if(!(j&31))begin();
            float f=j*.132f+42*i;
            float h=(14+21*i)*(.09f+.73f*texture(f*.29f,i)+.25f*texture(f,1)+R(0,.061f));
            Pt p;
            for(int k=0;k<5;k++){
                float u=k*.25f;
                Pt q=P(j*.51f*r,h*u,63+r*(31+6*u+7*texture(f*.38f,i)+R(-.31f,.31f)));
                if(k&&j>-320){
                    float light=.11f+.23f*i+.21f*(1-u)+.036f*(q.y-prev[k].y)/r;
                    Ink col=mixc(0x123a48,0xc1e3ff,light+.16f*texture(f*2,k));
                    panel(prev[k-1],prev[k],q,p,col);
                }
                if(k)prev[k-1]=p;
                p=q;
            }
            prev[4]=p;
        }
    }
}
void forest_init(void){
    if(grove3.ng)return;
    grove();understory();grove3.seed=1019216;
    for(int y=0;y<GRAIN;y++)for(int x=0;x<GRAIN;x++)flecks[y][x]=R(0,1);
    falls(-1,0);
    parallel(SHZ,NULL,dapple);
    grove3.farStart=grove3.ng;ridges();grove3.farEnd=grove3.ng;
}

typedef struct {
    Pt eye,forward,right,up;
    float lens,cx,cy;
    float sunX,sunY;
    const Frame *frame;
} View;
static View ride(const Frame *f){
    float t=f->t;
    float run=travel(t,40.8f,42.5f);
    float z=1.8f+.39f*(t-33.5f)+3.46f*run-.068f*sinf(t*1.74f)
           +1.52f*smooth(44,46,t)+2.18f*smooth(49,51,t)+1.26f*smooth(54,56,t)
           -2.6f*smooth(54.5f,58,t);
    float depart=smooth(54.8f,59.3f,t);
    float over=smooth(40.7f,43.9f,t)*(1-smooth(55,58.3f,t));
    float orbit=over*sinf(f->yaw),low=skim(t);
    float bend=.32f*(axis(z+3)-axis(z));
    float x=axis(z)+.33f*sinf(.91f*t)-.34f*orbit+depart*(z-66)*.11f;
    float yaw=atanf(bend)+orbit*.79f+.10f*sinf(t*.81f);
    // Orbit from downstream, then accelerate with the river.
    float swing=1-smooth(41.83f,42.81f,t);
    float turn=swing*(f->yaw-PI);
    x-=sinf(turn)*1.03f;
    z+=(1-cosf(turn))*1.2f;
    yaw=yaw*(1-swing)+turn;
    yaw=mixf(yaw,.03f,depart);
    float pitch=over*(.91f*f->pitch)+.067f*sinf(t*.77f)+mixf(-.14f,.043f,smooth(38,42,t));
    pitch=mixf(pitch,.21f-.22f*smooth(57,60,t),depart);
    float y=1.1f+.16f*sinf(t*1.46f)+.13f*sinf(z*.39f)+.78f*depart+.92f*sinf(f->pitch)
             +.52f*over*smooth(.10f,.26f,f->pitch);
    float lens=mixf(746,f->lens,over);
    pitch=mixf(pitch,f->pitch,low);
    y=mixf(y,.25f+sinf(pitch)*lens/f->h,low);
    Pt forward=P(sinf(yaw)*cosf(pitch),-sinf(pitch),cosf(yaw)*cosf(pitch));
    Pt right=P(cosf(yaw),0,-sinf(yaw)),top=C(forward,right);
    View v={P(x,y,z),forward,right,top,lens,
        512+(f->x-512)*over*.58f,mixf(390,f->y+f->pivot*.001f*f->h,low),0,0,f};
    Pt sun=P(SX,1,SZ);
    float g=lens/fmaxf(.61f,D(sun,forward));
    v.sunX=v.cx+D(sun,right)*g;v.sunY=v.cy-D(sun,top)*g;
    return v;
}

// Clip in positive-Z eye space before perspective division.
enum { JOBS=33,ROWS=16,STRIPS=H/ROWS, MAX_RASTER=16384, BIN=8192 };
static const float far_clip=16.3f,near_clip=.098f;
typedef struct {
    _Alignas(128) int n,counts[STRIPS];
    unsigned short bin[STRIPS][BIN];
    Face queue[MAX_RASTER];
} Slice;
BUFFER(Slice,chunks,[JOBS]);
#define chunks GET(chunks)
BUFFER(float,zbuf,[H][W]);
#define zbuf GET(zbuf)
BUFFER(Ink,field,[H][W]);
#define field GET(field)
static inline Pt local(const View *v,Pt a){
    Pt d=S(a,v->eye);
    return P(D(d,v->right),-D(d,v->up),D(d,v->forward));
}
static inline Pt project(const View *v,Pt a){
    float q=1/a.z;
    return P(v->cx+v->lens*a.x*q,v->cy+v->lens*a.y*q,q);
}
static inline void submit(Slice *s,Pt a,Pt b,Pt c,Ink col){
    if((a.x<0&&b.x<0&&c.x<0)||(a.x>W&&b.x>W&&c.x>W))return;
    if(a.y>b.y){Pt p=a;a=b;b=p;}
    if(b.y>c.y){Pt p=b;b=c;c=p;}
    if(a.y>b.y){Pt p=a;a=b;b=p;}
    if(c.y<=0||a.y>=H||c.y-a.y<.16f)return;
    if(fabsf((b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y))<(a.z<.095f?1.4f:.24f))return;
    assert(s->n<MAX_RASTER);
    s->queue[s->n]=(Face){a,b,c,col};
    int lo=fmaxf(a.y/ROWS,0),hi=fminf(c.y/ROWS,STRIPS-1);
    for(int k=lo;k<=hi;k++){
        assert(s->counts[k]<BIN);
        s->bin[k][s->counts[k]++]=s->n;
    }
    s->n++;
}
static void nearcut(Slice *s,const View *v,Pt a,Pt b,Pt c,Ink col){
    Pt corners[]={a,b,c},out[5],p=c;
    int n=0;
    for(int k=0;k<3;k++){
        Pt q=corners[k];
        if((p.z<near_clip)!=(q.z<near_clip))
            out[n++]=project(v,blend3(p,q,(near_clip-p.z)/(q.z-p.z)));
        if(q.z>=near_clip)out[n++]=project(v,q);
        p=q;
    }
    for(int i=2;i<n;i++)submit(s,out[0],out[i-1],out[i],col);
}
static void transform(void *ptr,size_t k){
    const View *v=ptr;
    Slice *s=chunks+k;
    memset(s->counts,0,sizeof s->counts);s->n=0;
    // Isolate distant ridges for haze through gaps in the canopy.
    int ridge=k==JOBS-1;
    if(ridge&&v->frame->t>57.1f)return;
    float limit=ridge?400:far_clip;
    for(int g=ridge?grove3.farStart:(int)k;g<(ridge?grove3.farEnd:grove3.ng);g+=ridge?1:JOBS-1){
        if(!ridge&&g>=grove3.farStart&&g<grove3.farEnd)continue;
        Batch *b=groups+g;
        if(b->lo.z>v->eye.z+limit+3||b->hi.z<v->eye.z-far_clip-3)continue;
        Pt mid=M(A(b->lo,b->hi),.5f),half=M(S(b->hi,b->lo),.5f);
        Pt m=local(v,mid);
        float radius=sqrtf(D(half,half));
        if(m.z+radius<near_clip||m.z-radius>limit)continue;
        if(fabsf(m.x)>.99f*m.z+radius*1.45f||fabsf(m.y)>.72f*m.z+radius*1.3f)continue;
        for(int i=b->start;i<b->end;i++){
            Face e=faces[i];
            Pt a=local(v,e.a),l=local(v,e.b),c=local(v,e.c);
            if(a.z>limit&&l.z>limit&&c.z>limit)continue;
            if(a.z>=near_clip&&l.z>=near_clip&&c.z>=near_clip)
                submit(s,project(v,a),project(v,l),project(v,c),e.col);
            else if(a.z>=near_clip||l.z>=near_clip||c.z>=near_clip)
                nearcut(s,v,a,l,c,e.col);
        }
    }
}
static inline int crop(float x,int limit){return x<0?0:x>=limit?limit-1:(int)x;}
static void raster(void *ptr,size_t k){
    (void)ptr;
    int first=(int)k*ROWS,last=first+ROWS;
    memset(zbuf+first,0,ROWS*sizeof zbuf[0]);
    memset(field+first,0,ROWS*sizeof field[0]);
    memset(stage+first,0,ROWS*sizeof stage[0]);
    for(int i=JOBS-1;i>=0;i--){
        Slice *s=chunks+i;
        for(int e=0;e<s->counts[k];e++){
            Face t=s->queue[s->bin[k][e]];
            Pt a=t.a,b=t.b,c=t.c;
            int begin=fmaxf(first,a.y+.5f),end=fminf(last,c.y+.5f);
            if(begin>=end)continue;
            Pt d=S(b,a),f=S(c,a);
            float det=d.x*f.y-d.y*f.x;
            float dzdx=(d.z*f.y-d.y*f.z)/det,dzdy=(d.x*f.z-d.z*f.x)/det;
            float ab=d.y>0?d.x/d.y:0,ac=f.x/f.y,bc=c.y>b.y?(c.x-b.x)/(c.y-b.y):0;
            for(int j=begin;j<end;j++){
                float y=j+.5f;
                float l=a.x+ac*(y-a.y),r=y<b.y?a.x+ab*(y-a.y):b.x+bc*(y-b.y);
                int left=fmaxf(0,fminf(l,r)+.5f),right=fminf(W,fmaxf(l,r)+.5f);
                if(left>=right)continue;
                float iz=a.z+dzdx*(left+.5f-a.x)+dzdy*(y-a.y);
                float *depth=zbuf[j];
                Ink *col=i==JOBS-1?stage[j]:field[j];
                int x=left;
                float32x4_t q=iz+(float32x4_t){0,1,2,3}*dzdx;
                for(;x<=right-4;x+=4){
                    float32x4_t old=vld1q_f32(depth+x);
                    vst1q_u32(col+x,vbslq_u32(vcgtq_f32(q,old),vdupq_n_u32(t.col),vld1q_u32(col+x)));
                    vst1q_f32(depth+x,vmaxq_f32(q,old));
                    q+=4*dzdx;
                }
                iz=q[0];
                for(;x<right;x++,iz+=dzdx){
                    if(iz>depth[x]){depth[x]=iz;col[x]=t.col;}
                }
            }
        }
        if(i==JOBS-1)memset(zbuf+first,0,ROWS*sizeof zbuf[0]);
    }
}

// Integrate fog rays against the foliage shadow map.
enum { STEP=4, NX=W/STEP, NY=H/STEP };
BUFFER(float,mist,[NY+1][NX+1]);
#define mist GET(mist)
static void scatter(void *ptr,size_t row){
    const View *v=ptr;
    float y=row*STEP;
    Pt d=A(v->forward,M(v->up,(v->cy-y)/v->lens));
    Pt o=light_vertex(v->eye);
    for(int i=0;i<=NX;i++){
        float x=i*STEP;
        Pt ray=A(d,M(v->right,(x-v->cx)/v->lens));
        float q=zbuf[crop(y,H)][crop(x,W)];
        float dist=1/fmaxf(.08f,fmaxf(-d.y/v->eye.y,q));
        Pt a=M(S(light_vertex(A(v->eye,ray)),o),dist*(1/24.f));
        float n=0,jitter=randf(i+row*NX);
        Pt p=A(o,M(a,.21f+.58f*jitter));
        for(int j=0;j<24;j++,p=A(p,a)){
            int sx=p.x,sy=p.y;
            n+=((unsigned)sx>=SHX||(unsigned)sy>=SHZ||sunspot[sy][sx]>49-8*p.z);
        }
        float angle=(v->sunX-x)/fmaxf(120,y-v->sunY);
        float rim=.36f+.32f*sinf(angle*33+v->eye.z*.18f)+.29f*sinf(angle*64);
        float sun=.28f+.72f*smooth(.4f,1,D(ray,P(.49f,.59f,.637f)));
        mist[row][i]=sun*(.45f+rim*.9f)*smooth(0,8,dist)*(.21f+n*.065f);
    }
}
static float veil(int x,int y){
    int i=x/STEP,j=y/STEP;
    float u=(x%STEP)*(1.f/STEP),v=(y%STEP)*(1.f/STEP);
    return mixf(mixf(mist[j][i],mist[j][i+1],u),mixf(mist[j+1][i],mist[j+1][i+1],u),v);
}
// Keep BGR in vector registers through the fog and bloom, clamp only at store.
typedef float32x4_t Light;
typedef unsigned char BGRA __attribute__((ext_vector_type(4)));
static inline Light unpack(Ink c){return __builtin_convertvector(__builtin_bit_cast(BGRA,c),Light);}
static inline Ink pack(Light c){
    uint16x4_t u=vqmovn_u32(vcvtq_u32_f32(c));
    return 0xff000000u|vget_lane_u32(vreinterpret_u32_u8(vqmovn_u16(vcombine_u16(u,u))),0);
}
static inline Light mix(Light a,Light b,float t){return a+(b-a)*t;}
static const Light amber={.4f,.82f,1,0};
static Ink radiance(Ink a,float power){return pack(unpack(a)+amber*power);}
static float spot(Pt p){
    Pt a=light_vertex(p);
    int x=(int)a.x,z=(int)a.y;
    if((unsigned)x>=SHX-1||(unsigned)z>=SHZ-1)return .36f;
    float gain=mixf(mixf(sunspot[z][x],sunspot[z][x+1],a.x-x),
                    mixf(sunspot[z+1][x],sunspot[z+1][x+1],a.x-x),a.y-z);
    return gain*(.54f/255.f);
}
static Light water(const View *v,Pt p,int x,int y,float q,Light base){
    // Anchor reflected ripples to the river, preserving perspective.
    float t=v->frame->t;
    float u=p.x,w=p.z;
    float flow=texture(u*2.93f+t*.55f,w*4.2f-t*.38f);
    float a=texture(6*u-t*.32f,26*w-t*1.6f+flow*3);
    float amp=.8f*a+.2f*flow,shift=(amp-.5f)*(118+139*q);
    float horizon=v->cy+v->forward.y*v->lens/v->up.y;
    int sx=crop(x+shift*.44f,W),sy=crop(1.86f*horizon-.86f*y+shift,H);
    float light=spot(p);
    Light refl=mix(unpack(field[sy][sx]),unpack(0xffebb0),smooth(.21f,.035f,zbuf[sy][sx]));
    Light aqua=mix(unpack(0x02313f),unpack(0x25a99b),.18f+flow*.36f+light*.43f);
    Light out=mix(mix(base,aqua,.83f),refl,sat(.43f-q*.28f));
    float shine=smooth(.64f,.9f,amp)*(.19f+.94f*light+.19f*flow);
    float foam=smooth(.95f,1,zbuf[y][x]/q)*smooth(.21f,.75f,a);
    return vminq_f32(out+amber*(132*shine+123*foam),vdupq_n_f32(255));
}
static void shade(void *ptr,size_t part){
    const View *v=ptr;
    float t=v->frame->t,open=smooth(55,57.08f,t);
    int start=part*16;
    for(int y=start;y<start+16;y++){
        Pt d=A(v->forward,M(v->up,(v->cy-y)/v->lens));
        float wq=-d.y/v->eye.y,zw=1/fmaxf(.04f,wq);
        Pt wbase=A(v->eye,M(d,zw)),wstep=M(v->right,zw/v->lens);
        for(int x=0;x<W;x++){
            float q=zbuf[y][x];
            Light c=unpack(field[y][x]);
            int wet=0;
            if(wq>q&&wq>.04f){
                Pt p=A(wbase,M(wstep,x-v->cx));
                if(p.z<68||p.z<cliff(p.x)){
                    c=water(v,p,x,y,wq,c);
                    q=wq;wet=1;
                }
            }
            float z=1/fmaxf(q,.04f);
            if(z<14&&!wet){
                Pt p=A(v->eye,M(A(d,M(v->right,(x-v->cx)/v->lens)),z));
                float k=spot(p)*smooth(14,8,z);
                c=vminq_f32(c+k*(c*(Light){.49f,1.39f,2.25f,0}+(Light){6,16,29,0}),vdupq_n_f32(255));
            }
            float glow=sat((x*.71f-y*.55f)*.0009f+.33f);
            Light horizon=mix(unpack(0x75bcbf),unpack(0xffdaa2),glow);
            horizon=mix(horizon,unpack(0x90c3ef),smooth(.15f,.47f,d.y));
            if(stage[y][x])horizon=mix(horizon,unpack(stage[y][x]),smooth(-.009f,.215f,d.y));
            Light sky=open>0?mix(horizon,unpack(pix[y][x]),open):horizon;
            Light fog=mix(unpack(0x328777),sky,smooth(2,17,z));
            float alpha=smooth(-1.35f,15,z);
            c=mix(c,fog,alpha);
            float shafts=veil(x,y)*(1-open);
            pix[y][x]=pack(c+amber*(52*shafts));
            stage[y][x]=pix[y][x]&(wet?~0u:0xffffffu); // alpha masks the wake
        }
    }
}
static void veil_figure(void *ptr,size_t part){
    const View *v=ptr;
    float t=v->frame->t,fade=smooth(36,38,t)*(1-smooth(56,59,t));
    int begin=part*16;
    for(int y=begin;y<begin+16;y++)for(int x=0;x<W;x++){
        float q=depth3[y][x];
        if(q<=0)continue;
        if(q<zbuf[y][x]*v->lens*.001f){
            pix[y][x]=mixc(pix[y][x],stage[y][x],fade);
        }else{
            float beams=veil(x,y)*fade;
            pix[y][x]=radiance(pix[y][x],beams*43);
        }
    }
}
// Emit both wakes at the hands, depth-tested against suit and banks.
static void wake(const Frame *f){
    float low=skim(f->t);
    if(low<=0)return;
    grove3.seed=1938;
    mirror(f,project3(P(0,724,0)));
    for(int j=0;j<2;j++){
        int h=2*j-1;
        Pt hand=posed(4+6*j,P(h*130,551,12));
        float drag=smooth(320,726,hand.y),alpha=low*(.24f+.76f*drag);
        for(int i=0;i<852;i++){
            float u=fract(R(0,1)+f->t*R(2.2f,3.8f)),v=R(0,1);
            float dz=u*R(763,1470),dx=h*(138+u*(153+345*v));
            float y=724-u*(1-u)*v*(i%3?98:648*drag);
            Pt a=P(mixf(dx,hand.x+h*u*260,drag)+R(-58,58),y,hand.z*.82f-dz);
            Pt b=project3(a);
            if(b.z<=0||b.z>2.5f||b.x<0||b.x>=W||b.y<0||b.y>=H||depth3[(int)b.y][(int)b.x]>b.z)continue;
            if(i%3?!(stage[(int)b.y][(int)b.x]>>24):zbuf[(int)b.y][(int)b.x]*f->lens*.001f>b.z)continue;
            a.z-=i%3?43:8;
            a.y+=v*(2*u-1)*(i%3?4:11);
            Pt c=project3(a);
            if(c.z>0)line(b.x,b.y,c.x,c.y,1.3f*b.z+.52f,i%3?0xa0e7d3:0xf1ffff,
                alpha*(1-u)*(i%3?.44f:1));
        }
    }
}
void forest(const Frame *f,int front){
    View v=ride(f);
    if(front){
        wake(f);
        parallel(H/16,&v,veil_figure);
        return;
    }
    int batch=grove3.ng,base=grove3.nf;
    falls(f->t,v.eye.z);
    parallel(JOBS,&v,transform);
    grove3.ng=batch;grove3.nf=base;
    parallel(STRIPS,&v,raster);
    parallel(NY+1,&v,scatter);
    parallel(H/16,&v,shade);
}
