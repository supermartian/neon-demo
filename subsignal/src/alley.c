// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "engine.h"
#include "mesh.h"
#include <string.h>

static const uint32_t cyan=0x29faff,rose=0xff236a;
// Keep the Xorshift body out of the many tiny emitter sites.
static __attribute__((noinline)) float toss(uint32_t *s){return rnd(s);}
static inline float wave(float x){return sinf(2*PI*x);}
static inline int clampx(int x){return x<0?0:x>=W?W-1:x;}
static inline int clampy(int y){return y<0?0:y>=H?H-1:y;}

// Reuse the same projected geometry on walls and hanging signs.
static void lightbox(V3 p,V3 q,float w,int id,uint32_t led,float power,float visibility){
    float m=p.z*w,n=q.z*w;
    const uint32_t ink=0x0d1022;
    for(int k=0;k<3;k++){
        float a=m*(.63f-.10f*k),b=n*(.63f-.10f*k);
        quad(p.x-a,p.y,p.x+a,p.y,q.x+b,q.y,q.x-b,q.y,k==1?led:ink,k==1?power*.82f:visibility*.86f);
    }
    for(int i=0;i<3;i++){
        float r=(2*i+1)/6.f;
        float cx=mixf(p.x,q.x,r),cy=mixf(p.y,q.y,r),u=mixf(m,n,r);
        for(int k=0;k<3;k++){
            float y=cy+.21f*(k-1)*u,x=cx+.21f*(k-1)*u;
            line(cx-.27f*u,y,cx+.27f*u,y,.067f*u,led,power);
            if((id+i+k)%3)line(x,cy-.29f*u,x,cy+.29f*u,.067f*u,0xe9ffff,power);
        }
    }
    float u=(m+n)*.5f,r=fabsf(q.y-p.y),xx=(p.x+q.x)*.5f,yy=(p.y+q.y)*.5f;
    glow(xx,yy,u*1.9f,r*.99f,led,power*.71f);
}
// The far skyline translates without parallax behind the animated signs.
BUFFER(Image,skyline);
#define skyline GET(skyline)
// Reflect wall hits below street level about the water plane.
enum { MODULES=4, STRIPS=48, ROWS=H/STRIPS };
static void rows(const void *context,void (*pass)(void *,size_t)){
    parallel(STRIPS,(void*)context,pass);
}
BUFFER(uint32_t,panels,[MODULES][H][W]);
#define panels GET(panels)
BUFFER(float,noise_table,[256][256]);
#define noise_table GET(noise_table)
BUFFER(float,foam_table,[256][256]);
#define foam_table GET(foam_table)
static const float wall_x=1150;
// Generate the four street facades from the same louver and conduit grid.
void alley_init(void){
    gradient(0x01253f,0x27edec);
    glow(512,608,522,491,0x19ffff,.8f);
    memcpy(skyline,pix,sizeof pix);
    const uint32_t ink=0x020817;
    uint32_t s=77249277;
    for(int k=0;k<MODULES;k++){
        gradient(0x131225,ink);
        for(int j=0;j<4;j++){
            float x=j*256;
            uint32_t c=(k+j)%3?cyan:rose;
            for(int i=1;i<85;i++){
                float h=i*8;
                rect(x+15,h,x+225,h+5,i%7?0x161937:0x264150,.75f);
            }
            rect(x+239,0,x+248,H,0x284956,1);
            rect(x+12,713,x+228,718,c,.55f);
        }
        if(k==0||k==3)lightbox(v3(635,177,1),v3(635,551,1),143,k+1,k?rose:cyan,.87f,1);
        memcpy(panels[k],pix,sizeof pix);
    }

    // A polar bank of breaking wavelets, in world space, for the vortex.
    for(int i=0;i<256;i++)for(int j=0;j<256;j++){
        float a=j/256.f, b=i/256.f;
        float n=wave(3*a+7*b+.14f*wave(a*4+2*b))+
                .46f*wave(7*a+19*b+.13f*wave(5*a+b))+
                .22f*wave(20*a-39*b)+.13f*wave(33*a+62*b)+.08f*wave(48*a-92*b);
        foam_table[i][j]=.52f*n;
        noise_table[i][j]=toss(&s)-.5f;
    }
}

typedef struct {
    const Frame *f;
    float sy,cy,sp,cp,ox,oy,hy,vx,spin;
    V3 cam;
} Street;
static Street street(const Frame *f){
    float d=1000*f->lens/f->h;
    // Curve both kerbs with the tracking shot.
    float a=.66f*f->yaw;
    float reach=d*cosf(f->pitch);
    float w=a*reach/748;
    a/=sqrtf(1+w*w);
    float cy=cosf(a),sy=sinf(a),cp=cosf(f->pitch),sp=sinf(f->pitch);
    float oy=f->y+f->pivot*f->h*.001f;
    return (Street){f,sy,cy,sp,cp,f->x,oy,oy-f->lens*sp/cp,
        f->x+f->lens*sy/(cy*cp),smooth(23,28,f->t),
        {reach*sy,f->sink+f->pivot-d*sp,reach*cy+f->aimz}};
}
static V3 wall_project(const Street *s,float x,float y,float z){
    V3 a=sub3(v3(x,y,z),s->cam);
    float rx=a.x*s->cy-a.z*s->sy, rz=a.x*s->sy+a.z*s->cy;
    float ry=a.y*s->cp+rz*s->sp,depth=a.y*s->sp-rz*s->cp;
    float q=s->f->lens/fmaxf(64,depth);
    return v3(s->ox+q*rx,s->oy+q*ry,q);
}
static inline float phase(float z,float x){
    // Monotone turns in [0,1), no atan2 in the water fragment loop.
    float ax=fabsf(x),az=fabsf(z);
    float u=fminf(ax,az)/(fmaxf(ax,az)+.0001f);
    float v=u*(.16252f-.03752f*u);
    if(az>ax)v=.25f-v;
    if(x<0)v=.5f-v;
    return z<0?1-v:v;
}
static float turbulence(float u,float v){return noise2(256,foam_table,u,v);}
static __attribute__((noinline)) uint32_t panel(int side,float z,float y){
    // Repeat four modules along Z above the neon kerb.
    float u=z*.535f+14336;
    float v=(y-1000)*.548f+H*20;
    int x=(int)u,j=(int)v;
    float tx=u-x,ty=v-j;
    j%=H;
    j+=j<0?H:0;
    int id=((x>>10)+side*3)&3;
    const uint32_t (*p)[W]=panels[id];
    x&=1023;
    int b=x==1023?x:x+1,end=j==H-1?j:j+1;
    return mixc(mixc(p[j][x],p[j][b],tx),mixc(p[end][x],p[end][b],tx),ty);
}
static void lane(void *ptr,size_t strip){
    Street *s=ptr;
    const Frame *f=s->f;
    float t=f->t,focal=f->lens;
    for(int j=strip*ROWS;j<(int)(strip+1)*ROWS;j++){
        float v=j-s->oy;
        float dy=focal*s->sp+v*s->cp, mz=v*s->sp-focal*s->cp;
        float groundDist=(1000-s->cam.y)/fmaxf(.001f,dy);
        float depth=sat((j-s->hy)*.0026f);
        float r1=wave(.084f*j+t*.64f)*depth;
        uint32_t *row=pix[j],*back=skyline[clampy(648+j-s->hy)];
        for(int i=0;i<W;i+=2){
            float u=i-s->ox;
            float dx=u*s->cy+mz*s->sy, dz=mz*s->cy-u*s->sy;
            int side=dx>0;
            float wallDist=((side?wall_x:-wall_x)-s->cam.x)/copysignf(fmaxf(.001f,fabsf(dx)),dx);
            float z=s->cam.z+dz*wallDist;
            float y=s->cam.y+dy*wallDist;
            float haze=smooth(1.8f,13,wallDist);
            uint32_t sky=back[(i+(int)(512-s->vx))&(W-1)];
            if(y<=1000){
                if(haze<1){
                    uint32_t p=panel(side,z,y);
                    uint32_t tint=side?0x5c1334:0x054365;
                    p=mixc(p,tint,.194f);
                    p=mixc(p,0x117a98,haze*.8f);
                    row[i]=mixc(p,sky,haze);
                }else row[i]=sky;
                continue;
            }
            float xg=s->cam.x+dx*groundDist,zg=s->cam.z+dz*groundDist;
            float grit=noise_table[j&127][i&127];
            float r=wave(i*.0037f+j*.026f+t*.43f);
            float rip=r1+r*.49f+grit*.89f;
            float dr=(1+depth*12)*rip;
            uint32_t refl=mixc(0x32faff,0x15244c,depth*.77f);
            if(haze<1){
                uint32_t p=panel(side,z+dr*1.6f,2000-y+dr*3.8f);
                refl=mixc(p,refl,haze);
            }
            float pave=smooth(821,1060,fabsf(xg)+31*r+21*grit);
            uint32_t base=mixc(0x042238,0x291326,sat(.5f+xg*.0007f));
            float power=(.75f-.31f*depth+.061f*rip)*(1-.72f*pave);
            uint32_t water=mixc(base,refl,power);
            water=mixc(water,sky,smooth(4.0f,12,groundDist));
            if(s->spin<=0){row[i]=water;continue;}
            float rad=sqrtf(xg*xg+zg*zg),az=phase(zg,xg),crestNoise=0;
            float energy=s->spin*smooth(1650,725,rad)*smooth(42,188,rad);
            if(energy>0){
                float w=rad*.00142f;
                float q=turbulence((az+.136f*(t-21)+.42f*w+1)*256,(w*.54f+t*.023f)*256);
                crestNoise=q+.13f*grit;
                float foam=sat((fabsf(q)-.30f)*1.75f+.32f*grit);
                uint32_t c=mixc(0x44ecff,0xff6b9b,smooth(-212,398,xg));
                water=mixc(water,0x06233b,energy*.51f);
                water=mixc(water,c,(.15f+foam*.84f)*energy*.83f);

            }
            if(f->sink>0&&rad<900){
                float v=smooth(0,1060,f->sink);
                float crest=158+216*v+40*crestNoise;
                float hole=smooth(crest+143,crest-28,rad);
                water=mixc(water,0x031727,hole*.83f*v);
                float curl=wave(2*az+.0027f*rad+.16f*t+.38f*crestNoise);
                float lather=smooth(125,0,fabsf(rad-crest+29*curl));
                float foam=sat(.28f+.33f*curl+.64f*crestNoise+.46f*grit);
                water=mixc(water,0xa1ffff,v*lather*foam*1.17f);
            }
            row[i]=water;
        }
        // The reflected facade is band-limited horizontally, keeping vertical ripples sharp.
        for(int i=1;i<W-1;i+=2)row[i]=avg(row[i-1],row[i+1]);
        row[W-1]=row[W-2];
    }
}
static void billboard(const Street *s,float x,float y,float z,float w,float h,uint32_t led,float power,int id,int reflect){
    // Project the sign and its reflection separately, culling the back.
    float slope=reflect?-1:1;
    if(reflect)y=2000-y;
    V3 p=wall_project(s,x,y,z), q=wall_project(s,x,y+slope*h,z);
    float m=p.z*w;
    if(p.x>W+4*m||p.x<-4*m)return;
    if(reflect)power*=.62f;
    float visibility=smooth(1.3f,.87f,p.z)*smooth(.019f,.135f,p.z);
    if(visibility<=0)return;
    power*=visibility;
    lightbox(p,q,w,id,led,power,visibility);
}
static void signs(Street *s,int below){
    for(int k=-9;k<=2;k++){
        for(int i=-1;i<=1;i+=2){
            uint32_t seed=133291271u+9232321u*(k+10)+8729778u*i;
            float z=1132.f*k;
            float w=107+toss(&seed)*49,h=w*2.76f;
            float y=68-228*toss(&seed);
            float x=i*(wall_x-w*1.3f);
            float lum=.81f;
            uint32_t c=((k+i+14)%4==1||(i<0&&k==1))?cyan:rose;
            lum*=smooth(75,420,s->cam.z-z);
            if(lum<=0)continue;
            billboard(s,x,y,z,w,h,c,lum,i+k+12,below);
        }
    }
}
// Warp the rising noise twice, anchored to each grate.
static float vapor(float x,float y){return noise2(256,noise_table,x,y);}
static void steam(void *ptr,size_t strip){
    const Street *s=ptr;
    float t=s->f->t,opacity=smooth(13,16,t)*smooth(.96f,.56f,s->sp);
    if(opacity<=0)return;
    int y0=strip*ROWS,y1=y0+ROWS;
    for(int k=0;k<4;k++){
        float side=(k&1)?1:-1;
        float px=side*(k<2?370:787),pz=k<2?-2100-k*413:-345-(k-2)*489;
        V3 base=wall_project(s,px,985,pz);
        float height=1340;
        V3 top=wall_project(s,px,985-height,pz);
        float dy=base.y-top.y;
        if(dy<=2||base.z>2||top.y>=y1||base.y<y0)continue;
        float phase=t+k*25;
        for(int y=y0;y<y1;y++){
            float u=(base.y-y)/dy;
            if(u<=0||u>=1)continue;
            float q=mixf(base.z,top.z,u);
            float bend=(.24f*wave(u*.85f-.15f*phase)+.16f*wave(1.9f*u-.44f*phase));
            float drift=u*height*(bend*.64f-side*.19f);
            float axis=mixf(base.x,top.x,u)+drift*q;
            float width=172+height*.46f*u;
            float inv=1/(q*width),r=q*width*1.25f;
            float v=u*height/198-phase;
            float up=opacity*smooth(1,.35f,u)*smooth(0,.055f,u);
            int l=clampx(axis-r),right=clampx(axis+r);
            for(int x=l;x<right;x+=2){
                float dx=(x-axis)*inv;
                float a=(x-base.x)/(q*203)+k*7;
                float curl=vapor(a+.23f*phase,v);
                float flow=a+curl*1.36f;
                float c=vapor(flow*2,1.93f*v+curl*2.2f);
                float d=vapor(4.2f*flow+v,4.3f*v+c*1.26f);
                float n=.51f+curl*.65f+c*.57f+d*.34f;
                float m=sat(1.04f-fabsf(dx+.44f*c+.42f*curl));
                float density=sat(m*(n+.34f)+.35f*(n-.63f))*smooth(1.25f,.86f,fabsf(dx));
                float light=sat(.77f-.47f*dx*side-.37f*u+.55f*c+.33f*d);
                uint32_t color=mixc(side<0?0x166588:0x7b3a68,side<0?0xd7fdff:0xffcbca,light);
                for(int i=x;i<x+2;i++)pix[y][i]=mixc(pix[y][i],color,density*up);
            }
        }
    }
}
BUFFER(float,surface);
#define surface GET(surface)
static void water_ring(float x,float z,float radius,float a){
    V3 p=project3(v3(x+radius,surface,z));
    for(int i=1;i<=46;i++){
        float u=i*(2*PI/46.f);
        V3 q=project3(v3(x+radius*cosf(u),surface,z+radius*sinf(u)));
        if(q.z>0&&q.z<2&&p.z>0&&p.z<2)
            line(p.x,p.y,q.x,q.y,1.22f,i<23?0xb9ffff:0x031023,.63f*a);
        p=q;
    }
}
// Warp reflected signs before compositing the surface.
static void stretch(void *ctx,size_t strip){
    Street *s=ctx;
    float t=s->f->t;
    for(int j=strip*ROWS;j<(int)(strip+1)*ROWS;j++){
        if(j<s->hy)continue;
        float drift=wave(.114f*j+t*.73f);
        uint32_t row[W];
        memcpy(row,pix[j],sizeof row);
        for(int i=0;i<W;i++){
            float n=noise_table[j&127][(i>>2)&127];
            int u=clampx(i+(drift+n)*(1+.021f*(j-s->hy)));
            if(row[u]!=stage[j][u]||row[i]!=stage[j][i])pix[j][i]=mixc(stage[j][i],row[u],(.71f+.52f*n)*(1-s->spin));
        }
    }
}
static void puddle(Street *s,V3 foot){
    if(s->hy>=H)return;
    float t=s->f->t;
    if(s->spin<1){
        memcpy(stage,pix,sizeof stage);
        signs(s,1);
        // Streaks from the signs break into patches at grazing angles.
        rows(s,stretch);
    }
    if(foot.z>0&&foot.z<2){
        ellipse(foot.x,foot.y+1,foot.z*177,foot.z*(24+64*fmaxf(s->sp,0)),0x060d1c,.43f*smooth(31.6f,30,t));
        for(int j=0;j<3;j++){
            float v=fract(t*.51f+j/3.f);
            water_ring(0,0,113+v*389,.64f*(1-v));
        }
    }
}
void mirror(const Frame *f,V3 foot){
    float wet=f->t>40?.52f*skim(f->t):smooth(440,20,f->sink);
    if(!wet||foot.y>=H||foot.y<0||foot.z<0)return;

    for(int y=(int)foot.y;y<H;y++){
        float d=(y-foot.y)/f->h;
        float a=wave(y*.096f+f->t*.413f);
        for(int x=0;x<W;x++){
            if(depth3[y][x]>0||(f->t>40&&!(stage[y][x]>>24)))continue;
            float u=noise_table[y&127][(x>>3)&127];
            int i=clampx(foot.x+(x-foot.x)*(1+f->pitch*d*.33f)+(a+.51f*u)*(1+d*7));
            int j=clampy(foot.y-(y-foot.y)*.98f+u*(1+d*4));
            if(j>=foot.y||depth3[j][i]<=0)continue;
            pix[y][x]=mixc(pix[y][x],pix[j][i],(.93f-.28f*d+.06f*a)*smooth(.83f,.29f,f->pitch)*wet);
        }
    }
}
static void rain(float t,float weight){
    uint32_t s=990021;
    for(int j=0;j<2100;j++){
        float x=toss(&s)*(W+123),p=toss(&s),v=toss(&s)+t*(.7f+p);
        float y=fract(v)*(H+100)-50;
        x-=y*.127f;
        float l=2+p*p*p*35;
        line(x,y,x-.127f*l,y+l,.88f,0xb7eeff,(.11f+.14f*p)*weight);
    }
}

static int visible_drop(float x,float y,float q){
    return x>=0&&x<W&&y>=0&&y<H&&q>=depth3[(int)y][(int)x];
}
// Reconstruct Y from inverse Z to submerge suit and cables together.
static void immersion(void *ptr,size_t strip){
    const Street *s=ptr;
    float t=s->f->t;
    float dive=smooth(31.56f,33.14f,t);
    float wet=1-dive,fade=smooth(0,42,s->f->sink);
    for(int y=strip*ROWS;y<(int)(strip+1)*ROWS;y++){
        float dy=s->f->lens*s->sp+(y-s->oy)*s->cp;
        float wobble=wave(y*.089f+t*.76f);
        for(int x=0;x<W;x++){
            float q=depth3[y][x];
            if(q<=0)continue;
            float ripple=wave(x*.008f+y*.026f-.74f*t)+.63f*wobble;
            float depth=s->cam.y-1000+dy/q+8*ripple;
            if(depth<-15)continue;
            float wavelet=smooth(19,0,fabsf(depth)+2*ripple);
            int xx=clampx(x+wet*(7*wobble+3*ripple));
            int yy=clampy(y+wet*(1.5f*ripple));
            uint32_t water=stage[yy][xx],p=pix[y][x];
            float w=smooth(-4,52,depth);
            uint32_t blue=0x02213b;
            uint32_t sub=mixc(blue,water,.63f+.17f*ripple);
            p=mixc(p,sub,w*wet*.95f*fade);
            pix[y][x]=mixc(p,0xa6ffff,fade*wavelet*.82f*wet);
        }
    }
}
// One pressure front expands into triangular sheets and torn, backlit rims.
static void crown(float t,float power){
    float life=t/(power+.26f),alpha=smooth(0,.12f,life)*smooth(.87f,.48f,life);
    if(!alpha)return;
    uint32_t seed=782401;
    V3 prev[13]={0};
    for(int i=0;i<=550;i++){
        float a=i*(2*PI/550),tip=rnd(&seed),curl=sinf(9*a+2*t);
        float r=153+232*t+48*tip;
        float h=life*(1-life)*power*(601+318*curl+186*sinf(27*a)+196*tip);
        for(int j=0;j<13;j++){
            float u=j*.1f,v=life*u;
            float span=r+v*(u*201+112*rnd(&seed));
            float angle=a+v*.31f*curl;
            V3 p=project3(v3(span*cosf(angle),surface-h*u,span*sinf(angle)));
            if(i&&j&&visible_drop(p.x,p.y,p.z)){
                V3 q=prev[j-1],b=prev[j];
                float w=alpha*(.36f+.64f*tip);
                if(j<11)tri(q.x,q.y,b.x,b.y,p.x,p.y,0x92d5e8,w*(.25f+.18f*u));
                if(j>=10||tip>.48f)ellipse(p.x,p.y,2.12f*p.z,3.14f*p.z,0xe0ffff,w);
            }
            prev[j]=p;
        }
    }
}
// Keep shock waves on the pavement and spray ballistic.
static void splash(float time,float at,float power){
    float t=time-at;
    if(t<0||t>1.36f)return;
    crown(t,power);
    water_ring(0,0,115+682*t,1-sat(t));
}

void alley(const Frame *f){
    float t=f->t,aperture=smooth(11,16,t);
    if(aperture<=0){focus(f,0);figure(f);return;}
    Street view=street(f);
    surface=1000-f->sink;
    V3 foot=project3(v3(0,surface,0));
    rows(&view,lane);
    puddle(&view,foot);
    if(view.sp<.94f)signs(&view,0);
    rows(&view,steam);
    if(aperture<1)focus(f,aperture);
    if(t>32.3f)submerged(f);
    if(f->sink>0)memcpy(stage,pix,sizeof stage);
    figure(f);
    if(f->sink>0)rows(&view,immersion);
    mirror(f,foot);
    splash(t,29.92f,.83f);
    splash(t,31.16f,1.16f);
    rain(t,aperture*smooth(32.93f,31.46f,t));
}

// The same blue water column covers both worlds.
static void column(void *ptr,size_t strip){
    const Frame *f=ptr;
    float t=f->t,a=smooth(32.31f,33.14f,t)*smooth(38,34.02f,t);
    float u=smooth(33.28f,36.24f,t);
    for(int y=strip*ROWS;y<(int)(strip+1)*ROWS;y++){
        float dy=y-384,v=y/(float)H;
        float w=.022f*y+t*1.2f;
        for(int x=0;x<W;x++){
            float dx=x-f->x;
            float r2=dx*dx+dy*dy;
            float b=t>=33.14f?a:sat(a+(a-a*a)*(1.83f-r2*.0000066f));
            float beam=x*.012f+y*.0049f+.29f*t;
            float ca=wave(beam*.23f+.09f*wave(beam*.51f-w*.023f))+.32f*wave(beam*1.3f);
            float energy=(.37f+.15f*ca)*(1-v);
            uint32_t water=mixc(0x011128,0x0b8591,.22f+energy+u*(1-v)*.42f);
            water=mixc(water,0x37f4d7,energy*(.21f+.37f*u));
            pix[y][x]=b>=1?water:mixc(pix[y][x],water,b);
        }
    }
}
void submerged(const Frame *f){
    rows(f,column);
}
static void refract(void *ptr,size_t strip){
    const Frame *f=ptr;
    float t=f->t,m=smooth(32.3f,33.24f,t)*smooth(39.7f,35,t);
    float rush=smooth(32.55f,33.21f,t)*smooth(34.2f,33.21f,t);
    for(int y=strip*ROWS;y<(int)(strip+1)*ROWS;y++){
        float v=(float)y/H;
        float off=m*2.6f*wave(y*.0052f-t*.48f);
        uint32_t sea=mixc(0x0cd4c2,0x002634,sqrtf(v));
        for(int x=0;x<W;x++){
            float dx=x-f->x,dy=y-384;
            float u=wave(.004f*x+.003f*y+.36f*t);
            float shell=0,displace=0,streak=0;
            if(rush>0){
                float r=sqrtf(dx*dx+dy*dy);
                float w=r*.012f-6*(t-33);
                float p=turbulence(430+.075f*dx-.59f*w,477+.086f*dy+.95f*w);
                float fine=turbulence(330+.28f*dx+8*p-3*w,328+.24f*dy+.75f*w);
                float edge=w+1.4f*p+.33f*fine-3;
                float rim=rush/(1+edge*edge);
                shell=rim*(.14f+.62f*sat(.46f+p+.28f*fine));
                float crest=sat(1-3.4f*fabsf(p+.67f*fine+.29f*edge));
                streak=rim*crest*crest;
                displace=rush*sat(r*.003f)*(.059f*p+.023f*fine+.088f*shell);
            }
            int j=clampy(y+m*u*2.1f+dy*displace+.5f);
            int i=clampx(x+off+2*m*u+dx*displace+.5f);
            uint32_t p=stage[j][i];
            p=mixc(p,sea,m*(.19f+.17f*v+.07f*u));
            pix[y][x]=mixc(p,0xceffff,shell+.47f*streak);
        }
    }
}
void dive(const Frame *f){
    float t=f->t,m=smooth(32.3f,33.22f,t)*smooth(40,36,t);
    if(t<39.7f){memcpy(stage,pix,sizeof pix);rows(f,refract);}
    glow(W*.55f,0,671,250,0x31ddce,m*.48f);
    uint32_t s=62727;
    float vertical=smooth(33.27f,35.8f,t);
    for(int k=0;k<940;k++){
        float z=rnd(&s),a=2*PI*rnd(&s);
        float life=fract(rnd(&s)+t*(.4f+.29f*z));
        float span=53+life*life*885;
        float x=f->x+span*cosf(a);
        float y=384+span*sinf(a)-vertical*life*645;
        float r=.7f+life*life*(1.77f+z*z*z*14);
        float alpha=m*life*(1-life)*4;

        ellipse(x,y,r,r*.89f,0xabfffa,.36f*alpha);
        ellipse(x,y,r*.85f,r*.74f,0x003537,.51f*alpha);
    }
}
