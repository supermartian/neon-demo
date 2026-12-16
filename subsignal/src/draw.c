// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "demo.h"


static inline int lo(float x,int n){return x<0?0:x>n?n:(int)x;}
static inline void span(int y,int l,int r,uint32_t c,float a){
    uint32_t *p=pix[y];
    if(a>=1){
        c|=0xff000000u;
        for(int x=l;x<r;x++)p[x]=c;
    }else{
        for(int x=l;x<r;x++)p[x]=mixc(p[x],c,a);
    }
}
void gradient(uint32_t top,uint32_t bottom){
    for(int y=0;y<H;y++)span(y,0,W,mixc(top,bottom,y/(H-1.f)),1);
}
void rect(float x0,float y0,float x1,float y1,uint32_t c,float a){
    if(x0>x1){float t=x1;x1=x0;x0=t;}
    if(y0>y1){float t=y1;y1=y0;y0=t;}
    int l=lo(x0+.5f,W),r=lo(x1+.5f,W),b=lo(y1+.5f,H);
    for(int y=lo(y0+.5f,H);y<b;y++)span(y,l,r,c,a);
}
void ellipse(float x,float y,float rx,float ry,uint32_t c,float a){
    if(rx<=0||ry<=0||x+rx<0||x-rx>=W)return;
    int end=lo(y+ry+1,H);
    for(int j=lo(y-ry,H);j<end;j++){
        float v=(j-y)/ry, d=rx*sqrtf(fmaxf(0,1-v*v));
        int l=lo(x-d,W),r=lo(x+d,W);
        if(r>l){
            dot(l,j,c,a*(l+1-x+d));
            span(j,l+1,r,c,a);
            dot(r,j,c,a*(x+d-r));
        }else dot(l,j,c,a*sat(2*d));
    }
}
void glow(float x,float y,float rx,float ry,uint32_t c,float a){
    if(rx<=0||ry<=0||x+rx<0||x-rx>=W||a<=0)return;
    float ir=1/rx,ig=1/ry;
    float cr=((c>>16)&255)*a,cg=((c>>8)&255)*a,cb=(c&255)*a;
    int end=lo(y+ry+1,H);
    for(int j=lo(y-ry,H);j<end;j++){
        float v=(j-y)*ig,d=fmaxf(0,1-v*v),dx=rx*sqrtf(d);
        int r=lo(x+dx+1,W);
        for(int i=lo(x-dx,W);i<r;i++){
            float u=(i-x)*ir,b=d-u*u;
            uint32_t p=pix[j][i];
            b=b*b;
            pix[j][i]=rgb(((p>>16)&255)+cr*b,((p>>8)&255)+cg*b,(p&255)+cb*b);
        }
    }
}
// Traverse the longer axis so thin lines keep a subpixel edge.
void line(float x0,float y0,float x1,float y1,float w,uint32_t c,float a){
    if(w<=0||a<=0)return;
    float dx=x1-x0,dy=y1-y0;
    int flip=fabsf(dy)>fabsf(dx);
    float u=flip?y0:x0,v=flip?x0:y0,du=flip?dy:dx,dv=flip?dx:dy;
    if(du<0){u+=du;v+=dv;du=-du;dv=-dv;}
    if(du<.00001f){ellipse(x0,y0,w*.5f,w*.5f,c,a);return;}
    int n=flip?H:W,m=flip?W:H;
    float k=dv/du,half=.5f*w*sqrtf(1+k*k),s=fminf(1,half*2);
    int end=lo(u+du+1,n);
    for(int i=lo(u,n);i<end;i++){
        float h=v+k*(i-u);
        if(h+half<-.5f||h-half>=m)continue;
        int last=lo(h+half+1.5f,m);
        float cov=a*sat(fminf(i+1-u,u+du-i+1));
        for(int j=lo(h-half,m);j<last;j++){
            float t=fminf(s,half+.5f-fabsf(j-h));
            if(t>0){
                uint32_t *p=flip?&pix[i][j]:&pix[j][i];
                *p=mixc(*p,c,t*cov);
            }
        }
    }
}
static void poly(const float *x,const float *y,int n,uint32_t c,float a){
    float bot=0,top=H;
    for(int i=0;i<n;i++){bot=fmaxf(bot,y[i]);top=fminf(top,y[i]);}
    int end=lo(bot+.5f,H);
    for(int j=lo(top+.5f,H);j<end;j++){
        float l=W,r=0,h=j+.5f;
        for(int i=0,k=n-1;i<n;k=i++){
            if((y[k]>h)!=(y[i]>h)){
                float u=x[k]+(h-y[k])*(x[i]-x[k])/(y[i]-y[k]);
                l=fminf(l,u);r=fmaxf(r,u);
            }
        }
        span(j,lo(l+.5f,W),lo(r+.5f,W),c,a);
    }
}
void tri(float x0,float y0,float x1,float y1,float x2,float y2,uint32_t c,float a){
    poly((float[]){x0,x1,x2},(float[]){y0,y1,y2},3,c,a);
}
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,uint32_t c,float a){
    poly((float[]){x0,x1,x2,x3},(float[]){y0,y1,y2,y3},4,c,a);
}
