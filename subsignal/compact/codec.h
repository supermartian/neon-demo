// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Integer context mixer for the arm64 renderer. Encoder and decoder rebuild the
// same probability model from prior bits, so the file needs no dictionary.
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
typedef uint8_t Byte;
enum { HASH_BITS=23, NM=4, NS=20, NX=NS+13+NM };
typedef struct {uint8_t n[2],tag;} Freq;

static int64_t weights[5180][NX];
static int logn[256];
static unsigned short sigmoid[3073];

// AArch64 branch and page displacements share targets. Reversible on any word.
static unsigned normalize(unsigned x,unsigned i,int sign){
    if((x>>26&31)==5)x=(x&0xfc000000)|((x+sign*i)&0x3ffffff);
    if((x&0x9f000000)==0x90000000){
        unsigned f=(((x&0xffffe0)>>3)|((x>>29)&3))+sign*(i>>10);
        x=(x&0x9f00001f)|((f<<3)&0xffffe0)|(f<<29);
    }
    return x;
}
// One scene per process. Fields use high-order bits first.
static uint16_t prevV[NM][1<<17];
static size_t codec(Byte *data,size_t n,Byte *packed,size_t cap,size_t instructions,int encode){
    if(cap<4||n%4)return 0;
    Freq *state=calloc(1u<<HASH_BITS,sizeof *state);
    if(!state)return 0;
    // Log counts and sigmoid use integer arithmetic on both sides.
    for(unsigned i=0;i<256;i++){
        unsigned x=i*7+1,k=31-__builtin_clz(x);
        logn[i]=64*k+((x<<6)>>k)-64;
    }
    for(unsigned i=0,e=1<<18;i<=1536;i++){
        unsigned v=(1u<<30)/(262144u+e);
        sigmoid[1536-i]=v?v:1;
        sigmoid[1536+i]=4096-(v?v:1);
        e+=(e*356ull+32768)>>16;
    }
    const unsigned mul=0x9e3779b9;
    unsigned low=0,high=~0u,code=0,count=0;
    if(!encode)for(int i=0;i<4;i++)code=code*256+packed[count++];
    unsigned hist=0,prior=0,prev=0;
    for(unsigned i=0;i<n/4;i++){
        int pos=32;
        uint32_t word=0,raw=0;
        if(encode){memcpy(&raw,data+4*i,4);raw=normalize(raw,i,1);}
        for(unsigned z=0;pos;z++){
            // Switch to byte contexts at the first constant after the code.
            static const uint8_t fields[]={11,5,6,5,5};
            int bits=i>=instructions/4?8:fields[z],off=pos-bits;
            unsigned c=1,op=(z?word:hist)>>24;
            unsigned t=((uint64_t)hist<<32|word)>>pos,a=t&255,b=t>>8&255,d=t>>16&255;
            unsigned e=hist>>off&255,f=prior>>off&255,r=hist&31,s=t&31,g=word>>21,Z=z*65536;
            // Twenty frequency predictors, thirteen direct guesses and four
            // previously seen fields. c is the current prefix with a leading 1.
            unsigned ctx[NS]={
                Z,a,t&65535,t&16777215,Z+e,Z+b,Z+e+256*f,Z+a+256*e,
                Z+(hist>>24)+256*op,Z+op,Z+op*32+r,Z+op*32+s,Z+(t&1023),Z+g,
                Z+((t>>5)&31)*256+op,Z+g+2048*(e&31),Z+(t>>16),Z+e+256*d,
                Z+(hist>>21)+2048*r,Z+op*1024+(t&1023)
            };
            unsigned pred[NX-NS]={
                hist,word>>16,word>>5,hist>>off,hist>>16,hist>>5,prior,prior>>off,
                prev>>off,hist+1,hist-1,(hist>>off)+1,(hist>>off)-1
            };
            int64_t *u0=weights[2592+z*256+(op&240)+(hist>>28)];
            int64_t *u1=weights[3900+z*256+b];
            unsigned keys[]={t&32767,word,(hist>>24)*65536+(op<<8)+a,t&4095};
            unsigned key[NM];
            for(int j=0;j<NM;j++){
                key[j]=(keys[j]*mul+Z*0x9655u)>>15;
                pred[NX-NS-NM+j]=prevV[j][key[j]];
            }
            for(int j=0;j<NS;j++)ctx[j]=ctx[j]*mul+j*34243253u;
            for(int l=bits-1;l>=0;l--){
                int64_t sum=0;
                int in[NX];
                int64_t *w=weights[z*256+a],*v=weights[1280+off+l],*q=weights[1312+z*256+op];
                Freq *ps[NS];
                for(int j=0;j<NS;j++){
                    unsigned hash=(ctx[j]+c)*mul;
                    Freq *u=ps[j]=&state[hash>>(32-HASH_BITS)];
                    uint8_t tag=hash>>3;
                    if(u->tag!=tag)*u=(Freq){.tag=tag};
                    in[j]=logn[u->n[1]]-logn[u->n[0]];
                }
                for(int j=0;j<NX-NS;j++){
                    unsigned p=pred[j]>>l&((2u<<(bits-1-l))-1);
                    in[j+NS]=((p|(1u<<(bits-l)))>>1)==c?(p&1?160:-160):0;
                }
                for(int j=0;j<NX;j++)sum+=(int64_t)(w[j]+v[j]+q[j]+u0[j]+u1[j])*in[j];
                int64_t idx=(sum>>15)+1536;
                unsigned pr=sigmoid[idx<0?0:idx>3072?3072:idx];
                // Arithmetic coding. Shift out only bytes shared by both bounds.
                unsigned mid=low+(((uint64_t)(high-low)*pr)>>12);
                unsigned bit=encode?(raw>>(off+l))&1:code<=mid;
                if(bit)high=mid;else low=mid+1;
                while((high^low)<(1u<<24)){
                    if(count>=cap){free(state);return 0;}
                    if(encode)packed[count++]=low>>24;else code=code*256+packed[count++];
                    low<<=8;high=high*256+255;
                }
                c=c*2+bit;
                int err=4096*(int)bit-(int)pr;
                for(int j=0;j<NX;j++){
                    int step=(err*in[j]+2048)>>12;
                    w[j]+=step;v[j]+=step;q[j]+=step;u0[j]+=step;u1[j]+=step;
                }
                for(int j=0;j<NS;j++){
                    Freq *u=ps[j];
                    if(u->n[bit]<255)u->n[bit]++;
                    if(u->n[1-bit]>4)u->n[1-bit]=2+(u->n[1-bit]>>1);
                }
            }
            for(int j=0;j<NM;j++)prevV[j][key[j]]=c;
            word|=(c^(1u<<bits))<<off;pos=off;
        }
        if(!encode){raw=normalize(word,i,-1);memcpy(data+4*i,&raw,4);}
        prev=prior;prior=hist;hist=word;
    }
    free(state);
    if(encode&&count+4>cap)return 0;
    if(encode)for(int i=0;i<4;i++)packed[count++]=low>>24,low<<=8;
    return count;
}
