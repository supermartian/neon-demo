// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include <arm_neon.h>
#include "engine.h"
#include <string.h>
#define U (W/4)
#define V (H/4)
BUFFER(uint8_t,gain,[W*H]);
#define gain GET(gain)
BUFFER(uint8_t,grain,[W*H*2]);
#define grain GET(grain)
BUFFER(uint32_t,bloom,[V][U+16]);
#define bloom GET(bloom)
BUFFER(float,mist,[128][128]);
#define mist GET(mist)
void fx_init(void){
    uint32_t seed=987142;
    for(int y=0;y<128;y++)for(int x=0;x<128;x++)mist[y][x]=rnd(&seed)-.5f;
    uint32_t s=993321;
    for(int i=0;i<H*W;i++){
        float x=(i%W)/512.f-1,y=(i/W)/384.f-1,r=x*x+y*y;
        gain[i]=255-17*r*r;
        grain[i]=grain[W*H+i]=125+ (int)(3.5f*(rnd(&s)+rnd(&s)));
    }
}
typedef uint8x16_t Vec;
#define AV vhaddq_u8
static Vec *row(int y){return (void*)&bloom[y][8];}
static void blur(int d){
    Vec (*tmp)[U/4]=(void*)stage[H/2];
    for(int y=0;y<V;y++){
        uint32_t *p=bloom[y]+8;
        for(int x=0;x<d;x++)p[-x-1]=p[0],p[U+x]=p[U-1];
        for(int x=0;x<U/4;x++,p+=4){
            Vec a=vld1q_u8((void*)(p-d)),b=vld1q_u8((void*)(p+d));
            tmp[y][x]=AV(row(y)[x],AV(a,b));
        }
    }
    for(int y=0;y<V;y++){
        int a=y<d?0:y-d,b=y+d>=V?V-1:y+d;
        for(int x=0;x<U/4;x++)row(y)[x]=AV(tmp[y][x],AV(tmp[a][x],tmp[b][x]));
    }
}
static void enlarge(void *grain0,size_t slice){
    int start=slice*16;
    for(int y=start;y<start+16;y+=4){
        Vec *a=(void*)stage[y],*b=(void*)stage[y+4<H?y+4:y];
        for(int x=0;x<W/4;x++){
            Vec m=AV(a[x],b[x]);
            a[x+W/4]=AV(a[x],m);
            a[x+W/2]=m;
            a[x+3*W/4]=AV(b[x],m);
        }
    }
    neon_grade(pix[start],stage[start],gain+W*start,(uint8_t*)grain0+W*start,W*16);
}
void finish(float t){
    // Exact byte 3x/8 for x <= 149.
    Vec limit=(Vec)vdupq_n_u32(0xff6e726a);
    for(int y=0;y<V;y++){
        uint32_t half[W];
        neon_reduce(pix[4*y],half,W);
        neon_reduce(pix[4*y+2],half+W/2,W);
        neon_reduce(half,(void*)row(y),W/2);
        for(int i=0;i<U/4;i++){
            Vec x=vqsubq_u8(row(y)[i],limit);
            row(y)[i]=vshrq_n_u8(vsraq_n_u8(x,x,1),2);
        }
    }
    blur(1);blur(2);
    uint32_t (*small)[U+16]=(void *)stage;
    memcpy(small,bloom,sizeof bloom);
    blur(4);blur(7);
    // Expand backwards to preserve unread samples.
    for(int y=V-1;y>=0;y--){
        Vec *src=(void*)&small[y][8],*p=row(y);
        for(int x=0;x<U/4;x++)p[x]=AV(p[x],src[x]);
        bloom[y][U+8]=bloom[y][U+7];
        for(int x=0;x<U/4;x++){
            Vec a=p[x],b=vld1q_u8((void*)&bloom[y][9+x*4]),m=AV(a,b);
            uint32x4x4_t out={{(uint32x4_t)a,(uint32x4_t)AV(a,m),(uint32x4_t)m,(uint32x4_t)AV(m,b)}};
            vst4q_u32(&stage[4*y][16*x],out);
        }
    }
    parallel(H/16,grain+(((int)(t*48)*7531)%(W*H)),enlarge);
}

// Overscan just enough for the roll, blur edges with speed.
#include "mesh.h"
typedef struct {float c,s,blur,cx,cy;} Optics;
static void bank(void *user,size_t part){
    const Optics *op=user;
    const int first=part*24;
    for(int y=first;y<first+24;y++){
        float v=y-383.5f;
        for(int x=0;x<W;x++){
            float u=x-511.5f;
            float a=511.5f+u*op->c+v*op->s,b=383.5f+v*op->c-u*op->s;
            a=fminf(W-1.001f,fmaxf(0,a));b=fminf(H-1.001f,fmaxf(0,b));
            int i=a,j=b;
            uint32_t p=mixc(mixc(stage[j][i],stage[j][i+1],a-i),
                            mixc(stage[j+1][i],stage[j+1][i+1],a-i),b-j);
            if(op->blur>.02f){
                float dx=op->cx-a,dy=op->cy-b;
                float amt=op->blur*sat((dx*dx+dy*dy-15000)*.000005f);
                if(amt>.025f){
                    float ex=dx*amt*.011f,ey=dy*amt*.011f;
                    uint32_t l=avg(stage[(int)(b+ey)][(int)(a+ex)],stage[(int)(b+2*ey)][(int)(a+2*ex)]);
                    uint32_t r=avg(stage[(int)(b+3*ey)][(int)(a+3*ex)],stage[(int)(b+4*ey)][(int)(a+4*ex)]);
                    p=mixc(p,avg(l,r),amt*.76f);
                }
            }
            pix[y][x]=p;
        }
    }
}
void optics(const Frame *f){
    float t=f->t;
    if(t>=8&&t<8.6f){
        float fall=expf(-8*(t-8.05f))*smooth(8,8.055f,t);
        glow(510,410,651,164,0x14e9ff,.23f*fall);
        glow(510,403,648,5,0x4feaff,.33f*fall);
    }
    float c=cosf(f->roll),s=sinf(f->roll),z=1/(c+1.334f*fabsf(s));
    float blur=f->surge;
    if(fabsf(s)<.0001f&&blur<.02f)return;
    memcpy(stage,pix,sizeof pix);
    Optics op={c*z,s*z,blur,f->x,fminf(600,f->y+f->pivot*f->h*.001f)};
    parallel(H/24,&op,bank);
}

// Advect the two halves of the haze with periodic noise.
static float fog(float x,float y){return noise2(128,mist,x+256,y+256);}
typedef struct {float pan,t,a;} Fog;
static void backdrop(void *ptr,size_t band){
    Fog f=*(Fog*)ptr;
    float grid[2][W/4+1];
    for(int j=band*4;j<=(int)band*4+4;j++){
        for(int i=0;i<=W/4;i++){
            float x=i*.027f-f.pan*1.05f+f.t*.085f,y=j*.032f+f.t*.17f;
            float v=fog(x,y)+.53f*fog(x*2.07f+y*.23f,y*1.94f)+.29f*fog(x*4,y*4.05f);
            grid[j&1][i]=sat(.35f+.57f*(v+.19f*fog(x*10+v*.61f,y*10+v*.4f)));
        }
        if(j==(int)band*4)continue;
        for(int k=0;k<4;k++){
            float u=k*.25f,*b=grid[j&1],*a=grid[1-(j&1)];
            int y=j*4-4+k;
            uint32_t bg=mixc(0x030617,0x110820,y/(H-1.f));
            for(int i=0;i<W;i++){
                float x=i-f.pan*106;
                float c=sq(sat(1-sq((x-189)/518)-sq((y-383)/672)))*f.a;
                float r=sq(sat(1-sq((x-880)/465)-sq((y-421)/562)))*f.a;
                int n=i/4;
                float m=mixf(mixf(a[n],b[n],u),mixf(a[n+1],b[n+1],u),(i&3)*.25f);
                uint32_t p=rgb((bg>>16&255)+171*r,(bg>>8&255)+125*c+21*r,(bg&255)+161*c+38*r);
                pix[y][i]=mixc(p,mixc(0x0089ad,0xbf2838,smooth(449,604,i)),.62f*m*m*f.a);
            }
        }
    }
}
void focus(const Frame *f,float weight){
    if(weight>0)memcpy(stage,pix,sizeof pix);
    float t=f->t>48?f->t-96:f->t,pan=sinf(f->yaw);
    float a=1-.53f*smooth(6.2f,7.86f,t)*smooth(8.19f,8,t);
    parallel(H/16,&(Fog){pan,t,a},backdrop);
    uint32_t seed=15617;
    for(int i=0;i<64;i++){
        float s=(i%2?1:-1);
        float x=512+s*(242+453*rnd(&seed))+pan*(160+98*rnd(&seed));
        float y=-242+1235*rnd(&seed)+f->pitch*366;
        float z=12+54*rnd(&seed);
        uint32_t c=i%2?0xff606a:0x42f3ff;
        float power=(.12f+.08f*sinf(t*1.2f+i*23))*a;
        glow(x,y,z*1.75f,z*1.86f,c,power);
        ellipse(x,y,z*.74f,z*.83f,c,power*.34f);
    }
    if(weight>0)neon_blend(pix[0],stage[0],256*weight,W*H);
}
