// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Offline compiler. Only the four renderer sections enter the app.
#include "codec.h"
#include <stdio.h>
#include <CommonCrypto/CommonDigest.h>
#include <assert.h>

static Byte scene[256*1024],stream[sizeof scene];
static void emit(const char *name,const char *segment,const Byte *p,size_t n){
    printf("static const Byte %s[] __attribute__((section(\"%s,__subsignal\")))={\n",name,segment);
    for(size_t i=0;i<n;i++)printf("%u,%s",p[i],i%32==31?"\n":"");
    puts("};");
}
int main(void){
    unsigned text=0,lo=0,end=0,entry=0,work=0,inputs=0,n=0;
    char line[512],tag[64];
    FILE *m=fopen("shader.map","r");
    assert(m);
    while(fgets(line,sizeof line,m)){
        unsigned a,b;
        if(sscanf(line,"%x %x __TEXT %63s",&a,&b,tag)==3){
            if(!strcmp(tag,"__text"))lo=a,text=b;
            if(!strcmp(tag,"__buffers"))work=a;
            if(!strcmp(tag,"__inputs"))inputs=a;
            end=a+b;
        }
        if(strstr(line,"] _passes\n"))sscanf(line,"%x",&entry);
    }
    fclose(m);
    assert(lo && lo<=entry && entry+16<=lo+text && lo+text<=work);
    assert(work<inputs && inputs<end && end<=sizeof scene && !((inputs|work)%8));
    FILE *f=fopen("renderer.bin","rb");
    n=inputs-lo;
    if(!f||fseek(f,lo,SEEK_SET)||fread(scene,1,n,f)!=n)return 1;
    fclose(f);
    size_t total=0;
    for(unsigned i=work-lo;i<n;i+=8){
        size_t size;memcpy(&size,scene+i,8);
        assert(size&&size<(1<<28));
        total+=(size+127)&~127ul;
    }
    printf("#define START %u\n#define END %u\n#define PASSES %u\n#define BUFFERS %u\n#define INPUTS %u\n#define ARENA %zu\n",lo,end,entry,work,inputs,total);
    Byte hash[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(scene,n,hash);
    size_t len=codec(scene,n,stream,sizeof stream,text,1);
    printf("#define INSTRUCTIONS %u\n",text);
    // Fill the space left before the next page boundary in each segment.
    enum { CODE=5940, DATA=32160, SPLIT=CODE+DATA };
    if(len<=SPLIT)return 1;
    fprintf(stderr,"Shader %u -> %zu bytes (%zu in Info.plist), scratch %zu\n",n,len,len-SPLIT,total);
    printf("#define KERNEL_BYTES %u\n#define STREAM_SIZE %zu\n",n,len);
    emit("digest","__TEXT",hash,sizeof hash);
    emit("first","__TEXT",stream,CODE);
    emit("rest","__DATA_CONST",stream+CODE,DATA);
    f=fopen("tail.bin","wb");
    if(!f||!fwrite(stream+SPLIT,len-SPLIT,1,f)||fclose(f))return 1;
    return ferror(stdout);
}
