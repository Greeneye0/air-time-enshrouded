#pragma once
namespace guide {
// The game's cursor is an owned, moving FX instance. Only the client FX
// update thread touches the controller. Never borrow the equipped tool's handle.
struct Transform {int64_t xyz[3];float rotation[4],scale[3];};
static_assert(sizeof(Transform)==56);
using UpdateFx=uintptr_t(*)(void*,int64_t,unsigned);
using PlayFx=uint32_t(*)(void*,int64_t,const void*,const Transform*,const void*);
using MoveFx=void(*)(void*,uint32_t,const Transform*);
using StopFx=void(*)(void*,uint32_t*,int64_t,const void*);
using FindFx=uint8_t*(*)(uint8_t*,uint32_t);
UpdateFx updateFx;
PlayFx playFx;
MoveFx moveFx;
StopFx stopFx;
FindFx findFx;
constexpr uint32_t miningId[]={0xdb26dad9,0x44d727b5,0x367b18b2,0x32d95a5a};
struct Cursor {void* owner;uint32_t handle;};
Cursor fallback{},*cursor=&fallback;
Transform Location(Mark m){
    auto p=m.p;
    auto n=m.normal;
    float w=std::sqrt((1+n.y)*.5f);

    return {{int64_t(p.x*units),int64_t(p.y*units),int64_t(p.z*units)},
            {n.z/(2*w),0,-n.x/(2*w),w},{1,1,1}};
}
// Native mining effect defaults, with only radius changed. The cursor
// projects in world metres independently of the transform scale.
struct MiningParams {
    uint32_t tint=0xfff5a587,mode=0;
    float opacity=1,radius=8,falloff=1;
    uint32_t rest[11]{};
    uint32_t present=1,pad=0;
};
static_assert(sizeof(MiningParams)==72 && offsetof(MiningParams,radius)==12 &&
              offsetof(MiningParams,present)==64);
void Show(void* sys,int64_t time,Mark m){
    auto& fx=*cursor;
    auto entry=[&]()->uint8_t*{
        auto e=fx.handle && fx.owner==sys?findFx(static_cast<uint8_t*>(sys)+0x98,fx.handle):nullptr;
        return e && *e==1 && !memcmp(e+0x160,miningId,16)?e:nullptr;
    };
    if(!entry())fx={sys,0};
    if(!m.stamp){
        if(fx.handle){
            alignas(16) uint8_t fade[16]{};
            stopFx(sys,&fx.handle,time,fade);
            fx.handle=0;
        }
        return;
    }
    alignas(16) auto at=Location(m);
    if(!fx.handle){
        alignas(16) MiningParams params{};
        fx.handle=playFx(sys,time,miningId,&at,&params);
    }else moveFx(sys,fx.handle,&at);
    auto e=entry();
    if(!e || !readAt<uint32_t>(e,0x170))return;
    AcquireSRWLockExclusive(&mutex);
    if(!pinned && !locked && activeUntil)shown=m;
    ReleaseSRWLockExclusive(&mutex);
}
#include "spray.h"
// Called under mutex. Hiding the FX must not disable pinning.
Mark CircleTarget(Mark m,bool visible){
    if(!visible){
        if(!pinned && !locked)shown=m;
        return {};
    }
    if(!m.stamp)shown={};
    return m;
}
uintptr_t CursorUpdate(void* sys,int64_t time,unsigned mask){
    greeneye::Lease lease;
    auto value=updateFx(sys,time,mask);
    if(!lease || !sys)return value;
    auto now=CameraMillis();
    AcquireSRWLockExclusive(&mutex);
    Mark m{};
    if(now<=activeUntil && now<=wingUntil && !g_off){
        if(pinned || locked)m=goal;
        else if(preview.stamp && now>=preview.stamp && now-preview.stamp<=90)m=preview;
    }
    m=CircleTarget(m,landingCircle.load());
    ReleaseSRWLockExclusive(&mutex);
    SprayFrame(sys,time);
    if(m.stamp || cursor->handle)Show(sys,time,m);
    return value;
}
}
