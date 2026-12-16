// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// World-space cumulus, directional scattering and perspective-correct ICs.
#include "mesh.h"
#include "engine.h"
#include <arm_neon.h>
#include <stdlib.h>
#include <string.h>

#define SMALL __attribute__((minsize))
#define CALL __attribute__((noinline))
#define TINY SMALL CALL
static float next(unsigned *s) { return randf((*s)++); }

// World-space density and irradiance, traced anew from each camera.
enum { NX=320, NY=224, NZ=1008, VU=16, PLANE=NY*NX };
// The sun sweep replaces odd Z samples with irradiance.
BUFFER(uint16_t,field,[NZ/2*PLANE]);
#define field GET(field)
BUFFER(float,turbulence,[64][64][64]);
#define turbulence GET(turbulence)
static SMALL void make_noise(void){
    // Tileable 3-D fractional Brownian motion shared by all lobes.
    BUFFER(float,tile3,[64*64*64]);
#define tile3 GET(tile3)
    unsigned seed=211;
    for(int k=0;k<5;k++){
        int side=64>>k;
        float freq=1.f/(1<<k);
        for(int i=0;i<side*side*side;i++)tile3[i]=(next(&seed)-.5f)*1.75f*exp2f(k*.67f);
        const float (*f)[side][side]=(void*)tile3;
        for(int z=0;z<64;z++){
            int i=z>>k,j=(i+1)&(side-1);
            float a=smooth(0,1,z*freq-i);
            for(int y=0;y<64;y++)for(int x=0;x<64;x++)
                turbulence[z][y][x]+=mixf(noise2(side,f[i],x*freq,y*freq),noise2(side,f[j],x*freq,y*freq),a);
        }
    }
}

// Recursively branching lobes, eroded with fBm.
typedef struct {float x,y,z,r;} Ball;
// The occupancy masks reuse the lobe arena.
enum { RX=NX/8,RY=NY/8 };
typedef union {
    Ball balls[148000];
    uint64_t filled[NZ/2][RY+2];
} CloudWork;
BUFFER(CloudWork,air);
#define air GET(air)
BUFFER(int,count);
#define count GET(count)
static SMALL void lobe(unsigned *seed,Ball root,int level){
    if(count>=COUNT(air.balls))return;
    air.balls[count++]=root;
    if(!level||root.r<3)return;
    for(int i=0;i<5+2*level;i++){
        float arg=2*PI*next(seed), r=root.r*(.29f+.32f*next(seed));
        float zz=2*next(seed)-1;
        float d=(root.r-r*.38f)*sqrtf(1-zz*zz);
        Ball b={root.x+d*cosf(arg),root.y+d*sinf(arg),root.z+root.r*zz*.8f,r};
        lobe(seed,b,level-1);
    }
}
static TINY void cumulus(unsigned *seed,float x,float y,float z,float r){
    lobe(seed,(Ball){NX/2+x*VU,NY/2+y*VU,z*VU,r*VU},r>1.55f?3:2);
}
static TINY void weather(void){
    count=0;
    unsigned seed=77391;
    // Cliff shelf and high anvils.
    for(int i=0;i<185;i++){
        float x=next(&seed)*19-10,z=5.9f+next(&seed)*12;
        float r=.26f+next(&seed)*.72f;
        cumulus(&seed,x,1.03f+r-.15f*(z-6.f)+.28f*sinf(x+z*.7f),z,r);
    }
    static const Ball towers[]={
        {-7.35f,-2.14f,13,2.04f},{-6.3f,-.32f,12,1.24f},{6.85f,-2.46f,14.2f,2.12f},
        {4.83f,-.77f,13,1.1f},{-1.55f,1.48f,7.5f,1.16f},{1,1.94f,7.5f,1.21f}};
    for(int i=0;i<COUNT(towers);i++){
        Ball b=towers[i];
        cumulus(&seed,b.x,b.y,b.z,b.r);
    }
    // Conceal the rift behind the near lip.
    unsigned edge=4773;
    for(int i=0;i<46;i++){
        float x=next(&edge)*5-2.5f,z=7.75f+next(&edge)*3.4f;
        float r=.23f+.43f*next(&edge);
        float y=.16f+r+.32f*sinf(x*1.79f+z*1.54f);
        cumulus(&edge,x,y,z,r);
    }
    // An overhead tunnel after the dive.
    for(int i=0;i<321;i++){
        float z=7.7f+next(&seed)*55;
        float phi=next(&seed)*2*PI;
        float r=.58f+next(&seed)*1.41f;
        float rad=2.19f+next(&seed)*2.73f+r;
        float x=rad*cosf(phi),y=rad*sinf(phi)+2.1f;
        if(z<21&&y<1&&fabsf(x)<5)continue;
        cumulus(&seed,x,y,z,r);
    }
}

static SMALL void density(int z){
    float d[NY][NX];
    for(int y=0;y<NY;y++)for(int x=0;x<NX;x++)d[y][x]=-18;
    for(int j=0;j<count;j++){
        Ball b=air.balls[j];
        float dz=z-b.z, rr=b.r*b.r-dz*dz, k=.5f/b.r;
        if(rr < -15*b.r)continue;
        int r=(int)(b.r+8);
        int l=fmaxf(0,b.x-r),end=fminf(NX,b.x+r);
        int top=fmaxf(0,b.y-r),bottom=fminf(NY,b.y+r);
        for(int y=top;y<bottom;y++){
            float dy=y-b.y, f=rr-dy*dy;
            for(int x=l;x<end;x++){
                float dx=x-b.x;
                d[y][x]=fmaxf(d[y][x],(f-dx*dx)*k);
            }
        }
    }
    for(int y=0;y<NY;y++){
        float *noise=turbulence[z&63][y&63];
        float fy=sat(fminf(y,NY-1-y)/15.f)*sat(fminf(z,NZ-1-z)/15.f);
        float tunnel=smooth(7,11,z/(float)VU);
        float dy=y-NY/2-2.1f*VU;
        float radius=1.23f+.46f*cosf(z*.036f);
        for(int x=0;x<NX;x++){
            float dx=x-NX/2;
            float hole=sat((sqrtf(dx*dx+dy*dy)/VU-radius)*2);
            float a=sat(.31f+.195f*(d[y][x]+1.16f*noise[x&63]));
            float edge=fy*sat(fminf(x,NX-1-x)/15.f);
            uint16_t v=(unsigned)(255*a*edge*mixf(1,hole,tunnel));
            uint16_t *voxel=field+(z/2)*PLANE+y*NX+x;
            if(z&1)*voxel|=v<<8;
            else *voxel=v;
        }
    }
}

static void density_pair(void *unused,size_t slab){
    (void)unused;
    density(2*slab);
    density(2*slab+1);
}
static SMALL void light_field(void){
    // Upwind Beer absorption along the sun and zenith directions.
    BUFFER(float,lights,[2][NY+1][NX+1]);
#define lights GET(lights)
    for(int y=0;y<=NY;y++)for(int x=0;x<=NX;x++)lights[0][y][x]=lights[1][y][x]=1;
    for(int z=NZ-1;z>=0;z--){
        float ambient[NX];
        for(int x=0;x<NX;x++)ambient[x]=1;
        for(int y=0;y<NY;y++){
            float *sun=lights[z&1][y], *flat=lights[z&1][y+1], *dst=lights[1-(z&1)][y+1];
            uint16_t *row=field+PLANE*(z/2)+y*NX;
            for(int x=0;x<NX;x++){
                float a=((z&1)?row[x]>>8:row[x]&255)/255.f;
                float beam=mixf(mixf(sun[x],sun[x+1],.58f),mixf(flat[x],flat[x+1],.58f),.13f);
                dst[x]=.026f+.974f*beam*(1-a*.36f);
                float ao=ambient[x];
                ambient[x]=ao*(1-a*.096f);
                float spill=.21f/(1+.018f*((x-NX/2)*(x-NX/2)+(y-NY/2)*(y-NY/2))/(float)(VU*VU));
                float l=.026f+.23f*ao+.707f*beam+.16f*(1.f-y/(float)NY)+.4f*spill;
                if(!(z&1))row[x]=(row[x]&255)|((unsigned)(255*sat(l))<<8);
            }
        }
    }
}

static SMALL void occupancy(void *unused,size_t z){
    (void)unused;
    for(int y=0;y<NY;y+=8)for(int x=0;x<NX;x+=8){
        uint16x8_t mask={0};
        for(int i=0;i<8;i++)mask=vorrq_u16(mask,vld1q_u16(field+PLANE*z+(y+i)*NX+x));
        if(vmaxvq_u16(vandq_u16(mask,vdupq_n_u16(255))))
            for(int j=y/8;j<=y/8+2;j++)air.filled[z][j]|=7ull<<(x/8);
    }
}
static void make_boards(void);
SMALL void cloud_init(void){
    make_boards();make_noise();weather();
    parallel(NZ/2,NULL,density_pair);
    light_field();
    memset(air.filled,0,sizeof air.filled);
    parallel(NZ/2,NULL,occupancy);
    for(int z=0;z<=NZ/2-8;z++)for(int y=1;y<=RY;y++)
        for(int k=1;k<8;k++)air.filled[z][y]|=air.filled[z+k][y];
}
typedef struct {float t,cx,cy,flight,twist,dusk;} Air;
static SMALL uint32_t ramp(const uint32_t *c,float u,int n){
    float x=sat(u)*(n-1);
    int i=x;
    return i<n-1?mixc(c[i],c[i+1],x-i):c[n-1];
}
static void heavens(Air s){
    gradient(mixc(0x23317b,0x0a0a22,s.dusk),mixc(0xe2957c,0x351637,s.dusk));
    glow(s.cx,s.cy,1030,525,mixc(0xf59636,0x81204a,s.dusk),.36f);
    glow(s.cx,s.cy,72,72,mixc(0xffd994,0x7c234e,s.dusk),.46f);
}

// Joint 8.8 interpolation of density and irradiance.
static inline uint32_t pair(const uint16_t *v){
    uint32_t p;
    memcpy(&p,v,sizeof p);
    return p;
}
static inline uint16x4_t bilinear(const uint16_t *p,unsigned fx,unsigned fy){
    uint32x2_t samples={pair(p),pair(p+NX)};
    uint16x8_t z=vmovl_u8(vreinterpret_u8_u32(samples));
    uint16x4_t a=vget_low_u16(z);
    uint16x4_t y=vshr_n_u16(vmla_n_u16(vshl_n_u16(a,8),vsub_u16(vget_high_u16(z),a),fy),8);
    return vshr_n_u16(vmla_n_u16(vshl_n_u16(y,8),vsub_u16(vext_u16(y,y,2),y),fx),8);
}

enum { STRIDE=2, RW=(W-1)/STRIDE+2, RH=(H-1)/STRIDE+2, DEPTH=18 };
typedef struct {uint32_t color,alpha; uint8_t veil[DEPTH+1];} Ray;
BUFFER(Ray,rays,[RH][RW]);
#define rays GET(rays)
typedef struct {
    Air s;
    float y,co,si,fade[DEPTH*8];
    uint32_t palette[2][256],haze[2];
} March;
static void trace(void *ctx,size_t j){
    const March *m=ctx;
    Air s=m->s;
    if(!j){heavens(s);return;} // independent sky job, joined before compose
    j--;
    float v=(STRIDE*j-s.cy)/680.f;
    for(int i=0;i<RW;i++){
        float u=(i*STRIDE-s.cx)/680.f;
        float dx=u*m->co+v*m->si, dy=v*m->co-u*m->si;
        float alpha=0,light=0,haze=0;
        float extinction=.83f*sqrtf(1+u*u+v*v);
        Ray *r=&rays[j][i];
        // World-anchored sample planes avoid swimming during flight.
        int z=(int)(s.flight*8)+1;
        float depth=z*(2.f/VU)-s.flight, phase=depth*8;
        int layer=1;
        for(;layer<=DEPTH&&alpha<=.994f;layer++){
            // The mask covers ±7 voxels plus bilinear taps at unit slope.
            float tail=0;
            int tx=floorf((NX*.5f+dx*(depth*VU+7))*.125f);
            int ty=floorf((m->y+dy*(depth*VU+7))*.125f);
            if((unsigned)(tx-1)<RX-2&&(unsigned)(ty-1)<RY-2&&z<=NZ/2-8&&
               fabsf(dx)<=1&&fabsf(dy)<=1&&!(air.filled[z][ty+1]>>(tx+1)&1)){
                depth+=1;z+=8;
            }else for(int n=0;n<8;n++,depth+=.125f,z++){
                float x=NX*.5f+dx*(depth*VU), y=m->y+dy*(depth*VU);
                int xi=floorf(x*256),yi=floorf(y*256);
                if(((unsigned)xi>=(NX-1)*256)|((unsigned)yi>=(NY-1)*256)|(z>=NZ/2))goto done;
                const uint16_t *p=field+(xi>>8)+(yi>>8)*NX+z*PLANE;
                if(!((pair(p)|pair(p+NX))&0xff00ffu))continue;
                uint16x4_t sample=bilinear(p,xi&255,yi&255);
                float density=vget_lane_u16(sample,0);
                if(density<=0)continue;
                float f=21*turbulence[(int)(z*8.666f)&63][(int)(y*4.333f)&63][(int)(x*4.333f)&63];
                float a=sat((density-68+f*.55f)*.008f)*extinction;
                float w=(1-alpha)*fminf(.86f,a)*m->fade[8*(layer-1)+n];
                if(n==7)tail=w;
                alpha+=w;
                haze+=depth*w;
                light+=(vget_lane_u16(sample,1)+.12f*f)*w;
            }
            // Fractional final step at the checkpoint.
            r->veil[layer]=(uint8_t)((alpha-phase*tail)*255+.5f);
        }
        done:
        for(;layer<=DEPTH;layer++)r->veil[layer]=(uint8_t)(alpha*255);
        r->alpha=256*alpha+.5f;
        float inv=1.f/fmaxf(.001f,alpha);
        float scatter=.11f/(.37f+u*u+v*v)-.104f;
        int l=bytecl((int)(light*inv*(1+scatter*smooth(65,68,s.t))));
        float aqua=smooth(762,260,i*STRIDE);
        unsigned c=mixc(m->palette[0][l],m->palette[1][l],aqua);
        unsigned fog=mixc(m->haze[0],m->haze[1],aqua);
        r->color=mixc(c,fog,smooth(1.2f,19,haze*inv)*.55f);
    }
}

static void compose(void *ctx,size_t j){
    (void)ctx;
    const Ray *top=rays[j/STRIDE], *bot=rays[j/STRIDE+1];
    unsigned v=(j%STRIDE)*256/STRIDE;
    uint32_t *dst=pix[j];
    unsigned color=composite(top[0].color,bot[0].color,v);
    int a=top[0].alpha*(256-v)+bot[0].alpha*v;
    for(int i=1;i<RW;i++){
        uint32_t c=composite(top[i].color,bot[i].color,v);
        int b=top[i].alpha*(256-v)+bot[i].alpha*v;
        for(int k=0;k<STRIDE;k++){
            int x=(i-1)*STRIDE+k;
            if(x<W)dst[x]=composite(dst[x],composite(color,c,k*256/STRIDE),(a*STRIDE+(b-a)*k)/(STRIDE*256));
        }
        color=c;a=b;
    }
}

static TINY void atmosphere(Air s){
    static const uint32_t light[]={0x1f2148,0x40457d,0x756ba1,0xb16d96,0xec7e6d,0xffae6c,0xffefb9};
    static const uint32_t dark[]={0x070623,0x162657,0x2b4771,0x633457,0xae355c,0xef6674,0xffb284};
    static const uint32_t ice[]={0x020821,0x0a2345,0x0b4a66,0x0e657f,0x1497aa,0x32b8cc,0x9cf6fb};
    float height=mixf(-3.12f,2.1f,smooth(62.4f,66.1f,s.t));
    March m={.s=s,.co=cosf(s.twist),.si=sinf(s.twist),.y=NY/2+height*VU};
    for(int i=0;i<256;i++){
        float b=i/255.f;
        uint32_t sun=ramp(light,b,7);
        m.palette[0][i]=mixc(sun,ramp(dark,b,7),s.dusk);
        m.palette[1][i]=mixc(sun,ramp(ice,b,7),s.dusk);
    }
    m.haze[0]=mixc(0xffbdab,0x782b4b,s.dusk);
    m.haze[1]=mixc(0xffbdab,0x174463,s.dusk);
    for(int i=0;i<DEPTH*8;i++){
        float d=((int)(s.flight*8)+1+i)*.125f-s.flight;
        m.fade[i]=smooth(.08f,.56f,d)*(1-smooth(13.5f,18,d));
    }
    parallel(RH+1,&m,trace);
    parallel(H,NULL,compose);
}
// Procedural dies with a full mip chain.
enum { TS=512, TYPES=4 };
BUFFER(uint32_t,boards,[TYPES][TS*TS*4/3]);
#define boards GET(boards)
static TINY void make_boards(void){
    const uint32_t metal[TYPES]={0x928aab,0x3e9bba,0xffb564,0xd4a187};
    const uint32_t die[]={0x204aca,0x26c7cb,0x275ae1,0x9b43cf,0xfa599d,0xf77938,0xffca65,0x77ebc4};
    for(int id=0;id<TYPES;id++){
        uint32_t *map=boards[id];
        for(int y=0;y<TS;y++)for(int x=0;x<TS;x++){
            int u=abs(x-256),v=abs(y-256);
            int d=u>v?u:v,m=u+v-d;
            int route=m-(d<162?0:d>192?30:d-162);
            float q=(512-x-y)*.002f;
            uint32_t c=mixc(0x0c0a29,metal[id],.16f+.16f*q);
            if(d>250||(d>126&&d<134))c=mixc(0x382744,metal[id],.58f+.72f*q);
            else if(d>132&&d<226&&m*5<d*4&&!(route&7))c=mixc(c,metal[id],.55f);
            if((id!=1||u>3)&&(id!=2||v>3)&&d<(id==3?88:118)){
                unsigned block=(x>>4)+31*(y>>5);
                float hue=sat(.45f+.32f*id+.002f*(y-x)+.18f*randf(block)-.53f*(id==1));
                c=mixc(0x100939,ramp(die,hue,8),(x&15)&&(y&31)?.48f+.47f*randf(block):.22f);
                if((y&3)==2||!(x&7))c=mixc(c,0xffeeba,.33f);
            }
            map[y*TS+x]=c;
        }
        for(int n=TS;n>1;n>>=1){
            uint32_t *nextmap=map+n*n;
            for(int y=0;y<n;y+=2)for(int x=0;x<n;x+=2){
                uint32_t *p=map+x+y*n;
                nextmap[x/2+y/2*(n/2)]=mixc(mixc(p[0],p[1],.5f),mixc(p[n],p[n+1],.5f),.5f);
            }
            map=nextmap;
        }
    }
}

typedef struct {float x,y;} P2;
typedef struct{
    V3 center,u,v,n;
    float halfw,halfh,size,cx,cy,vis,alpha,glint;
    uint32_t fog;
    int type;
} IC;
static CALL P2 project(IC *p,float x,float y,float z){
    V3 q=add3(add3(p->center,mul3(p->u,p->halfw*x)),add3(mul3(p->v,p->halfh*y),mul3(p->n,p->halfw*z)));
    float k=680.f/q.z;
    return (P2){p->cx+k*q.x,p->cy+k*q.y};
}
static inline uint32_t shade(IC *p,uint32_t c){return mixc(p->fog,c,p->vis);}
static CALL void face(IC *p,P2 a,P2 b,P2 c,P2 d,uint32_t color){
    quad(a.x,a.y,b.x,b.y,c.x,c.y,d.x,d.y,shade(p,color),p->alpha);
}
// Intersect each ray with the die, then resolve in its local axes.
static CALL void silicon(IC *p,P2 corners[4]){
    float top=H,bot=0;
    for(int j=0;j<4;j++){
        top=fminf(top,corners[j].y);
        bot=fmaxf(bot,corners[j].y);
    }
    int n=TS;
    uint32_t *map=boards[p->type];
    while(n>4&&n>2.8f*p->size){map+=n*n;n/=2;}
    float d=dot3(p->center,p->n);
    float sx=n*.5f/p->halfw,sy=n*.5f/p->halfh;
    float ox=n*.5f-dot3(p->center,p->u)*sx;
    float oy=n*.5f-dot3(p->center,p->v)*sy;
    int end=fminf(H,bot+.5f);
    for(int j=fmaxf(0,top+.5f);j<end;j++){
        float y=j+.5f,l=W,r=0;
        for(int k=0;k<4;k++){
            P2 a=corners[k],b=corners[(k+1)&3];
            if((a.y<y)==(b.y<y))continue;
            float x=a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y);
            l=fminf(l,x);r=fmaxf(r,x);
        }
        int left=fmaxf(0,l+.5f),right=fminf(W,r+.5f);
        V3 ray={left+.5f-p->cx,y-p->cy,680};
        float u=dot3(ray,p->u),v=dot3(ray,p->v),w=dot3(ray,p->n);
        for(int i=left;i<right;i++,u+=p->u.x,v+=p->v.x,w+=p->n.x){
            float z=d/w;
            float hu=ox+sx*u*z,hv=oy+sy*v*z;
            if(hu<0||hv<0||hu>=n||hv>=n)continue;
            uint32_t color=map[n*(int)hv+(int)hu];
            pix[j][i]=mixc(pix[j][i],shade(p,color),p->alpha);
        }
    }
}
static CALL P2 local(IC *p,int k,float u,float v,float z){
    switch(k){
        case 0:return project(p,u,-v,z);
        case 1:return project(p,v,u,z);
        case 2:return project(p,-u,v,z);
        default:return project(p,-v,-u,z);
    }
}
static void trace_line(IC *p,P2 a,P2 b,float w,uint32_t c){
    line(a.x,a.y,b.x,b.y,p->size*w,shade(p,c),p->alpha);
}
static TINY void contacts(IC *p,int k){
    int pins=12;
    for(int j=0;j<pins;j++){
        float x=(j+.5f)*1.77f/pins-.885f;
        P2 a=local(p,k,x,1,.1f),b=local(p,k,x,1.12f,.1f),c=local(p,k,x,1.21f,.28f);
        uint32_t sun=mixc(0xe68431,0xffef9e,.61f+.39f*sinf(x*6+p->glint*6));
        trace_line(p,b,c,.98f/pins,0xc86c22);
        trace_line(p,a,b,.98f/pins,sun);
    }
}
static SMALL void package(IC *p){
    P2 corners[4];
    for(int i=0;i<4;i++)corners[i]=local(p,i,-1,1,0);
    for(int k=0;k<4;k++){
        P2 a=corners[k],b=corners[(k+1)&3],c=local(p,k,1,1,.201f),d=local(p,k,-1,1,.201f);
        if((b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y)<=0){
            face(p,a,b,c,d,k==2?0x0e1228:0x202646);
        }
        if(p->type!=2||!(k&1))contacts(p,k);
    }
    silicon(p,corners);
}
// Depth-resolved vapor over each package or the diving figure.
static void veil(int x0,int y0,int x1,int y1,float depth){
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
        if(stage[y][x]==pix[y][x])continue;
        float d=fmaxf(0,fminf(DEPTH-.001f,depth));
        int k=d;
        unsigned f=(unsigned)(256*(d-k));
        const uint8_t *a=rays[(y+STRIDE/2)/STRIDE][(x+STRIDE/2)/STRIDE].veil;
        unsigned v=((256-f)*a[k]+f*a[k+1])>>8;
        pix[y][x]=composite(pix[y][x],stage[y][x],v+(v>>7));
    }
}
static CALL void immersed(IC *p){
    int x0,y0,x1,y1;
    P2 c=project(p,0,0,0);
    float r=3*p->size+4;
    x0=fmaxf(0,c.x-r);x1=fminf(W,c.x+r);
    y0=fmaxf(0,c.y-r);y1=fminf(H,c.y+r);
    if(x0>=x1||y0>=y1)return;
    for(int y=y0;y<y1;y++)memcpy(&stage[y][x0],&pix[y][x0],(x1-x0)*sizeof(uint32_t));
    package(p);
    veil(x0,y0,x1,y1,p->center.z);
}

static CALL void chip(Air s,unsigned index,float z){
    if(z<1.28f||z>17.f||s.t<65.5f)return;
    unsigned seed=2854*index+914;
    float phase=s.twist+index*2.39996f+.85f*next(&seed);
    float orbit=1.34f+1.84f*next(&seed);
    float radius=.172f+.235f*next(&seed);
    seed++;
    float tilt=.55f+.54f*next(&seed);
    float roll=phase*.67f+index*2.24f+s.t*.11f;
    int id=(int)(4*next(&seed));
    if(index==40||index==55){
        phase=s.twist+(index==40?-1.89f:.31f);
        radius=.79f;orbit=1.49f;tilt=.92f;roll=.21f*(s.t-72);id=index==55;
    }
    if(index>=128){radius*=.45f;orbit*=1.25f;}
    // Push near packages off screen.
    orbit+=smooth(3.45f,1.12f,z)*(.52f+radius*.81f);
    float x=-sinf(phase)*orbit,y=cosf(phase)*orbit;
    float size=radius*680.f/z;
    IC p={.center={x,y,z},.halfw=radius,.halfh=radius*(id==2?.77f:1),.size=size,
          .cx=s.cx,.cy=s.cy,.type=id,.glint=.62f+.96f*sinf(s.t*.8f+index)};
    p.alpha=smooth(65.5f,70,s.t)*smooth(17,11,z)*smooth(1.28f,1.73f,z);
    if(index>=128)p.alpha*=smooth(69,80,s.t)*smooth(3.6f,6.2f,z);
    p.vis=1-.69f*smooth(2.45f,14,z);
    p.fog=mixc(0xffb8a9,0x632552,s.dusk);
    V3 dir=unit3(p.center),right=unit3((V3){dir.z,0,-dir.x}),up=cross3(dir,right);
    V3 r=add3(mul3(right,cosf(roll)),mul3(up,sinf(roll)));
    V3 v=add3(mul3(right,-sinf(roll)),mul3(up,cosf(roll)));
    p.v=add3(mul3(v,cosf(tilt)),mul3(dir,-sinf(tilt)));
    p.u=r;
    p.n=cross3(p.u,p.v);
    immersed(&p);
}

static Air airflow(const Frame *f){
    float t=f->t, tunnel=smooth(61,68,t), settle=smooth(77,82,t);
    float drift=tunnel*(1-settle);
    // Accelerate past near packages on downbeats.
    float pass=1.42f*(smooth(66.55f,69.12f,t)-smooth(69.12f,72.35f,t))+
               1.63f*(smooth(74.47f,76.54f,t)-smooth(76.54f,79.33f,t));
    float orbit=smooth(81,86,t)*smooth(93,90,t);
    Air s={t, mixf(726,512,tunnel)+drift*137*sinf(.61f*t),
              mixf(252,384,tunnel)+drift*96*cosf(.74f*t),
              .31f*(t-55)+1.63f*travel(t,61,67)-1.16f*travel(t,78,84),
              .11f*travel(t,62,69)+.19f*travel(t,76,82),
              smooth(84,92,t)};
    s.flight+=pass;
    s.cx+=orbit*178*sinf(f->yaw);
    s.cy-=orbit*132*sinf(f->pitch);
    s.twist+=.28f*pass+.35f*orbit*sinf(f->yaw);
    return s;
}
SMALL void cloud(const Frame *f,int front){
    Air s=airflow(f);
    float t=f->t;
    if(!front){
        atmosphere(s);
        for(int k=226;k>=0;k--)chip(s,k/2+128*(k&1),k*.275f-s.flight);
        if((t>62&&t<66)||(t>=79&&t<81.5f))memcpy(stage,pix,sizeof pix);
    }else if(t>62&&t<66){
        veil(0,0,W,H,10*smooth(62,64.25f,t));
    }else if(t>=79&&t<81.5f){
        // Reveal the figure as haze recedes.
        neon_blend(pix[0],stage[0],256*smooth(81.5f,79,t),W*H);
    }
}
