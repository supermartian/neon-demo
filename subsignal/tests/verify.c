// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "format.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void read_block(void *data,size_t bytes){
    if(fread(data,1,bytes,stdin)!=bytes){
        fputs("Incomplete output from the app.\n",stderr);
        exit(1);
    }
}

static void check_sound(void){
    float block[256][2];
    double energy[2]={0};
    for(int j=0;j<DURATION*RATE;j+=256){
        read_block(block,sizeof block);
        for(int i=0;i<256;i++)for(int c=0;c<2;c++){
            float v=block[i][c];
            if(!(v>=-1&&v<=1)){
                fprintf(stderr,"Invalid audio sample at %d, channel %d.\n",j+i,c);
                exit(1);
            }
            energy[c]+=v*v;
        }
    }
    if(energy[0]<50||energy[1]<50){
        fputs("Missing stereo signal.\n",stderr);
        exit(1);
    }
    printf("Checked %d stereo samples per channel.\n",DURATION*RATE);
}

int main(void){
    check_sound();
    // Upper bounds for mean green-channel changes at 60 Hz.
    static const struct {int start,end,limit;} joins[]={
        {1793,1829,33}, {1987,1996,11}, {2040,2041,8},  // pull and dive
        {2412,2422,30}, {2480,2495,23},                 // vines and lunge
        {2714,2722,21}, {3026,3034,21}, {3284,3292,21}, // banks
        {3297,3303,18}, {4392,4402,7}, {4740,4741,8},   // clouds and return
        {5760,5760,5}
    };
    static Image first,frames[2];
    float prev=0;
    for(int i=0;i<=DURATION*60;i++){
        Image *frame=&frames[i&1],*last=&frames[1-(i&1)];
        read_block(frame,sizeof *frame);
        if(!i)memcpy(first,frame,sizeof first);
        int delta=0,low=255,high=0;
        for(int y=0;y<H;y+=4)for(int x=0;x<W;x+=4){
            int a=((*last)[y][x]>>8)&255,b=((*frame)[y][x]>>8)&255;
            delta+=abs(a-b);
            if(b<low)low=b;
            if(b>high)high=b;
        }
        if(low==high||!delta){
            fprintf(stderr,"Blank or repeated frame %d.\n",i);
            return 1;
        }
        float mean=delta*16.f/(W*H);
        for(size_t j=0;j<sizeof joins/sizeof *joins;j++){
            if(i<joins[j].start||i>joins[j].end)continue;
            if(mean>joins[j].limit||(i>joins[j].start&&fabsf(mean-prev)>=4)){
                fprintf(stderr,"Discontinuity at frame %d (%.2f to %.2f).\n",i,prev,mean);
                return 1;
            }
        }
        prev=mean;
    }
    if(memcmp(first,frames[0],sizeof first)||getchar()!=EOF||ferror(stdin)){
        fputs("Loop endpoints or stream length differ.\n",stderr);
        return 1;
    }
    printf("Checked %d frames, scene transitions and exact loop closure.\n",DURATION*60);
    return 0;
}
