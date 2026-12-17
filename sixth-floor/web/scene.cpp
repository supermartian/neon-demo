// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
#include "../src/Show.hpp"
#include "../src/Mesh.hpp"

static_assert(sizeof(Frame)==26*16 && sizeof(Vertex)==48 && sizeof(Instance)==80);
// A compact view table avoids serializing the generated geometry every frame.
// All addresses are offsets into the exported linear memory, counts are elements.
static uint32_t table[48];
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
EXPORT(init) uintptr_t init() {
    static Geometry g;
    table[0]=uintptr_t(Music::tracks.data());
    table[1]=uintptr_t(Puppet::tabbySkin);
    table[2]=uintptr_t(&frame);
    table[3]=uintptr_t(g.v.data());
    table[4]=g.v.size();
    table[5]=uintptr_t(g.i.data());
    table[6]=g.i.size();
    for(int j=0;j<RawMesh;j++) {
        table[7+2*j]=g.first[j];
        table[8+2*j]=g.count[j];
    }
    return uintptr_t(table);
}
EXPORT(draw) void draw(int sample, float distance, int probe) {
    Frame prior={};
    if(sample>=ScoreMotion::cuts[28] && sample<ScoreMotion::cuts[34]) {
        beginScene(std::max(ScoreMotion::cuts[28],sample-800));
        Stork::flight=1;
        Stork::hinge=.009f;
        if(timeSec<120.f) Stork::fly(timeSec,true);
        else Block::runway(timeSec,true);
        prior=frame;
        prior.fwd.w=timeSec;
    }
    compose(sample);
    frame.eye.xyz+=frame.fwd.xyz*distance;
    if(probe) frame.hor.w=1;
    frame.lastEye=prior.eye;
    frame.lastRight=prior.right;
    frame.lastUp=prior.up;
    frame.lastForward=prior.fwd;
    table[15]=timeSec>=144.64f ? 2 : int(timeSec>=110.625f && timeSec<116.25f);
    for(int j=0;j<MeshCount;j++)
        table[16+3*j]=j==RawMesh ? tris.size() : batches[j].size();
    if(table[15]==1) Stork::reflection(timeSec);
    for(int j=0;j<MeshCount;j++) {
        table[17+3*j]=j==RawMesh ? uintptr_t(tris.data()) : uintptr_t(batches[j].data());
        table[18+3*j]=j==RawMesh ? tris.size() : batches[j].size();
    }
    table[31]=uintptr_t(skin.data());
    table[32]=skin.size();
}
