// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "mesh.h"
#include <string.h>


typedef struct {
    V3 origin,eye,right,down,front,basis[5],cold,warm,key;
    float focal,ox,oy;
    Frame camera3;
} Projection;
BUFFER(Projection,rig3);
#define rig3 GET(rig3)
void setup3(const Frame *f){
    rig3.camera3=*f;
    float cy=cosf(f->yaw),sy=sinf(f->yaw),cp=cosf(f->pitch),sp=sinf(f->pitch);
    rig3.right=v3(cy,0,-sy);rig3.down=v3(sy*sp,cp,cy*sp);rig3.front=v3(sy*cp,-sp,cy*cp);
    rig3.origin=v3(0,f->pivot,f->aimz);
    rig3.focal=f->lens;rig3.eye=add3(rig3.origin,mul3(rig3.front,rig3.focal*1000/f->h));
    rig3.ox=f->x;rig3.oy=f->y+f->h*.001f*f->pivot;
}
// Invert each bone once per batch, keeping the rest mesh and normals intact.
static V3 local(Bone b,V3 p){return v3(dot3(p,b.x),dot3(p,b.y),dot3(p,b.z));}
void place(Bone b){
    rig3.right=local(b,rig3.basis[0]);rig3.down=local(b,rig3.basis[1]);rig3.front=local(b,rig3.basis[2]);
    rig3.eye=local(b,sub3(rig3.basis[3],b.p));rig3.key=local(b,rig3.basis[4]);
}
V3 project3(V3 p){
    V3 d=sub3(rig3.eye,p);
    float z=dot3(d,rig3.front),q=z>2?rig3.focal/z:-1;
    return v3(rig3.ox-dot3(d,rig3.right)*q,rig3.oy-dot3(d,rig3.down)*q,q);
}
V3 view3(V3 p){return unit3(sub3(rig3.eye,p));}

static inline float strip(float x,float width){return 1/(1+sq(x*width));}

static void rig(void){
    float g=rig3.camera3.green,p=rig3.camera3.peach;
    rig3.cold=v3(.07f+.48f*g+.35f*p,.87f+.08f*g-.23f*p,1-.46f*g);
    rig3.warm=v3(1,.14f+.75f*g+.49f*p,.18f+.21f*g+.13f*p);
    rig3.key=unit3(v3(-.47f+g*.96f,-.82f,.34f));
}
static Vert shade(V3 pos,V3 n,V3 v,uint32_t c,int mat){
    float r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    float facing=sat(dot3(n,v)),sky=-dot3(n,rig3.down),x=dot3(n,rig3.right);
    float lambert=sat(-x*.44f+sky*.81f+.33f*facing);
    float ambient=.184f+.18f*sat(sky+.22f)+(.31f+.10f*rig3.camera3.peach)*lambert;
    V3 refl=sub3(mul3(n,2*facing),v);
    float rx=dot3(refl,rig3.right),ry=dot3(refl,rig3.down),rz=dot3(refl,rig3.front);
    float soft=mat==SKIN?.58f:mat==DARK?.47f:mat==GOLD?.93f:1;
    float fres=sq(1-facing);
    float top=strip(ry+.77f,mat==SKIN?6:13)*sat(.5f+rz)*.47f+
              strip(ry+.47f,mat==SKIN?4:23)*sat(.6f-rx)*.31f;
    float bar=strip(rx+.59f,26)*sat(-ry+.12f)*sat(.74f+rz);
    float gloss=fourth(sat(dot3(refl,rig3.key)));
    float white=soft*(top+bar*.36f+gloss*.48f+sq(gloss)*.49f);
    float l=sat(-x+.13f*sky), rr=sat(x+.12f*sky);
    float ca=soft*(.94f*strip(rx+.89f,17)*(.68f+.32f*sky)+.42f*sat(-rx))+
        (.81f*fres+.83f*fourth(l))*l;
    float wa=soft*(.83f*strip(rx-.86f,21)*(.58f+.42f*sky)+.35f*sat(rx))+
        (fres+.94f*fourth(rr))*rr;
    float metal=mat==GOLD?.65f:mat==SKIN?.24f:.38f;
    float brightness=mat==DARK?.54f:mat==GOLD?1.12f:mat==SKIN?.88f:1;
    float light=(mat==SKIN?1:.78f)*brightness*(.68f+.32f*sat(.5f+sky))*(.45f+.55f*sat((r+g+b)/198));
    float ar=188*light*(white*.92f+rig3.cold.x*ca+rig3.warm.x*wa);
    float ag=188*light*(white*.98f+rig3.cold.y*ca+rig3.warm.y*wa);
    float ab=188*light*(white+rig3.cold.z*ca+rig3.warm.z*wa);
    if(mat==GOLD)ambient*=1.27f;
    float edge=88*fourth(1-facing)*soft;
    return (Vert){pos.x,pos.y,pos.z,
        r*ambient+ar*(1-metal+metal*r/138)+edge,
        g*ambient+ag*(1-metal+metal*g/138)+edge,
        b*ambient+ab*(1-metal+metal*b/138)+edge};
}
Vert lit3(V3 p,V3 normal,uint32_t color,int material){
    if(material==LIGHT)return raw3(p,color);
    return shade(project3(p),unit3(normal),view3(p),color,material);
}
Vert raw3(V3 p,uint32_t c){
    V3 s=project3(p);
    return (Vert){s.x,s.y,s.z,(c>>16)&255,(c>>8)&255,c&255};
}

// Two diagonal subpixel samples per pixel. Each strip resolves once.
enum { BLOCK=16,NB=H/BLOCK,MAX_TRI=135000,SW=2*W };
typedef struct {Vert a,b,c;} Triangle;
BUFFER(Triangle,tris,[MAX_TRI]);
#define tris GET(tris)
BUFFER(int,list,[NB][MAX_TRI]);
#define list GET(list)
BUFFER(int,count,[NB]);
#define count GET(count)
BUFFER(int,total);
#define total GET(total)
void tri3(Vert a,Vert b,Vert c){
    if(a.q<=0||b.q<=0||c.q<=0)return;
    if((a.x<0&&b.x<0&&c.x<0)||(a.x>W&&b.x>W&&c.x>W))return;
    if(a.y>b.y){Vert t=a;a=b;b=t;}
    if(b.y>c.y){Vert t=c;c=b;b=t;}
    if(a.y>b.y){Vert t=a;a=b;b=t;}
    if(c.y<0||a.y>=H||total>=MAX_TRI)return;
    if(fabsf((b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y))<.00002f)return;
    tris[total]=(Triangle){a,b,c};
    int top=(int)fmaxf(0,a.y/BLOCK),end=(int)fminf(NB-1,c.y/BLOCK);
    for(int k=top;k<=end;k++)list[k][count[k]++]=total;
    total++;
}
void quad3(Vert a,Vert b,Vert c,Vert d){tri3(a,b,c);tri3(a,c,d);}
static V3 normal(V3 a,V3 b,V3 c){
    V3 n=unit3(cross3(sub3(b,a),sub3(c,a)));
    return dot3(sub3(rig3.eye,a),n)<0?mul3(n,-1):n;
}
void face3(V3 a,V3 b,V3 c,uint32_t col,int m){
    V3 n=normal(a,b,c);
    tri3(lit3(a,n,col,m),lit3(b,n,col,m),lit3(c,n,col,m));
}
void panel3(V3 a,V3 b,V3 c,V3 d,uint32_t col,int m){
    V3 n=normal(a,b,d);
    quad3(lit3(a,n,col,m),lit3(b,n,col,m),lit3(c,n,col,m),lit3(d,n,col,m));
}
static inline int edge(float v){return (int)fmaxf(0,fminf(SW,2*v+.49998f));}
static void strip3(void *unused,size_t k){
    (void)unused;
    if(!count[k])return;
    BUFFER(float,zbuf,[NB][2*BLOCK][W]);
#define zbuf GET(zbuf)
    float (*z)[W]=zbuf[k];
    BUFFER(uint32_t,colors,[NB][2*BLOCK][W]);
#define colors GET(colors)
    uint32_t (*col)[W]=colors[k];
    int first=(int)k*BLOCK*2,last=first+BLOCK*2;
    memset(z,0,sizeof zbuf[k]);
    for(int i=0;i<count[k];i++){
        Triangle t=tris[list[k][i]];
        Vert a=t.a,b=t.b,c=t.c;
        int start=fmaxf(first,edge(a.y)),end=fminf(last,edge(c.y));
        if(start>=end)continue;
        float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y;
        float inv=1/(bx*cy-by*cx);
        float ux=cy*inv,vx=-by*inv,uy=-cx*inv,vy=bx*inv;
        float ab=by>0?bx/by:0,ac=cx/cy,bc=cy>by?(cx-bx)/(cy-by):0;
        for(int j=start;j<end;j++){
            float y=j*.5f+.25f,dy=y-a.y;
            float l=a.x+ac*dy,r=y<b.y?a.x+ab*dy:b.x+bc*(y-b.y);
            int x0=edge(fminf(l,r)),x1=edge(fmaxf(l,r));
            float *d=z[j-first];
            uint32_t *out=col[j-first];
            int parity=j&1;
            for(int x=(x0+1-parity)/2;x<(x1+1-parity)/2;x++){
                float dx=x+.25f+.5f*parity-a.x;
                float u=ux*dx+uy*dy,v=vx*dx+vy*dy;
                float m=(1-u-v)*a.q,n=u*b.q,o=v*c.q;
                float q=m+n+o;
                if(q<=d[x])continue;
                d[x]=q;
                float f=1/q;
                out[x]=rgb((a.r*m+b.r*n+c.r*o)*f,(a.g*m+b.g*n+c.g*o)*f,(a.b*m+b.b*n+c.b*o)*f);
            }
        }
    }
    for(int j=0;j<2*BLOCK;j+=2){
        int y=(j+first)/2;
        for(int x=0;x<W;x++){
            float a=z[j][x],b=z[j+1][x],nearest=fmaxf(a,b);
            if(nearest==0)continue;
            depth3[y][x]=nearest;
            uint32_t bg=pix[y][x];
            pix[y][x]=avg(a?col[j][x]:bg,b?col[j+1][x]:bg);
        }
    }
}
// Opposing depth samples cancel planar slopes and isolate seams.
static inline float horizon(float q,float a,float inverse){
    if(a<=0)return 0;
    float v=(a-q)*inverse;
    return (v/(.68f+fabsf(v)))*sat(1.4f-fabsf(v)*.103f);
}
static void shadows(void *unused,size_t k){
    (void)unused;
    if(!count[k])return;
    int delta=fminf(11,1+.0038f*rig3.camera3.h);
    int y0=k*BLOCK;
    for(int j=y0;j<y0+BLOCK;j++){
        if(j<delta||j>=H-delta)continue;
        for(int i=delta;i<W-delta;i++){
            float q=depth3[j][i];
            if(q<=0)continue;
            float s=rig3.focal/(q*delta);
            float hard=horizon(q,depth3[j][i-delta],s)+horizon(q,depth3[j][i+delta],s);
            float vertical=horizon(q,depth3[j-delta][i],s)+horizon(q,depth3[j+delta][i],s);
            float occ=sat(.55f*hard+.66f*vertical);
            pix[j][i]=mixc(pix[j][i],0x010518,occ*.38f);
        }
    }
}
void figure_init(void){head_init();armor_init();}
void figure(const Frame *f){
    setup3(f);rig();total=0;
    memset(depth3,0,sizeof depth3);memset(count,0,sizeof count);
    if(f->h<1||f->y>H+f->h*.2f)return;
    if(f->t>22&&f->t<44)tether(f);
    if(f->pivot>85||f->h<6900||fabsf(f->pitch)>.13f){
        rig3.basis[0]=rig3.right;rig3.basis[1]=rig3.down;rig3.basis[2]=rig3.front;rig3.basis[3]=rig3.eye;rig3.basis[4]=rig3.key;
        pose(f->t);
        armor3d(f);
    }
    head3d(f);
    parallel(NB,NULL,strip3);
    parallel(NB,NULL,shadows);
    aura3d(f);
    setup3(f);
}
