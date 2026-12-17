#pragma once
namespace tricks {
struct Span {void* data;uint64_t count;};
using Draw=void(*)(void*,Span*,Span*);
Draw drawWing{};
void Head(const Joint* joints,Move m){
    V3 p{0,-.055f,.13f};
    for(int j=kHead;j>=0;j=kParents[j]){
        p=Rotate(Q(joints[j]),p);
        p.x+=joints[j].p[0];p.y+=joints[j].p[1];p.z+=joints[j].p[2];
    }
    if(m.active){
        p.y-=mountHeight;p=Rotate(m.Rotation(),p);p.y+=mountHeight;
    }
    AcquireSRWLockExclusive(&lock);
    mouth={p,GetTickCount64()};
    ReleaseSRWLockExclusive(&lock);
}
// Native mount = player origin + world up * height. The pose trick pivots
// at the same height along the banked body's local up. Apply the exact
// same rigid motion to the wing origin as to the player's hands. The
// wing model faces backwards relative to the rig (a half-turn about Y).
void TurnWing(guide::Transform& at,Move m){
    Quat wing;memcpy(&wing,at.rotation,16);
    const auto spin=Conj(m.Rotation());
    V3 pivot=Rotate(wing,{0,mountHeight,0});
    V3 arm{-pivot.x,mountHeight-pivot.y,-pivot.z};
    V3 turned=Rotate(wing,Rotate(spin,Rotate(Conj(wing),arm)));
    at.xyz[0]+=int64_t((turned.x-arm.x)*units);
    at.xyz[1]+=int64_t((turned.y-arm.y)*units);
    at.xyz[2]+=int64_t((turned.z-arm.z)*units);
    auto orientation=Mul(wing,spin);
    memcpy(at.rotation,&orientation,16);
}
// Sample the regular native transform pass at the wing mount as well as
// during tricks. A missing match is diagnostic only, never force redeploy.
std::atomic<ULONGLONG> mountSeen{};
void CheckMount(ULONGLONG now){
    static ULONGLONG since=0,previous=0;
    static int status=0;
    auto glide=lastGlide.load();
    if(!glide || now-glide>150 || now-previous>500){since=now;status=0;}
    previous=now;
    if(!glide || now-glide>150 || now-since<1200)return;
    auto seen=mountSeen.load();
    int next=seen && (seen>=now || now-seen<1000)?1:2;
    if(next!=status){
        auto age=[now](ULONGLONG stamp)->int{
            return !stamp || stamp>now || now-stamp>30000 ? -1 : int(now-stamp);
        };
        Log("Glider mount transform %s (ms since mount=%d, shared deploy=%d, game hide=%d, balance hide=%d, skipped roll=%d)",
            next==1?"present":"not observed",age(seen),age(deployAt),age(nativeHideAt),age(balanceHideAt),age(rollSkippedAt));
        status=next;
    }
}
void Wing(void* scene,Span* ids,Span* input){
    greeneye::Lease lease;
    if(lease && ids && ids->count==1 && ids->data && input && input->count==1 && input->data && (options.load()&1)){
        auto m=Current();
        auto stamp=lastGlide.load();
        auto now=GetTickCount64();
        if(m.active || (stamp && now-stamp<150 && now-mountSeen.load()>200)){
            alignas(16) auto at=*static_cast<guide::Transform*>(input->data);
            AcquireSRWLockShared(&trackLock);auto t=glider;ReleaseSRWLockShared(&trackLock);
            double x=at.xyz[0]/units-t.x,y=at.xyz[1]/units-t.y-mountHeight,z=at.xyz[2]/units-t.z;
            double speed2=t.vx*t.vx+t.vy*t.vy+t.vz*t.vz;
            double dt=std::clamp((x*t.vx+y*t.vy+z*t.vz)/(speed2+.1),-.085,.085);
            // An interpolated tight turn can cross the velocity line between
            // ticks. Keep the matched prop throughout the maneuver.
            auto handle=readAt<unsigned>(ids->data,0);
            bool matched=handle && handle==wingHandle && x*x+y*y+z*z<144;
            if(matched || std::hypot(x-dt*t.vx,y-dt*t.vy,z-dt*t.vz)<.85){
                mountSeen.store(now);
                if(!m.active)return drawWing(scene,ids,input);
                wingHandle=handle;
                TurnWing(at,m);
                Span changed{&at,1};
                return drawWing(scene,ids,&changed);
            }
        }
    }
    drawWing(scene,ids,input);
}
}
