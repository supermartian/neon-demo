// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Articulated shell in thousandths of standing height.
#include "mesh.h"
#include <assert.h>

enum Finish { WEB, SEAL, IRON, SHELL, BLADE, LIP, BRASS, INLAY, SIGNAL, VOID };
typedef struct {uint32_t rgb; int shader;} Metal;
static const Metal paint[]={
    {0x252733,DARK}, {0x161b27,DARK}, {0x2e3139,STEEL}, {0x464b55,STEEL},
    {0x686c77,STEEL},{0x858e9e,STEEL},{0xc88b48,GOLD}, {0xf6c581,GOLD},
    {0xffb455,LIGHT},{0x080b13,DARK}
};
typedef struct {
    V3 v[4];
    V3 normal[3];
    unsigned char finish,quad,soft,detail;
    signed char joint;
} Facet;
typedef struct {int count,side,bind;} Assembly;
BUFFER(Assembly,rig);
#define rig GET(rig)
BUFFER(Facet,panels,[8192]);
#define panels GET(panels)
#define P(x,y,z) v3(x,y,z)
static V3 mirror_x(V3 a){a.x*=rig.side;return a;}
static V3 expand_arm(V3 p){
    float bicep=smooth(230,283,p.y)*smooth(365,321,p.y);
    float wrist=smooth(352,400,p.y)*smooth(492,448,p.y);
    float center=145-(p.y-280)*.061f;
    float extra=6*bicep+3*wrist;
    p.x=rig.side*(center+extra+(p.x*rig.side-center)*(1+.19f*bicep+.12f*wrist));
    p.z*=1+.13f*bicep+.10f*wrist;
    return p;
}
static void facet(int mat,int quad,V3 a,V3 b,V3 c,V3 d){
    assert(rig.count<COUNT(panels));
    panels[rig.count++]=(Facet){{mirror_x(a),mirror_x(b),mirror_x(c),quad?mirror_x(d):d},.finish=mat,.quad=quad,.joint=rig.bind};
}
#define slab(m,a,b,c,d) facet(m,1,a,b,c,d)
#define wedge(m,a,b,c) facet(m,0,a,b,c,P(0,0,0))
// Stamp a bevel and graphite return around each ridge.
static void stamping(int mat,V3 pivot,V3 inset,float thickness,const V3 *p,int n){
    V3 under=mul3(unit3(inset),thickness);
    V3 bevel=mul3(under,.20f);
    V3 normal[12],middle=P(0,0,0);
    assert(n<=COUNT(normal));
    for(int i=0;i<n;i++){
        V3 a=sub3(p[i],pivot),b=sub3(p[(i+1)%n],pivot);
        normal[i]=unit3(cross3(a,b));
        if(dot3(normal[i],inset)>0)normal[i]=mul3(normal[i],-1);
        middle=add3(middle,normal[i]);
    }
    middle=unit3(middle);
    for(int i=0;i<n;i++){
        V3 a=p[i],b=p[(i+1)%n];
        V3 aa=add3(a,mul3(sub3(pivot,a),.075f));
        V3 bb=add3(b,mul3(sub3(pivot,b),.075f));
        aa=sub3(aa,bevel);bb=sub3(bb,bevel);
        slab(SEAL,a,b,add3(b,under),add3(a,under));
        slab(mat==BRASS?INLAY:mat==IRON?SHELL:LIP,a,b,bb,aa);
        wedge(mat,aa,bb,pivot);
        Facet *f=&panels[rig.count-1];
        f->soft=1;
        V3 adjacent[3]={unit3(add3(normal[i],normal[(i+n-1)%n])),
                        unit3(add3(normal[i],normal[(i+1)%n])),middle};
        for(int j=0;j<3;j++)
            f->normal[j]=mirror_x(unit3(add3(mul3(normal[i],.235f),mul3(adjacent[j],.765f))));

    }
}
typedef struct {int16_t y,x,z; float rx,rz;} Ring;
static V3 section(Ring r,float theta){
    return P(r.x+r.rx*sinf(theta),r.y,r.z+r.rz*cosf(theta));
}
static void loft(int mat,int n,const Ring *r,int h){
    for(int i=0;i<n;i++){
        float u=(i-.5f)*(2*PI/n),v=(i+.5f)*(2*PI/n);
        for(int j=1;j<h;j++)
            slab(mat,section(r[j-1],u),section(r[j-1],v),section(r[j],v),section(r[j],u));
        for(int j=0;j<h;j+=h-1)
            wedge(mat,P(r[j].x,r[j].y,r[j].z),section(r[j],u),section(r[j],v));
    }
}// Cylinders for inlaid conductors, hydraulic rams, rivet heads and joints.
static void pin(int mat,V3 a,V3 b,float size,int n){
    V3 axis=unit3(sub3(a,b)),u=unit3(cross3(axis,fabsf(axis.x)<.92f?P(1,0,0):P(0,0,1)));
    V3 v=cross3(axis,u);
    for(int i=0;i<n;i++){
        float t=i*(2*PI/n),s=(i+1)*(2*PI/n);
        V3 x=add3(mul3(u,size*cosf(t)),mul3(v,size*sinf(t)));
        V3 y=add3(mul3(u,size*cosf(s)),mul3(v,size*sinf(s)));
        slab(mat,add3(a,x),add3(b,x),add3(b,y),add3(a,y));
        wedge(mat,b,add3(b,x),add3(b,y));
    }
}
// Barycentric mounting points keep vents and screws flush with the plates.
static V3 seat(int k,float u,float v){
    const Facet *p=&panels[k];
    return mirror_x(add3(add3(mul3(p->v[0],u),mul3(p->v[1],v)),mul3(p->v[2],1-u-v)));
}
static void bolt(int k,float u,float v,float r){
    V3 axis=mirror_x(panels[k].normal[2]),pos=add3(seat(k,u,v),mul3(axis,.33f*r));
    int first=rig.count;
    V3 d=mul3(unit3(axis),r);
    pin(SEAL,sub3(pos,d),pos,r,8);
    V3 cap=add3(pos,mul3(d,.15f));
    pin(BRASS,pos,cap,r*.7f,8);
    pin(VOID,cap,add3(cap,mul3(d,.16f)),r*.4f,6);
    for(int i=first;i<rig.count;i++)panels[i].detail=1;
}
static void slots(int k,int n,float size){
    int first=rig.count;
    for(int i=0;i<n;i++){
        float u=.16f+.56f*i/(n-1);
        pin(VOID,seat(k,.86f*u,.86f*(1-u)),seat(k,.52f*u,.52f*(1-u)),size,5);
    }
    for(int i=first;i<rig.count;i++)panels[i].detail=1;
}

// One stream per bone. Plate and pin coordinates are local to a Y band.
// Widths, depths and materials share the same 8-bit records for both sides.
#define END 0
#define BYTES(...) COUNT(((uint8_t[]){__VA_ARGS__}))
#define AX(a,b,c) a,b,c
#define FR 0,0,-100
#define BK 0,0,100
#define UP 0,100,0
#define OUT -100,0,0
#define PL(m,d,axis,y,...) 12+BYTES(__VA_ARGS__)/3,m,d,(y)/10,axis,__VA_ARGS__
#define PIN(m,n,r,y,...) 1,m,n,(y)/10,(int)((r)>20?200+(r):10*(r)+.5),__VA_ARGS__
#define R(y,x,z,a,b) (y)&255,(y)>>8,x,z,(int)((a)*2+.5),(int)((b)*2+.5)
#define FORM(m,n,...) BYTES(__VA_ARGS__)/6,m,n,__VA_ARGS__
#define BOLT(k,u,v,r) 22,k,r,u,v
#define VENT(k,n,r) 23,k,n,r
#define COLLAR(y,r) FORM(WEB,20,R(y,0,-4,r,r),R(y+3,0,-4,r+2,r+2),R(y+6,0,-4,r+2,r+2))
#define SPINE(y,t,z) PL(SHELL,8,BK,y,0,t+10,z-5,-14,t,z,14,t,z,12,t+14,z,0,t+23,z,-12,t+14,z)
#define RIBS(y,x,t) PL(SHELL,11,AX(-100,0,-60),y,x-27,40,54-t,x,5,18,x-22,28,52-t,x-53,53,61-t,x-57,81,58-t,x-17,53,43-t,x+2,29,5),\
    PL(IRON,10,OUT,y,x,48,-8,x+3,3,-18,x+4,19,22,x-7,53,35,x-16,69,-15,x-12,51,-46,x-2,20,-46)
#define BACK(m,b,x,y,z) PL(m,11,BK,b,50,y,z+7,15,y+17,z,x,y-38,z+32,x-5,y-5,z+36,24,y+43,z+6,13,y+39,z+2)
#define FINGER(x,y,z) FORM(SHELL,6,R(y,x+13,z,15,7),R(y+10,x+10,z,17,7),R(y+19,x+5,z,14,6),R(y+23,x,z,11,5)),\
    PIN(SEAL,5,4.8,540,x-8,y-522,z,x-11,y-534,z)
#define TREAD(j) PIN(j?SHELL:BRASS,6,4,990,8+j*j,6,24+18*j,70-j*j,6,24+18*j)
static const uint8_t shell[]={
    // Axial core
    FORM(WEB,20, R(98,0,-5,35,37), R(153,0,-4,40,42), R(168,0,-5,73,45), R(200,0,-2,116,62), R(239,0,-1,124,71), R(273,0,-2,114,68), R(340,0,-4,90,59), R(390,0,-4,72,50), R(430,0,-2,77,49), R(466,0,-3,91,56), R(492,0,-3,86,52), R(518,0,-5,50,40)),
    FORM(SEAL,16, R(99,0,-5,36,36), R(149,0,-3,42,42), R(173,0,-2,47,48)),
    COLLAR(113,38), COLLAR(123,39.6), COLLAR(133,41.2), COLLAR(143,42.8), COLLAR(153,44.4),
    PL(IRON,10,FR,140, 0,24,49, -17,4,38, 17,4,38, 21,34,39, 0,58,59, -21,34,39),
    FORM(SEAL,16, R(405,0,0,78,50), R(437,0,0,85,55)),
    FORM(SHELL,16, R(410,0,0,80,53), R(414,0,0,85,57), R(432,0,0,88,58), R(437,0,0,82,55)),
    PL(IRON,10,FR,420, 0,37,68, -38,8,53, 38,8,53, 31,48,54, 0,77,52, -31,48,54),
    PL(SHELL,12,FR,200, 0,47,97, -13,13,76, 0,7,79, 13,13,76, 10,76,86, 0,121,80, -10,76,86),
    PL(BRASS,5,FR,220, 0,26,103, -5,1,95, 5,1,95, 0,54,98),
    PL(SIGNAL,1,FR,230, 0,21,105, -2,2,101, 2,2,101, 0,36,102),
    PL(IRON,14,BK,160, 0,89,-85, -27,8,-59, 27,8,-59, 24,116,-77, 8,190,-67, -8,190,-67, -24,116,-77),
    SPINE(190,3,-75), SPINE(210,7,-81), SPINE(240,1,-84), SPINE(260,5,-85), SPINE(280,9,-82), SPINE(310,3,-77),
    END,
    // Clavicles, breastplate, back vents
    PL(IRON,9,OUT,100, 45,45,-6, 31,6,-32, 42,20,11, 47,47,31, 52,78,38, 59,70,-36, 44,28,-44),
    PL(BLADE,9,AX(-60,0,-100),120, 37,41,40, 40,1,20, 49,29,30, 55,55,49, 21,89,65, 14,62,53, 26,45,34),
    PIN(IRON,5,3.2,120, 40,6,19, 29,45,35),
    PIN(BRASS,5,2,120, 38,5,23, 27,45,38),
    PIN(INLAY,5,2,160, 27,5,38, 12,36,63),
    PIN(BRASS,5,2,190, 12,6,63, 7,28,81),
    PIN(SEAL,5,4,120, 46,5,-29, 45,52,-57),
    PIN(BRASS,5,2,120, 44,6,-30, 41,51,-59),
    PL(IRON,11,UP,120, 71,54,-1, 43,9,-32, 49,29,19, 55,54,43, 122,59,33, 124,58,-44, 66,31,-48),
    PL(SHELL,12,FR,160, 60,31,64, 13,63,74, 47,10,49, 86,9,39, 110,21,28, 86,39,59, 49,44,72),
    PL(BLADE,7,UP,150, 78,27,52, 48,13,33, 80,4,21, 110,17,19, 85,27,47, 53,29,44),
    PL(SHELL,17,FR,190, 54,47,95, 5,64,84, 44,29,80, 87,4,53, 113,18,34, 125,44,13, 100,63,49, 51,86,76, 5,122,82),
    PL(BLADE,9,FR,180, 52,31,90, 7,58,88, 38,25,80, 89,0,57, 109,10,43, 78,28,74, 47,41,90, 8,73,91), BOLT(6,58,13,21), BOLT(2,42,18,21),
    PIN(SEAL,5,2,220, 11,35,92, 46,3,91),
    PIN(SEAL,5,2,200, 46,23,91, 87,2,68),
    PIN(BRASS,5,1.2,220, 21,26,94, 47,2,93),
    PIN(BRASS,5,1.2,210, 47,12,93, 67,2,83),
    PL(IRON,10,AX(-62,0,-100),240, 87,25,68, 118,6,31, 114,33,32, 71,54,62, 47,50,76, 61,35,77, 97,17,54),
    PIN(SEAL,5,4.5,250, 102,7,53, 56,31,77),
    PIN(BRASS,5,3.2,250, 102,7,55, 56,31,80),
    PIN(BRASS,5,3.2,280, 56,1,80, 18,37,81),
    PIN(INLAY,5,1,270, 58,9,82, 28,37,84),
    PL(IRON,11,FR,280, 33,29,82, 4,41,75, 44,8,74, 76,18,53, 53,36,70, 10,71,68),
    RIBS(270,103,0), RIBS(300,94,3), RIBS(330,85,6),
    PL(SHELL,8,FR,310, 24,42,72, 2,41,69, 50,9,65, 52,32,61, 5,65,65),
    PL(IRON,8,FR,340, 24,38,67, 2,37,64, 45,5,60, 47,28,56, 5,61,60),
    PL(IRON,8,FR,370, 24,34,62, 2,33,59, 40,1,55, 42,24,51, 5,57,55),
    PIN(SEAL,5,3,320, 11,5,74, 10,75,63),
    PIN(BRASS,5,1.2,340, 8,5,73, 6,58,64),
    PL(SHELL,7,FR,390, 28,28,61, 2,34,56, 42,10,49, 78,4,35, 88,30,11, 69,36,42, 4,51,57),
    PIN(BRASS,5,1.7,400, 45,7,52, 15,26,62),
    PL(IRON,10,AX(-50,0,-100),420, 69,38,47, 34,31,55, 85,6,22, 101,36,7, 93,63,17, 57,66,52, 31,56,56),
    PL(SHELL,14,BK,150, 59,77,-83, 19,10,-54, 71,5,-47, 121,33,-41, 115,85,-39, 90,113,-62, 20,148,-75),
    PL(BLADE,8,BK,140, 63,45,-69, 12,17,-59, 58,7,-51, 118,28,-39, 91,53,-62, 46,66,-77, 20,63,-75),
    PIN(BRASS,5,2.1,170, 20,9,-73, 21,95,-85),
    PIN(INLAY,5,1.3,260, 21,0,-87, 21,24,-78),
    FORM(SEAL,8, R(118,32,-21,9,17), R(146,38,-27,15,22), R(173,41,-32,19,26)),
    PIN(SEAL,5,2,210, 29,0,-83, 33,28,-82),
    PIN(SEAL,5,2,200, 36,9,-83, 40,36,-83),
    PIN(SEAL,5,2,200, 43,8,-83, 47,34,-83),
    PIN(SEAL,5,2,200, 50,7,-84, 54,32,-84),
    PIN(SEAL,5,2,200, 57,6,-84, 61,30,-85),
    PIN(SEAL,5,3,250, 28,24,-80, 60,8,-80),
    PIN(BRASS,5,2,260, 29,17,-82, 62,1,-82),
    PIN(BRASS,5,2,240, 62,21,-82, 90,8,-67),
    BACK(SHELL,240,102,40,-77), BACK(IRON,270,94,42,-73), BACK(SHELL,300,86,44,-69), BACK(IRON,330,78,46,-65),
    PL(IRON,12,BK,430, 44,39,-64, 3,8,-57, 72,5,-37, 92,34,-18, 71,68,-40, 12,81,-54),
    END,
    // Shoulder
    FORM(IRON,14, R(165,131,-4,22,29), R(186,140,-5,39,52), R(218,148,-5,43,55), R(259,149,-6,35,39), R(277,147,-8,32,31)),
    PL(SHELL,13,UP,150, 142,0,-6, 76,5,3, 110,8,30, 157,14,32, 189,35,9, 179,22,-32, 142,4,-44, 95,1,-40),
    PL(BLADE,13,AX(0,50,-100),150, 133,26,50, 82,8,25, 122,1,34, 159,11,39, 190,34,19, 161,35,48, 130,48,53, 104,29,47), BOLT(0,22,49,34), VENT(4,3,133),
    PL(IRON,12,FR,180, 149,19,52, 112,6,44, 141,18,51, 184,5,29, 183,27,29, 154,50,46, 123,41,41),
    PL(SHELL,14,AX(-60,0,-100),180, 167,32,56, 130,24,54, 158,7,50, 190,3,30, 201,30,18, 187,59,28, 139,44,54), BOLT(3,31,17,32),
    PL(BLADE,9,OUT,160, 194,37,6, 163,7,31, 184,13,-41, 196,30,-42, 205,59,-23, 201,47,21, 188,25,31),
    PL(SHELL,12,OUT,210, 188,29,10, 184,9,37, 195,3,15, 192,13,-39, 180,41,-47, 177,71,-9, 178,53,16),
    PL(IRON,10,FR,220, 154,26,47, 128,4,44, 164,12,42, 186,22,15, 172,36,29, 137,32,44, 120,23,40),
    PL(IRON,11,AX(-100,0,100),160, 183,28,-44, 143,3,-43, 187,15,-37, 197,47,-29, 184,85,-28, 156,58,-46),
    PL(SHELL,12,BK,140, 144,40,-60, 88,15,-36, 143,9,-49, 186,33,-45, 159,53,-58, 122,64,-62, 93,44,-54),
    PL(BLADE,14,BK,180, 166,29,-63, 119,29,-58, 175,3,-52, 194,8,-35, 186,43,-43, 169,71,-48, 151,52,-61, 126,50,-59), BOLT(4,21,39,34), VENT(0,4,124),
    PIN(SEAL,5,4.5,190, 124,0,48, 120,38,44),
    PIN(BRASS,5,2.3,190, 125,1,50, 119,36,48),
    PIN(VOID,5,2,220, 139,6,54, 173,13,42),
    PIN(INLAY,5,1.4,220, 140,6,56, 166,11,46),
    PIN(BRASS,5,2.4,150, 111,4,-31, 165,9,-35),
    PIN(INLAY,5,1.6,230, 158,2,46, 179,6,34),
    PIN(BRASS,5,2.4,160, 98,1,-47, 118,35,-66),
    END,
    // Upper arm, elbow, gauntlet
    FORM(WEB,12, R(228,146,0,37,41), R(278,146,-1,32,35), R(304,144,-3,36,42), R(332,143,-8,31,35), R(362,139,-13,25,28)),
    PIN(SEAL,8,10,260, 164,2,12, 154,90,5),
    PIN(BRASS,8,6,250, 165,4,12, 155,105,5),
    PIN(IRON,8,8,270, 162,8,12, 155,69,5),
    PIN(BRASS,7,5,240, 119,5,20, 116,88,-3),
    PIN(BRASS,7,6,240, 143,0,-43, 144,95,-36),
    PIN(IRON,7,6,250, 165,5,33, 164,69,29),
    PIN(BRASS,5,2.8,250, 165,8,38, 164,60,35),
    PIN(BRASS,5,2,270, 118,3,24, 119,58,26),
    PIN(BRASS,5,2,320, 119,8,26, 132,26,25),
    PIN(SEAL,5,3,270, 168,3,17, 162,65,16),
    PL(SHELL,10,FR,260, 146,42,47, 125,24,30, 142,0,38, 163,13,32, 165,49,29, 149,77,27, 135,84,23, 118,59,23), VENT(3,3,106), BOLT(1,22,31,22),
    PL(IRON,9,OUT,260, 173,43,14, 162,7,13, 175,18,-14, 174,53,-29, 160,82,-14, 160,63,17),
    PL(BLADE,9,OUT,260, 173,48,-25, 172,7,-19, 178,37,-21, 166,74,-37, 151,81,-37, 157,21,-44),
    PL(SHELL,10,BK,260, 138,44,-50, 117,4,-34, 145,12,-42, 147,64,-47, 136,86,-42, 119,61,-36),
    PIN(SEAL,12,29,360, 112,1,-12, 165,1,-12),
    PIN(SHELL,10,25,360, 157,1,-12, 168,1,-12),
    PIN(BRASS,10,18,360, 168,1,-12, 169,1,-12),
    PIN(IRON,10,15,360, 169,1,-12, 171,1,-12),
    PIN(VOID,6,7,360, 171,1,-12, 173,1,-12),
    END,
    FORM(WEB,12, R(362,139,-13,25,28), R(389,138,-11,28,33), R(420,136,-5,30,35), R(479,131,6,20,22), R(507,131,9,20,22)),
    FORM(IRON,10, R(383,138,-10,28,32), R(407,137,-6,34,39), R(434,135,0,29,35), R(478,132,7,22,24)),
    PL(SHELL,10,OUT,370, 169,47,8, 165,4,6, 175,18,-29, 179,45,-32, 164,81,-5, 152,100,12, 159,60,26),
    PL(BLADE,12,FR,360, 155,51,35, 136,33,24, 152,9,18, 174,28,8, 178,50,8, 152,82,29, 144,112,31, 138,82,37), BOLT(1,44,31,22),
    PL(SHELL,9,FR,370, 122,59,39, 104,24,2, 113,6,7, 134,30,33, 132,86,34, 124,110,32, 106,73,19),
    PL(IRON,10,AX(100,0,0),380, 105,37,8, 112,2,-30, 101,17,-5, 107,55,18, 113,95,-4, 108,62,-18),
    PL(SHELL,12,BK,350, 142,63,-51, 124,10,-45, 150,3,-47, 170,39,-30, 166,79,-24, 143,124,-18, 117,105,-16, 111,47,-34),
    PIN(SEAL,5,5,400, 137,4,33, 135,75,31),
    PIN(BRASS,5,3.6,400, 137,5,36, 135,75,34),
    PIN(SIGNAL,5,1.1,400, 137,9,39, 136,54,38),
    FORM(SHELL,10, R(473,131,8,23,25), R(479,131,9,26,27), R(490,130,10,24,27)),
    FORM(BRASS,10, R(489,130,10,24,27), R(493,130,10,23,26)),
    FORM(IRON,10, R(493,130,10,22,24), R(508,130,11,25,28), R(537,129,14,24,29), R(553,126,14,18,23)),
    PL(BLADE,6,OUT,500, 158,22,11, 149,3,-5, 149,4,34, 148,39,39, 144,45,-11, 151,22,-18),
    FINGER(121,534,-8), FINGER(122,539,6), FINGER(123,539,20), FINGER(124,539,34),
    PIN(IRON,7,10,510, 125,5,36, 110,34,33),
    PIN(SHELL,7,8.5,540, 110,1,33, 109,10,15),
    END,
    // Thigh, shin, boot
    FORM(WEB,14, R(448,49,-6,41,47), R(496,52,-2,48,56), R(544,53,0,48,56), R(588,52,2,43,51), R(653,50,0,33,39), R(694,48,1,28,32)),
    PL(SHELL,13,FR,470, 53,61,65, 12,45,38, 27,9,52, 65,17,56, 96,48,21, 80,107,38, 50,144,48, 25,100,49),
    PL(IRON,11,FR,560, 40,42,55, 18,0,35, 50,64,46, 81,14,36, 66,82,39, 32,93,39, 19,67,30),
    PL(BLADE,10,AX(-100,0,-70),470, 94,72,29, 90,8,27, 101,25,12, 102,83,4, 84,119,25, 74,104,47),
    PL(IRON,11,OUT,490, 103,49,-10, 93,2,-41, 99,7,9, 95,72,29, 74,152,10, 74,131,-29, 86,73,-45),
    PL(SHELL,13,BK,480, 51,52,-66, 15,14,-43, 65,2,-53, 89,32,-42, 85,90,-36, 62,150,-43, 22,102,-42),
    PIN(BRASS,5,2.5,540, 98,3,21, 77,86,26),
    PIN(SEAL,5,5,560, 53,5,-51, 52,105,-37),
    PIN(SEAL,12,33,690, 17,1,0, 81,1,0),
    PIN(IRON,10,26,690, 76,1,0, 85,1,0),
    PIN(BRASS,8,15,690, 85,1,0, 87,1,0),
    PIN(VOID,8,11,690, 87,1,0, 88,1,0),
    PL(BLADE,12,FR,640, 48,41,55, 15,25,21, 40,0,42, 77,15,26, 83,53,21, 56,85,38, 25,74,31),
    END,
    FORM(WEB,14, R(694,48,1,28,32), R(735,47,-6,30,32), R(775,44,-14,36,41), R(807,42,-15,34,37), R(878,37,-8,22,25), R(935,35,-5,22,24)),
    PL(SHELL,9,FR,690, 52,28,46, 20,6,31, 47,17,49, 79,4,22, 66,43,28, 41,58,42, 23,43,26),
    FORM(IRON,10, R(743,45,-9,34,41), R(776,44,-11,39,45), R(803,42,-10,37,43), R(893,35,-5,26,29), R(920,35,-5,25,28)),
    PL(SHELL,10,FR,720, 43,74,45, 13,17,24, 43,23,40, 76,0,16, 73,62,19, 51,157,24, 34,182,31, 15,119,21),
    PL(IRON,8,OUT,720, 76,51,16, 71,6,-18, 85,27,-26, 82,79,-11, 57,165,-6, 58,116,21, 72,44,26),
    PL(SHELL,10,BK,710, 46,71,-62, 13,44,-31, 45,7,-43, 74,29,-30, 78,73,-38, 50,166,-37, 16,111,-34),
    PIN(BRASS,5,2,770, 74,9,21, 54,91,24),
    PIN(VOID,5,3,760, 52,2,-59, 38,146,-31),
    FORM(SHELL,10, R(890,35,-7,26,31), R(902,35,-6,31,36), R(929,35,-4,29,35)),
    FORM(BRASS,10, R(922,35,-4,30,36), R(927,35,-4,30,36)),
    END,
    FORM(IRON,12, R(927,35,-4,27,32), R(951,37,6,32,49), R(969,39,22,35,69), R(987,39,23,36,72)),
    FORM(SEAL,12, R(979,39,23,36,71), R(991,39,24,38,74), R(997,39,24,37,73)),
    TREAD(-3),TREAD(-2),TREAD(-1),TREAD(0),TREAD(1),TREAD(2),TREAD(3),
    PL(SHELL,8,UP,930, 40,26,71, 13,12,27, 57,5,25, 73,29,49, 63,43,85, 40,43,96, 13,43,79),
    PL(IRON,7,FR,910, 39,31,43, 14,20,26, 47,3,30, 63,22,22, 62,36,46, 24,46,48),
    END
};
static V3 point(const uint8_t *p,int y){
    return P((uint8_t)(p[0]+40)-40,y+p[1],(int8_t)p[2]);
}
static const uint8_t *part(const uint8_t *p){
    int anchor=0;
    while(*p){
        int h=*p++,m=*p++,n=*p++;
        if(h>=22){
            int k=anchor+3*m;
            assert(panels[k].soft);
            if(h==22){bolt(k,p[0]*.01f,p[1]*.01f,n*.1f);p+=2;}
            else slots(k,n,*p++*.01f);
        }else if(h==1){
            int y=p[0]*10;
            pin(m,point(p+2,y),point(p+5,y),p[1]>200?p[1]-200:p[1]*.1f,n);
            p+=8;
        }else if(h<=12){
            Ring r[12];
            for(int j=0;j<h;j++,p+=6)
                r[j]=(Ring){p[0]+p[1]*256,p[2],(int8_t)p[3],.5f*p[4],.5f*p[5]};
            loft(m,n,r,h);
        }else{
            V3 vertices[10],axis=P((int8_t)p[1],(int8_t)p[2],(int8_t)p[3]);
            h-=12;
            assert(h>=4&&h<=COUNT(vertices));
            int y=p[0]*10;
            p+=4;
            for(int j=0;j<h;j++,p+=3)vertices[j]=point(p,y);
            anchor=rig.count+2;
            stamping(m,vertices[0],axis,n,vertices+1,h-1);
        }
    }
    return p+1;
}
// Centiseconds and degrees except shoulder pitch in 2° units.
enum { PITCH, BANK, NECK, OPEN, SWING, ELBOW=6, LEG, SHIN=9, SPLAY=11, NPOSE };
static const struct { short t; int8_t a[NPOSE]; } keys[]={
// time   chest   head  arms L/R bend    thighs  shins  outward
    {1200,{0}},
    {1650,{2,0,-3,8,2,2,8,-5,-5,4,4,14}},
    {2050,{0,0,4,6,1,3,10,-4,-4,4,4,13}},
    {2430,{4,0,9,10,5,2,16,-11,-11,7,7,16}},
    {2750,{-4,0,-11,6,4,6,23,-18,-18,12,12,16}},
    {2840,{8,0,-6,12,3,4,20,-19,-19,14,14,16}},
    {2917,{41,0,-12,39,-14,-24,38,-69,-69,32,32,29}},
    {2940,{38,0,-18,36,-11,-20,42,-64,-64,31,31,29}},
    {2972,{13,0,-19,21,2,4,55,-36,-36,18,18,20}},
    {3015,{47,0,-18,38,-24,-10,32,-78,-78,41,41,33}},
    {3050,{33,0,-26,32,-12,-15,40,-63,-63,32,32,26}},
    {3100,{36,0,-8,20,-8,-4,29,-58,-58,24,24,23}},
    {3175,{13,0,7,9,-3,1,20,-32,-32,15,15,16}},
    {3410,{6,0,11,5,3,5,25,-17,-25,17,21,8}},
    {3740,{-4,0,-6,4,5,3,19,-5,-9,12,9,4}},
    {3910,{-7,0,-16,5,3,4,24,-7,-13,14,16,5}},
    {3996,{9,0,4,0,2,4,54,-26,-44,17,16,10}},
    {4025,{0,0,-14,34,5,7,42,-36,-54,21,15,13}},
    {4044,{-7,-3,-12,63,13,10,17,-32,-43,23,14,13}},
    {4071,{22,-6,-15,50,16,-5,33,-11,-56,45,14,10}},
    {4122,{72,-12,-52,14,7,-77,12,63,2,89,77,8}},
    {4157,{68,-9,-45,18,6,-75,15,68,29,79,93,6}},
    {4232,{58,11,-40,45,7,-21,25,59,34,84,73,6}},
    {4370,{74,35,-49,40,-9,11,13,56,74,85,93,7}},
    {4490,{84,-12,-54,32,-9,-68,19,82,47,94,116,4}},
    {4610,{80,-38,-52,43,10,-12,16,74,44,95,91,8}},
    {4760,{65,-49,-44,50,8,-15,20,61,32,78,92,10}},
    {4900,{78,-8,-53,22,3,7,10,58,76,99,89,6}},
    {5040,{85,17,-55,38,-66,-8,22,43,82,116,90,4}},
    {5160,{79,41,-52,46,-14,6,13,42,74,94,88,8}},
    {5300,{66,49,-44,52,-10,7,17,32,64,84,77,9}},
    {5470,{85,-14,-55,35,-9,-68,17,74,52,91,110,4}},
    {5570,{77,-44,-51,42,10,-14,18,71,40,92,85,7}},
    {5650,{61,-27,-38,32,5,-2,14,54,29,80,68,5}},
    {5770,{22,-4,-17,34,-2,-6,18,17,-16,45,41,9}},
    {5990,{2,0,-7,9,4,2,12,-1,-7,7,12,4}},
    {6150,{4,0,9,7,1,3,10,-7,-10,11,15,5}},
    {6210,{23,-6,-7,19,11,8,26,-20,-27,22,30,9}},
    {6310,{78,-16,-38,48,7,2,15,61,75,96,88,7}},
    {6480,{94,14,-42,63,0,-7,11,84,69,101,96,10}},
    {7970,{8,18,-7,49,5,1,18,-16,-4,19,20,8}},
    {8370,{0,-5,8,18,2,-4,22,-4,-15,13,18,5}},
    {8610,{3,0,-6,7,2,4,14,-6,-4,6,9,5}},
    {8800,{0}}
};
BUFFER(Bone,bones,[14]);
#define bones GET(bones) // chest, head, then paired plates, arms and legs
static V3 turn(Bone b,V3 v){
    return add3(add3(mul3(b.x,v.x),mul3(b.y,v.y)),mul3(b.z,v.z));
}
V3 posed(int i,V3 v){return add3(bones[i].p,turn(bones[i],v));}
// Legs rotate absolutely, arms inherit shoulder bank.
static void joint(int i,int parent,V3 pivot,float pitch,float spread,int relative){
    float c=cosf(pitch),s=sinf(pitch),u=cosf(spread),v=sinf(spread);
    Bone b={.x=P(u,-v*c,v*s),.y=P(v,u*c,-u*s),.z=P(0,s,c)};
    if(relative){
        b.x=turn(bones[parent],b.x);b.y=turn(bones[parent],b.y);b.z=turn(bones[parent],b.z);
    }
    b.p=sub3(parent<0?pivot:posed(parent,pivot),turn(b,pivot));
    bones[i]=b;
}
float pose(float t){
    int k=1;
    while(k<COUNT(keys)-1&&t*100>keys[k].t)k++;
    float a[NPOSE],u=smooth(keys[k-1].t,keys[k].t,t*100);
    for(int i=0;i<NPOSE;i++)a[i]=mixf(keys[k-1].a[i],keys[k].a[i],u)*(PI/180);
    float lock=smooth(12,16.5f,t)*smooth(32.7f,31.1f,t);
    // Once airborne, roll about the spine instead of yawing the torso.
    float bank=a[BANK]*skim(t),c=cosf(bank),s=sinf(bank);
    joint(0,-1,P(0,474,0),a[PITCH],a[BANK]-.89f*bank,0);
    Bone b=bones[0];
    bones[0].x=add3(mul3(b.x,c),mul3(b.z,s));
    bones[0].z=sub3(mul3(b.z,c),mul3(b.x,s));
    joint(1,0,P(0,121,-4),a[NECK],0,1);
    for(int i=0;i<2;i++){
        int h=2*i-1,j=2+i*6;
        V3 arm=P(141*h,210,-4);
        float r=h*a[OPEN],d=2*a[SWING+i];
        joint(j,0,arm,.41f*d,.54f*r,1);
        joint(j+1,0,arm,d,r,1);
        joint(j+2,j+1,P(139*h,361,-12),-a[ELBOW],0,1);
        joint(j+3,0,P(48*h,474,0),a[LEG+i],h*a[SPLAY],0);
        float outward=asinf((81*lock-217*sinf(a[SPLAY]))/239);
        joint(j+4,j+3,P(48*h,691,0),a[SHIN+i],h*mixf(a[SPLAY],outward,lock),0);
        joint(j+5,j+4,P(48*h,930,0),fminf(2.64f,1.5f*a[SHIN+i])*(1-lock),0,0);
    }
    // Solve from planted soles until submerged, independent of stance width.
    V3 shift=mul3(sub3(P(0,930,0),posed(7,P(-48,930,0))),lock);
    shift.x=0;
    for(int i=0;i<COUNT(bones);i++)bones[i].p=add3(bones[i].p,shift);
    return a[OPEN];
}

void armor_init(void){
    rig.count=rig.bind=0;
    rig.side=1;
    const uint8_t *paired=part(shell);
    for(rig.side=-1;rig.side<=1;rig.side+=2){
        rig.bind=0;
        const uint8_t *p=part(paired);
        for(int i=0;i<6;i++){
            int first=rig.count;
            rig.bind=i+(rig.side<0?2:8);
            p=part(p);
            if(i==1||i==2)for(int k=first;k<rig.count;k++){
                Facet *f=panels+k;
                for(int j=0;j<3+f->quad;j++)f->v[j]=expand_arm(f->v[j]);
            }
        }
        assert(p==shell+sizeof shell);
    }
}
void armor3d(const Frame *f){
    int last=-1;
    for(int i=0;i<rig.count;i++){
        const Facet *p=panels+i;
        if(p->detail&&f->h<680)continue;
        if(p->joint!=last){last=p->joint;place(bones[last]);}
        Metal m=paint[p->finish];
        const V3 *v=p->v;
        if(p->soft){
            Vert a[3];
            for(int j=0;j<3;j++){
                a[j]=lit3(v[j],p->normal[j],m.rgb,m.shader);
                float k=j==2?.84f:.71f;
                a[j].r*=k;a[j].g*=k;a[j].b*=k;
            }
            tri3(a[0],a[1],a[2]);
        }else if(p->quad)panel3(v[0],v[1],v[2],v[3],m.rgb,m.shader);
        else face3(v[0],v[1],v[2],m.rgb,m.shader);
    }
    place(bones[1]);
}
