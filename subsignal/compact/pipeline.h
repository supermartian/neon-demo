// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Only the built-in, SHA-256 checked scene may enter the JIT callback.
// Scene buffers are ordinary writable memory. No runtime file or process I/O.
#include "format.h"
#include "codec.h"
#include "scene.h"
#include <CommonCrypto/CommonDigest.h>
#include <sys/mman.h>
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#include <strings.h>

extern Image pix,stage;
extern float depth3[H][W],song[DURATION*RATE][2];
void parallel(size_t n,void *data,void (*fn)(void *,size_t));

static int decode(Byte *p){
    static Byte archive[STREAM_SIZE];
    CFDataRef tail=CFBundleGetValueForInfoDictionaryKey(CFBundleGetMainBundle(),CFSTR("Shader"));
    size_t offset=sizeof first+sizeof rest;
    if(!tail||CFGetTypeID(tail)!=CFDataGetTypeID()||(size_t)CFDataGetLength(tail)!=STREAM_SIZE-offset)return 0;
    memcpy(archive,first,sizeof first);
    memcpy(archive+sizeof first,rest,sizeof rest);
    memcpy(archive+offset,CFDataGetBytePtr(tail),STREAM_SIZE-offset);
    if(codec(p,KERNEL_BYTES,archive,STREAM_SIZE,INSTRUCTIONS,0)!=STREAM_SIZE)return 0;
    Byte sum[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(p,KERNEL_BYTES,sum);
    return !memcmp(sum,digest,sizeof sum);
}

static Byte *kernel;
static _Alignas(128) Byte pool[ARENA];
extern void __chkstk_darwin(void);
// Fixed inputs match compact/shader.S. The last two support compiler stack checks.
static int build_scene(void *ignored){
    (void)ignored;
    Byte *p=kernel;
    if(!decode(p+START))return 1;
    uintptr_t input[]={(uintptr_t)pix,(uintptr_t)stage,(uintptr_t)depth3,(uintptr_t)song,
        ((uintptr_t)arc4random()<<32)|arc4random(),
        (uintptr_t)sinf,(uintptr_t)cosf,(uintptr_t)__sincosf_stret,(uintptr_t)asinf,(uintptr_t)atan2f,
        (uintptr_t)atanf,(uintptr_t)expf,(uintptr_t)exp2f,(uintptr_t)logf,(uintptr_t)fmod,
        (uintptr_t)bzero,(uintptr_t)memcpy,(uintptr_t)parallel,(uintptr_t)abort,(uintptr_t)__chkstk_darwin};
    _Static_assert(sizeof input==END-INPUTS,"shader ABI");
    memcpy(p+INPUTS,input,sizeof input);
    // Sizes in the validated scene are replaced once by aligned scratch pointers.
    Byte *next=pool;
    for(size_t i=BUFFERS;i<INPUTS;i+=sizeof(void *)){
        size_t size;memcpy(&size,p+i,8);
        memcpy(p+i,&next,8);
        next+=(size+127)&~127ul;
    }
    return next!=pool+ARENA;
}
PTHREAD_JIT_WRITE_ALLOW_CALLBACKS_NP(build_scene);
static int pipeline(void){
    // Apple silicon enables writes only inside the registered callback.
    kernel=mmap(NULL,END,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANON|MAP_JIT,-1,0);
    if(kernel==MAP_FAILED||pthread_jit_write_with_callback_np(build_scene,NULL))return 1;
    sys_icache_invalidate(kernel,END);
    return 0;
}
void init(void){((void (*)(void))(kernel+PASSES))();}
void render(double t){((void (*)(double))(kernel+PASSES+4))(t);}
void music_init(void){((void (*)(void))(kernel+PASSES+8))();}
void music(float *p,int a,int n){((void (*)(float*,int,int))(kernel+PASSES+12))(p,a,n);}
