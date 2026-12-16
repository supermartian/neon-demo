// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Closed jaw rings concentrate vertices towards the face.
#include "mesh.h"

typedef struct { int16_t y,value; } KeyH;
static float gauss(float x){return expf(-x*x);}
static float area(float x,float y){return expf(-x*x-y*y);}
static float sample(const KeyH *k,int count,float y){
    if(y<=k[0].y)return k[0].value;
    int i=1;
    while(i<count&&k[i].y<y)i++;
    if(i>=count)return k[count-1].value;
    KeyH l=k[i>1?i-2:0],a=k[i-1],b=k[i],r=k[i+1<count?i+1:i];
    float h=b.y-a.y,u=(y-a.y)/h;
    float m=(b.value-l.value)/(float)(b.y-l.y),n=(r.value-a.value)/(float)(r.y-a.y);
    return mixf(a.value,b.value,u*u*(3-2*u))+u*(1-u)*h*(m-u*(m+n));
}
#define CURVE(k,y) (.01f*sample(k,COUNT(k),y))
static float rndh(int a,int b){
    unsigned h=135193u*a+0xdb2271u*b;
    h=(h^(h>>16))*0x7391au;
    h=(h^(h>>11))*0xc921113u;
    return (h^(h>>16))*0x1p-32f;
}
static const KeyH breadth[]={
    {0,0},{1,1000},{4,1990},{11,3140},{23,4180},{35,4670},{47,4840},
    {55,4880},{65,4710},{76,4825},{83,4790},{94,4415},{103,4260},
    {110,4120},{114,3920},{119,3440},{125,2660},{129,2010},{131,1570},{133,0}
};
static const KeyH front[]={
    {0,-600},{1,380},{4,1350},{11,2660},{23,4086},{35,4770},{45,4930},
    {54,5030},{59,5060},{64,4730},{72,4670},{81,4730},{89,4870},
    {99,4955},{106,4880},{112,4740},{117,4960},{123,5036},
    {128,4816},{131,4328},{133,3500}
};
static const KeyH rear[]={
    {0,-600},{1,-1700},{4,-2900},{11,-4100},{23,-5100},{38,-5600},{50,-5800},
    {65,-5700},{76,-5400},{89,-4900},{103,-4200},{112,-3670},{117,-2800},{121,-1400},
    {125,200},{129,1400},{131,2200},{133,3500}
};
static float skull_width(float y){
    if(y<3)return sqrtf(fmaxf(0,103*y-y*y));
    if(y>131)return sqrtf(fmaxf(0,(133-y)*123));
    return CURVE(breadth,y);
}
static float brow_arc(float x){
    float u=(x-20.7f)*.075f;
    return 55.85f-3.18f*u+1.29f*u*u;
}
static float eye_line(float x){
    float u=(x-20.7f)/12.15f;
    return 65.45f-2.35f*u+.57f*u*u;
}
static float seam(float x){
    return 102.65f+.90f*sq(x*.064f)+.29f*gauss(x*.23f)-.29f*gauss((x-9)*.37f);
}
// Brow and lip creases modulate shape and occlusion.
static float planes(float x,float y,float *occlusion){
    x=fabsf(x);
    if(y<42||x>47||y>131)return 0;
    float z=0,ao=1;
    float orbital=(x-20.7f)/12.15f,eye=y-eye_line(x),brow=y-brow_arc(x);
    float socket=area(.82f*orbital,eye*.135f);
    // Pairs of skewed axes stamp the brow, cheeks, nose and chin.
    // xy and height in hundredths, reciprocal radii and occlusion in thousandths.
    static const struct Field {int16_t x,y,rx,ry,h,ao; int8_t u,v;} fields[]={
        {600,5700,180,170,265,0,0,0},{1300,5092,120,119,260,0,0,16},
        {290,5400,620,230,-86,0,27,0},{3000,7700,79,150,697,0,0,24},
        {2100,7800,83,110,214,0,0,0},{2900,9347,110,95,-387,0,0,47},
        {3900,10500,118,100,242,0,0,0},{1000,9600,95,138,260,0,0,0},
        {1555,9500,318,104,-54,105,-51,0},
        {786,8560,290,280,593,0,0,0},{0,8980,77,390,0,720,0,0},
        {231,9500,840,240,58,0,0,0},{1715,10450,400,220,-135,0,0,0},
        {0,11130,67,528,-106,560,0,0},{700,12179,93,171,210,0,0,0},
        {0,12000,460,240,-64,0,0,0}
    };
    for(int i=0;i<(x<26?COUNT(fields):9);i++){
        struct Field p=fields[i];
        float a=x-.01f*p.x,b=y-.01f*p.y;
        float f=area((a+.01f*p.u*b)*(.001f*p.rx),(b+.01f*p.v*a)*(.001f*p.ry));
        z+=.01f*p.h*f;
        ao*=1-.001f*p.ao*f;
    }
    z+=4.03f*area(orbital*.79f,brow*.237f);
    z-=8.36f*socket;
    z+=3.14f*area(orbital*1.12f,eye*.185f);
    ao*=1-.88f*socket;
    float fold=area(orbital*.85f,(eye-5.6f+1.23f*orbital*orbital)*.84f);
    ao*=1-.47f*fold;
    z-=.51f*fold;
    if(x<26){
        static const KeyH dorsum[]={
            {49,0},{56,220},{61,370},{67,610},{75,1070},{81,1470},
            {84,1540},{86,1340},{87,990},{89,570},{91,180},{94,0}
        };
        float w=6.21f+1.19f*gauss((y-84)*.21f);
        float a=x/w;
        z+=CURVE(dorsum,y)*(.61f*gauss(a)+.39f*gauss(a*a*1.33f));
        float nostril=area((x-7.52f)*.332f,(y-88.09f+.28f*(x-7))*.78f);
        z-=2.33f*nostril;
        ao*=1-.95f*smooth(.11f,.59f,nostril);
        float d=y-seam(x);
        float mask=1-smooth(11,19,x);
        float crease=gauss(d*1.39f)*mask;
        z+=mask*(1.7f*gauss((d+1.4f)*.52f)+3.21f*gauss((d-2.5f)*.42f));
        z-=.69f*crease;
        ao*=(1-.95f*crease)*(1-.58f*mask*gauss((d+1.64f)*.42f));
    }
    float w=smooth(42,49,y)*smooth(131,126,y)*smooth(47,39,x);
    *occlusion=mixf(1,ao,w);
    return z*w;
}

static V3 surface(float s,float c,float y,float *ao){
    float x=s*skull_width(y);
    float f=CURVE(front,y),b=CURVE(rear,y),mid=(f+b)*.5f;
    float z=mid+(f-mid)*c;
    *ao=1;
    if(c>0){
        float flat=.38f+.28f*smooth(74,111,y);
        z+=flat*sq(s)*c*(f-mid)*.47f;
        z+=planes(x,y,ao)*smooth(.16f,.48f,c);
    }
    float lift=23.1f*smooth(.81f,-.86f,c)*smooth(82,125,y)*smooth(133,122,y);
    return v3(x,y-lift,z);
}
static V3 facial(float x,float y,float height){
    float s=x/skull_width(y),ao;
    V3 p=surface(s,sqrtf(fmaxf(.0001f,1-s*s)),y,&ao);
    p.z+=height;
    return p;
}
static V3 sidewall(float angle,float y,int sign,float lift){
    float s=sinf(angle),c=cosf(angle),ao;
    return add3(surface(s*sign,c,y,&ao),v3(s*sign*lift,0,c*lift));
}

enum { U=128, V=128 };
typedef struct {V3 p,n; float ao; uint32_t color;} Sample;
BUFFER(Sample,heads,[V+1][U]);
#define heads GET(heads)
BUFFER(Vert,screen,[V+1][U]);
#define screen GET(screen)
static float row_y(int j){
    static const KeyH steps[]={{0,0},{1,25},{3,200},{7,700},{22,3100},
       {36,5000},{65,7200},{86,8800},{110,10900},{123,12800},{126,13200},{128,13300}};
    return CURVE(steps,j);
}
void head_init(void){
    for(int j=0;j<=V;j++){
        float y=row_y(j);
        for(int i=0;i<U;i++){
            float t=(i-U*.5f)*(2.f/U);
            float theta=t*(1.26f+sq(t)*(PI-1.26f));
            Sample *out=heads[j]+i;
            out->p=surface(sinf(theta),cosf(theta),y,&out->ao);
            float grain=rndh(i,j)-.5f;
            float metal=smooth(1.04f,1.43f,fabsf(theta));
            float cheek=smooth(22,35,fabsf(out->p.x))*smooth(76,92,y);
            float beard=smooth(97,113,y)*smooth(110,118,y);
            float ao=.76f+.059f*grain-.19f*cheek-.13f*beard;
            out->color=mixc(0x51454b,0x36404e,metal);
            out->ao*=ao;
            if(out->p.z<0)out->ao*=.79f;
        }
    }
    for(int j=0;j<=V;j++)for(int i=0;i<U;i++){
        Sample *out=heads[j]+i;
        if(j==0||j==V)out->n=v3(0,j==0?-1:1,0);
        else{
            V3 right=sub3(heads[j][(i+1)%U].p,heads[j][(i+U-1)%U].p);
            V3 down=sub3(heads[j+1][i].p,heads[j-1][i].p);
            out->n=unit3(cross3(right,down));
        }
    }
}
static int skull(float res){
    enum { CLOSE=1500, MID=763, FAR=272 };
    int step=res>CLOSE?1:res>MID?2:res>FAR?4:8;
    for(int j=0;j<=V;j+=step)for(int i=0;i<U;i+=step){
        Sample *s=heads[j]+i;
        Vert a=lit3(s->p,s->n,s->color,SKIN);
        a.r*=s->ao;a.g*=s->ao;a.b*=s->ao;
        screen[j][i]=a;
    }
    // Morph edge midpoints and lighting from the coarser mesh.
    float threshold=step==1?CLOSE:step==2?MID:FAR;
    if(step<8&&res<threshold*1.29f){
        float blend=smooth(threshold,threshold*1.29f,res);
        for(int j=0;j<=V;j+=step)for(int i=0;i<U;i+=step){
            int di=i&step,dj=j&step;
            if(!(di||dj))continue;
            int l=i-di,r=(i+di)%U;
            Vert *v=&screen[j][i],a=screen[j-dj][l],b=screen[j+dj][r];
            if(a.q<=0||b.q<=0)continue;
            V3 p=mul3(add3(heads[j-dj][l].p,heads[j+dj][r].p),.5f);
            V3 pos=project3(add3(p,mul3(sub3(heads[j][i].p,p),blend)));
            v->x=pos.x;v->y=pos.y;v->q=pos.z;
            v->r=mixf((a.r+b.r)*.5f,v->r,blend);
            v->g=mixf((a.g+b.g)*.5f,v->g,blend);
            v->b=mixf((a.b+b.b)*.5f,v->b,blend);
        }
    }
    for(int j=step;j<=V;j+=step)for(int i=0;i<U;i+=step){
        int k=(i+step)%U;
        quad3(screen[j-step][i],screen[j-step][k],screen[j][k],screen[j][i]);
    }
    return step;
}
static Vert eyevert(float t,float edge,int sign,float open,float pulse){
    float m=1-t*t,x=20.7f+12.15f*t,y=eye_line(x);
    float top=y+m*(.73f-3.2f*open),bot=y+m*(1.18f+1.02f*open);
    float a=fabsf(t),inner=smooth(.58f,.18f,a);
    float v=.50f+.36f*inner+.13f*pulse;
    float k=smooth(0,.56f,open);
    float rim=gauss((a-.276f)*36);
    float val=v*k*(.41f+.59f*sinf(PI*edge));
    uint32_t c=mixc(0x0b4153,0x00fffa,.064f+inner*.90f);
    c=mixc(c,0xddffff,smooth(.202f,.036f,a)*.80f+.64f*rim);
    c=mixc(0x030715,c,val);
    return raw3(facial(sign*x,mixf(top,bot,edge),1.96f+.54f*inner+.33f*m*sinf(PI*edge)),c);
}
static void accents(int sign,int step,float open,float pulse){
    int cuts=step>=4?8:step>=2?14:24;
    for(int band=0;band<=(step<=2);band++){
        V3 l,r;
        for(int i=0;i<=cuts;i++){
            float a=i/(float)cuts,x=band?a*18.5f:5.75f+a*30.5f;
            float y=band?seam(x):brow_arc(x)+1.29f,w=.39f+1.18f*sinf(a*PI);
            V3 u=facial(sign*x,y-(band?.29f:w),band?.73f:.91f);
            V3 v=facial(sign*x,y+(band?.27f:w),band?.73f:.94f);
            if(i)panel3(l,u,v,r,band?0x100b0c:0x100c11,LIGHT);
            l=u;r=v;
        }
    }
    // Keep the lens centre flat and soften the glowing rim.
    if(step==1)cuts=46;
    Vert edge[4]={0};
    for(int i=0;i<=cuts;i++){
        float t=i*2.f/cuts-1,m=1-t*t,x=20.7f+12.15f*t,y=eye_line(x);
        float top=y+m*(.43f-3.2f*open)-.19f,bot=y+m*(1.49f+1.02f*open)+.19f;
        Vert point[4];
        point[0]=raw3(facial(sign*x,top,.88f),0x060711);
        point[1]=raw3(facial(sign*x,bot,.88f),0x060711);
        if(i)quad3(edge[0],point[0],point[1],edge[1]);
        edge[0]=point[0];edge[1]=point[1];
    }
    if(open>.001f){
        for(int i=0;i<=cuts;i++){
            float t=i*2.f/cuts-1;
            Vert point[4];
            for(int j=0;j<4;j++)point[j]=eyevert(t,j/3.f,sign,open,pulse);
            if(i)for(int j=0;j<3;j++)quad3(edge[j],point[j],point[j+1],edge[j+1]);
            for(int j=0;j<4;j++)edge[j]=point[j];
        }
    }
}
// Spectrum and bevel depths are relative to the glass at Z=51.
static V3 ledp(float x,float y,float h){
    return v3(x,37+y+.00072f*x*x,51+.163f*y-.0072f*y*y-.0083f*x*x-.0000017f*x*x*x*x+h);
}
static uint32_t hue(int i){
    static const uint32_t colors[]={
        0x01ffe2,0x00dfff,0x4788ff,0xee23fc,0xff1662,0xff4832,0xffb831
    };
    float t=i*5.9999f/22;
    int a=(int)t;
    return mixc(colors[a],colors[a+1],t-a);
}
static void led_rect(float x,float y,float X,float Y,float d,uint32_t c){
    panel3(ledp(x,y,d),ledp(X,y,d),ledp(X,Y,d),ledp(x,Y,d),c,LIGHT);
}
static void led_bezel(int step){
    static const struct Edge{float x,y,z; uint32_t c; int m;} contour[]={
        {30.3,7.92,-4.17,0x070a0f,DARK},
        {30.3,7.92,-1.1,0x181825,DARK},
        {29.98,7.65,-.4,0x445568,STEEL},
        {29.7,7.33,-.3,0x20232f,DARK},
        {28.98,6.61,-.27,0xb57335,GOLD},
        {28.6,6.24,-.16,0xf1c060,GOLD},
        {28.38,6.03,-.10,0x644328,GOLD},
        {27.61,5.31,-.07,0x131721,DARK},
        {27.22,4.87,-.21,0xa48149,GOLD},
        {27.15,4.81,-.44,0x0c1827,DARK}
    };
    int n=step<2?24:9;
    for(int i=1;i<COUNT(contour);i++){
        struct Edge a=contour[i-1],b=contour[i];
        for(int sign=-1;sign<2;sign+=2){
            float y=a.y*sign,Y=b.y*sign;
            for(int j=0;j<n;j++){
                float u=2.f*j/n-1,v=2.f*(j+1)/n-1;
                panel3(ledp(u*(a.x-1.15f),y,a.z),ledp(v*(a.x-1.15f),y,a.z),
                      ledp(v*(b.x-1.15f),Y,b.z),ledp(u*(b.x-1.15f),Y,b.z),a.c,a.m);
            }
            panel3(ledp(sign*a.x,-a.y+1.15f,a.z),ledp(sign*a.x,a.y-1.15f,a.z),
                  ledp(sign*b.x,b.y-1.15f,b.z),ledp(sign*b.x,-b.y+1.15f,b.z),a.c,a.m);
            for(int dir=-1;dir<2;dir+=2){
                panel3(ledp(sign*(a.x-1.15f),dir*a.y,a.z),ledp(sign*a.x,dir*(a.y-1.15f),a.z),
                      ledp(sign*b.x,dir*(b.y-1.15f),b.z),ledp(sign*(b.x-1.15f),dir*b.y,b.z),a.c,a.m);
            }
        }
    }
    for(int i=0;i<23;i++){
        float x=(i-11)*2.31f;
        led_rect(x-1.23f,-4.77f,x+1.23f,4.77f,-.37f,0x050917);
        if(step==1){
            float q=i%3?.084f:.145f;
            led_rect(x-q,-7.17f,x+q,-6.66f,-.07f,i%3?0x827054:0xf4c177);
            led_rect(x-q,6.73f,x+q,7.16f,-.07f,0x917660);
        }
    }
}
static void spectrum3(const Frame *f,int step){
    if(view3(v3(0,37,51)).z<-.48f)return;
    if(step<=2)led_bezel(step);
    float offset=step>2?1:0;
    for(int i=0;i<23;i++){
        float x=(i-11)*2.31f;
        float level_now=level(f->t,i);
        float amplitude=1.51f+8.43f*level_now;
        uint32_t color=hue(i);
        if(step>=2){
            led_rect(x-1.02f,4.18f-.845f*amplitude,x+1.04f,4.25f,offset,color);
            continue;
        }
        uint32_t dim=mixc(0x06101a,color,.078f);
        for(int j=0;j<10;j++){
            float y=4.18f-.841f*j;
            float power=smooth(-.11f,.51f,amplitude-j);
            uint32_t lit=mixc(color,0xffffef,.09f+.013f*j);
            uint32_t core=mixc(dim,lit,power);
            led_rect(x-.964f,y-.694f,x+.964f,y,0,core);
            if(f->h>5000){
                uint32_t accent=mixc(core,0xfff5fa,.29f*power*smooth(5000,6800,f->h));
                led_rect(x-.945f,y-.692f,x+.945f,y-.576f,.053f,accent);
            }
        }
    }
}
static void halo3(V3 p,float radius,int power,uint32_t c,float brightness){
    V3 o=project3(p);
    if(o.z<=0||o.x<-1||o.x>=W||o.y<-1||o.y>=H)return;
    int x=(int)o.x,y=(int)o.y;
    if(depth3[y][x]>o.z*(1+.002f)+.68f*o.z*o.z/660.f)return;
    glow(o.x,o.y,radius*o.z+1,radius*(power*.01f)*o.z+1,c,brightness);
}
void aura3d(const Frame *f){
    if(f->h<90)return;
    if(f->eye>.03f)for(int d=-1;d<=1;d+=2){
        V3 p=facial(d*20.7f,65.45f,2.25f);
        float visible=smooth(.06f,.4f,view3(p).z+d*.24f*view3(p).x);
        float strength=(.81f+.19f*f->pulse)*visible*f->eye;
        halo3(p,19,46,0x00fafa,.242f*strength);
        halo3(p,7,43,0x00fffe,(.42f+.48f*smooth(1600,703,f->h))*strength);
    }
    for(int i=0;i<23;i++){
        float power=level(f->t,i);
        V3 p=ledp((i-11)*2.31f,3.7f-3.8f*power,.3f);
        float weight=smooth(.02f,.47f,view3(p).z+.024f*p.x*view3(p).x);
        if(weight<.004f)continue;
        halo3(p,2.65f,137,hue(i),(.15f+.23f*power)*weight);
        if(f->h>900)halo3(p,9.8f,117,hue(i),(.016f+.055f*power)*weight);
    }
}
// Revolve the housings around a tilted lateral axis.
static V3 lug(int sign,float x,float r,float a){
    float z=cosf(a)*r;
    return v3(sign*(x-.064f*r*sinf(a)+.11f*z),75.5f+1.13f*r*sinf(a),-5+z);
}
static void ear_shell(int sign,int step){
    static const struct Ring {float x,r;uint32_t c;int material;} rings[]={
        {39,16.45,0x11121a,DARK},{48,16.45,0x677785,STEEL},
        {50.27,14.9,0x222634,DARK},{50.31,13.8,0x12141f,DARK},
        {52.82,13.66,0x929dad,STEEL},{53.65,12.65,0x364154,STEEL},
        {53.7,10.88,0x100f19,DARK},{52.98,10.3,0x11121b,DARK},
        {53.16,8.6,0xd59749,GOLD},{53.69,8.15,0x77432a,GOLD},
        {53.41,7.56,0x171922,DARK},{53.68,6.1,0x212638,GLASS},
        {54.58,4.8,0x343341,DARK},{54.26,2.1,0x070916,LIGHT},
        {53.8,.98,0xff9f50,LIGHT},{53.8,0,0,LIGHT}
    };
    int n=step==1?36:step==2?24:12;
    for(int i=0;i<n;i++){
        float a=2*PI*i/n,b=2*PI*(i+1)/n;
        for(int j=0;j+1<COUNT(rings);j++){
            struct Ring r=rings[j],s=rings[j+1];
            uint32_t c=r.c;
            if(j==5&&i%3==0)c=0x070c12;
            if(j==7&&i%4==1)c=0x646e88;
            panel3(lug(sign,r.x,r.r,a),lug(sign,r.x,r.r,b),
                  lug(sign,s.x,s.r,b),lug(sign,s.x,s.r,a),c,r.material);
        }
    }
}
typedef struct {float y,u,v;} Guard;
static Guard along(Guard a,Guard b,float t){
    return (Guard){mixf(a.y,b.y,t),mixf(a.u,b.u,t),mixf(a.v,b.v,t)};
}
static void plate(int sign,Guard p,Guard q,float a,float b,float start,float end,
                  uint32_t c,int mat){
    float x=mixf(p.u,p.v,a),X=mixf(p.u,p.v,b);
    float u=mixf(q.u,q.v,a),U1=mixf(q.u,q.v,b);
    panel3(sidewall(x,p.y,sign,start),sidewall(X,p.y,sign,end),
          sidewall(U1,q.y,sign,end),sidewall(u,q.y,sign,start),c,mat);
}
static void temple(int sign,int step){
    static const Guard cheek[]={
      {73.2,1.16,1.19},{78.3,1.054,1.38},{87,.75,1.47},
      {90,.686,1.63},{97,.68,1.68},{109,.661,1.56},{113,.712,1.39},
      {119,.795,1.01},{121,.886,.89}
    };
    static const Guard crown[]={
      {10.9,1.6,1.88},{15,1.34,2.21},{24.2,1.12,2.38},
      {31,.981,2.5},{44.1,.953,2.53},{52.3,1.003,2.44},
      {61.8,1.13,2.25},{69,1.39,2.19},{75.8,1.6,2.13},
      {86,1.77,2.04},{96,1.86,1.92}
    };
    for(int group=0;group<2;group++){
        const Guard *path=group?crown:cheek;
        int count=group?COUNT(crown):COUNT(cheek);
        int detail=step==1?3:1;
        for(int i=1;i<count;i++){
            Guard a=path[i-1],b=path[i];
            for(int j=0;j<detail;j++){
                float u=j/(float)detail,v=(j+1.f)/detail;
                Guard p=along(a,b,u),q=along(a,b,v);
                static const struct Strip {unsigned short u,v;uint8_t a,b;uint8_t mat;uint32_t c;} rims[]={
                    {0,55,73,86,LIGHT,0x100f1a},{55,75,86,130,STEEL,0x999daa},
                    {75,93,130,144,GOLD,0xd59045},{93,237,144,180,DARK,0x282e39},
                    {237,255,180,185,LIGHT,0x0a0c14},{255,285,191,245,STEEL,0x6e747e},
                    {957,1000,245,35,STEEL,0x768493}
                };
                for(int k=0;k<COUNT(rims);k++){
                    struct Strip r=rims[k];
                    int metal=group&&r.mat==GOLD;
                    plate(sign,p,q,.001f*r.u,.001f*r.v,.01f*r.a,.01f*r.b,
                          metal?0x343444:r.c,metal?STEEL:r.mat);
                }
                for(int k=0;k<8;k++){
                    float r=.285f+.084f*k,l=.285f+.084f*(k+1);
                    uint32_t c=!group&&i>=5?0x353b4c:0x323d50;
                    if(group&&k>5)c=0x25283b;
                    plate(sign,p,q,r,l,2.45f,2.45f,c,DARK);
                }
            }
        }
    }
    for(int k=0;k<6;k++){
        float y=86+3.81f*k;
        Guard p={y,1.96f+.012f*k,2.54f+.019f*k};
        Guard q={y+2.72f,p.u+.02f,p.v+.018f};
        for(int j=0;j<5;j++){
            plate(sign,p,q,.2f*j,.2f*(j+1),.6f,1,0x080a11,DARK);
            Guard b=p;b.y+=.64f;
            plate(sign,p,b,.2f*j,.2f*(j+1),.98f,1.2f,0xb98450,GOLD);
        }
    }
}
void head3d(const Frame *f){
    int step=skull(f->h);
    for(int d=-1;d<=1;d+=2){
        accents(d,step,f->eye,f->pulse);
        ear_shell(d,step);
        if(step<8){
            temple(d,step);

        }
    }
    spectrum3(f,step);
}
