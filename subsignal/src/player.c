// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#define _DARWIN_C_SOURCE
// Use the Objective-C runtime to present the finished CPU bitmap.
#include "format.h"
#include <arm_neon.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <ApplicationServices/ApplicationServices.h>
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/HostTime.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "compact/pipeline.h"

#define SEL_(m) sel_registerName(m)
#define CLS(n) ((id)objc_getClass(n))
#define CALL(T,...) ((T(*)(id,SEL,##__VA_ARGS__))objc_msgSend)
#define send(o,m) CALL(id)(o,SEL_(m))
#define sendv(o,m) CALL(void)(o,SEL_(m))
#define obj(o,m,v) CALL(void,id)(o,SEL_(m),v)
#define flag(o,m,v) CALL(void,BOOL)(o,SEL_(m),v)
extern id const NSDeviceRGBColorSpace;
static _Atomic double epoch;
static _Atomic int silent,paused;
static double frozen;
static unsigned displayed;
static _Atomic unsigned delivered;

static double now(void){
    return AudioConvertHostTimeToNanos(AudioGetCurrentHostTime())*1e-9;
}
static double position(void){
    return paused?frozen:fmod(now()-epoch,DURATION);
}
static OSStatus synth(void *ctx,AudioUnitRenderActionFlags *flags,const AudioTimeStamp *ts,
                      UInt32 bus, UInt32 frames,AudioBufferList *data){
    (void)ctx;(void)flags;(void)bus;
    atomic_fetch_add_explicit(&delivered,frames,memory_order_relaxed);
    float *out=data->mBuffers[0].mData;
    if(paused||silent)memset(out,0,frames*8);
    else{
        double clock=(ts->mFlags&kAudioTimeStampHostTimeValid)?
             AudioConvertHostTimeToNanos(ts->mHostTime)*1e-9:now();
        double t=fmod(clock-epoch,DURATION);
        int start=(int)llround(t*RATE);
        if(start<0)start+=DURATION*RATE;
        music(out,start,frames);
    }
    return noErr;
}
static AudioUnit start_sound(void){
    AudioComponentDescription desc={kAudioUnitType_Output,kAudioUnitSubType_DefaultOutput,
                                     kAudioUnitManufacturer_Apple,0,0};
    AudioComponent component=AudioComponentFindNext(NULL,&desc);
    AudioUnit unit=NULL;
    if(!component||AudioComponentInstanceNew(component,&unit))return NULL;
    AudioStreamBasicDescription fmt={.mSampleRate=RATE,.mFormatID=kAudioFormatLinearPCM,
        .mFormatFlags=kAudioFormatFlagsNativeFloatPacked,.mBytesPerPacket=8,
        .mFramesPerPacket=1,.mBytesPerFrame=8,.mChannelsPerFrame=2,.mBitsPerChannel=32};
    AURenderCallbackStruct cb={synth,NULL};
    if(AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Input,0,&fmt,sizeof fmt)
        ||AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof cb)
        ||AudioUnitInitialize(unit)||AudioOutputUnitStart(unit)){
        AudioComponentInstanceDispose(unit);
        return NULL;
    }
    return unit;
}

static void paint(id view,SEL cmd,CGRect dirty){
    (void)cmd;(void)dirty;
    // Convert BGRA to RGBA in the idle staging buffer for AppKit.
    // Keep pix unchanged for pause, repaint and raw export.
    unsigned char *plane=(void*)stage;
    for(int i=0;i<H*W*4;i+=64){
        uint8x16x4_t q=vld4q_u8((const uint8_t*)pix+i);
        uint8x16_t b=q.val[0];q.val[0]=q.val[2];q.val[2]=b;
        vst4q_u8(plane+i,q);
    }
    id bitmap=CALL(id,unsigned char **,long,long,long,long,BOOL,BOOL,id,long,long)(
        send(CLS("NSBitmapImageRep"),"alloc"),
        SEL_("initWithBitmapDataPlanes:pixelsWide:pixelsHigh:bitsPerSample:samplesPerPixel:hasAlpha:isPlanar:colorSpaceName:bytesPerRow:bitsPerPixel:"),
        &plane,W,H,8,4,YES,NO,NSDeviceRGBColorSpace,W*4,32);
    CGRect bounds=CALL(CGRect)(view,SEL_("bounds"));
    displayed|=CALL(BOOL,CGRect)(bitmap,SEL_("drawInRect:"),bounds);
    sendv(bitmap,"release");
}

static int window(int quiet,double start,double limit){
    id pool=send(CLS("NSAutoreleasePool"),"new");
    id app=send(CLS("NSApplication"),"sharedApplication");
    CALL(BOOL,long)(app,SEL_("setActivationPolicy:"),0);
    sendv(app,"finishLaunching");
    Class screen=objc_allocateClassPair((Class)CLS("NSView"),"SubsignalScreen",0);
    class_addMethod(screen,SEL_("drawRect:"),(IMP)paint,"v@:{CGRect={CGPoint=dd}{CGSize=dd}}");
    objc_registerClassPair(screen);
    id monitor=send(CLS("NSScreen"),"mainScreen");
    CGRect area=CALL(CGRect)(monitor,SEL_("visibleFrame"));
    double ratio=fmin(1,fmin(area.size.width/W,(area.size.height-42)/H));
    CGRect size=CGRectMake(0,0,W*ratio,H*ratio);
    id win=CALL(id,CGRect,unsigned long,unsigned long,BOOL)(send(CLS("NSWindow"),"alloc"),
            SEL_("initWithContentRect:styleMask:backing:defer:"),size,15,2,NO);
    id view=CALL(id,CGRect)(send((id)screen,"alloc"),SEL_("initWithFrame:"),size);
    obj(win,"setTitle:",(id)CFSTR("Subsignal"));
    flag(win,"setReleasedWhenClosed:",NO);
    flag(view,"setWantsLayer:",NO);
    obj(win,"setContentView:",view);
    sendv(win,"center");
    render(start);
    obj(win,"makeKeyAndOrderFront:",nil);
    flag(app,"activateIgnoringOtherApps:",YES);
    paused=1;
    silent=quiet;
    AudioUnit unit=start_sound();
    if(!unit)fprintf(stderr,"Audio unavailable.\n");
    int quit=0,dirty=1,slow=0,frames=0;
    double begin=now(),next=begin,prev=begin;
    epoch=begin-start;paused=0;
    while(!quit){
        id inner=send(CLS("NSAutoreleasePool"),"new");
        for(;;){
            id event=CALL(id,unsigned long,id,id,BOOL)(app,SEL_("nextEventMatchingMask:untilDate:inMode:dequeue:"),
                      ~0UL,nil,(id)kCFRunLoopDefaultMode,YES);
            if(!event)break;
            if(CALL(unsigned long)(event,SEL_("type"))==10){
                int key=CALL(unsigned short)(event,SEL_("keyCode"));
                double p=position();
                if(key==53||key==12){quit=1;break;}
                if(key==49){
                    if(paused){epoch=now()-frozen;paused=0;}
                    else{frozen=p;paused=1;}
                    dirty=1;continue;
                }
                if(key==46){silent=!silent;continue;}
                if(key==3){obj(win,"toggleFullScreen:",nil);continue;}
                if(key==123||key==124||key==15){
                    frozen=key==15?0:fmod(p+DURATION+(key==123?-4:4),DURATION);
                    epoch=now()-frozen;dirty=1;continue;
                }
            }
            obj(app,"sendEvent:",event);
        }
        int minimized=CALL(BOOL)(win,SEL_("isMiniaturized"));
        if(!minimized&&!CALL(BOOL)(win,SEL_("isVisible")))quit=1;
        int draw=!quit&&!minimized&&(!paused||dirty);
        next=fmax(next+(minimized||paused?.033:1./60),now());
        if(draw)render(paused?frozen:next-epoch);
        double wait=next-now();
        if(wait>.0001)nanosleep(&(struct timespec){0,(long)(wait*1e9)},NULL);
        if(draw){
            sendv(view,"display");
            double stamp=now();
            if(frames++&&stamp-prev>.020)slow++;
            prev=stamp;
            dirty=0;
        }
        sendv(app,"updateWindows");
        sendv(inner,"drain");
        if(limit>0&&now()>=begin+limit)break;
    }
    if(unit){AudioOutputUnitStop(unit);AudioUnitUninitialize(unit);AudioComponentInstanceDispose(unit);}
    if(limit>0)fprintf(stderr,"%d frames in %.2fs, %d intervals >20ms, %u audio frames\n",frames,now()-begin,slow,delivered);
    sendv(win,"close");
    sendv(view,"release");
    sendv(win,"release");
    sendv(pool,"drain");
    return displayed?0:1;
}

static int output(double t){
    render(t);
    return fwrite(pix,sizeof pix,1,stdout)!=1;
}
int main(int argc,char **argv){
    if(pipeline())return 1;
    if(argc==2&&!strcmp(argv[1],"--pcm")){
        music_init();
        return fwrite(song,sizeof song,1,stdout)!=1;
    }
    init();
    if(argc==3&&!strcmp(argv[1],"--raw")){
        double num=atof(argv[2]);if(!(num>=1&&num<=240))return 2;
        int fps=num;
        for(int i=0;i<DURATION*fps;i++)if(output(i/(double)fps))return 1;
        return 0;
    }
    if(argc==3&&!strcmp(argv[1],"--frame"))return output(atof(argv[2]));
    double start=0,limit=0;
    int mute=0;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--mute"))mute=1;
        else if(!strcmp(argv[i],"--start")&&i+1<argc)start=fmod(atof(argv[++i]),DURATION);
        else if(!strcmp(argv[i],"--seconds")&&i+1<argc)limit=atof(argv[++i]);
        else if(strncmp(argv[i],"-psn_",5))return 2;
    }
    return window(mute,start,limit);
}
