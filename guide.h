#pragma once
namespace guide {
using Ray=void*(*)(void*,void*,const float*,const float*,const uint8_t*);
std::atomic<Ray> ray{};
struct Point {float x,y,z;};
struct View {Point eye,axis;ULONGLONG stamp;};
struct Mark {Point p;float range,slope;ULONGLONG stamp;Point normal{0,1,0};};
SRWLOCK mutex=SRWLOCK_INIT;
View view{};
Mark preview{},shown{},goal{};
ULONGLONG sampled[2]{};
std::atomic<ULONGLONG> activeUntil{},wingUntil{};
std::atomic<bool> locked{},pinned{};
bool button=false,boostWasDown=false;
std::atomic<bool> nativeReady{};
void ResetLocked(){
    locked=false;pinned=false;button=false;goal={};shown={};preview={};
}
void Cancel(){
    AcquireSRWLockExclusive(&mutex);
    ResetLocked();
    ReleaseSRWLockExclusive(&mutex);
}
void Camera(void* out,ULONGLONG now){
    auto q=static_cast<uint8_t*>(out)+24;
    float x=readAt<float>(q,0),y=readAt<float>(q,4),z=readAt<float>(q,8),w=readAt<float>(q,12);
    View v{{float(readAt<int64_t>(out,0)/units),float(readAt<int64_t>(out,8)/units),float(readAt<int64_t>(out,16)/units)},
           {2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)},now};
    AcquireSRWLockExclusive(&mutex);
    view=v;
    ReleaseSRWLockExclusive(&mutex);
}
Mark Cast(void* ctx,View v,Point player,ULONGLONG now){
    auto a=v.eye,d=v.axis;
    if(!ray || !ctx || !v.stamp || now-v.stamp>100 || !(d.y<-.045f) ||
       !(std::abs(std::hypot(d.x,d.y,d.z)-1)<.01f) ||
       !(std::hypot(a.x-player.x,a.y-player.y,a.z-player.z)<50))return {};
    auto world=readAt<void*>(ctx,0);
    if(!world)return {};
    auto storage=readAt<void*>(world,0x30);
    auto realm=readAt<uint8_t>(world,0xbb);
    auto terrain=storage?readAt<void*>(storage,0x478):nullptr;
    if(!terrain)return {};
    auto count=readAt<uint64_t>(terrain,0x1c00);
    auto realms=readAt<uint8_t*>(terrain,0x1bf8);
    if(!realms || count>256 || realm>=count || !readAt<void*>(realms+realm*0x3870,0))return {};
    alignas(16) float from[]={a.x,a.y,a.z,0.f},to[]={a.x+500*d.x,a.y+500*d.y,a.z+500*d.z,0.f};
    alignas(16) uint8_t hit[64]{};
    const uint8_t flags[]={realm,0,1,1};
    auto query=ray.load();if(!query)return {};
    query(hit,terrain,from,to,flags);
    if(!hit[0x12] || !hit[0x13])return {};
    auto p=readAt<Point>(hit,0);
    float drop=player.y-p.y,r=std::hypot(p.x-a.x,p.y-a.y,p.z-a.z);
    if(!(drop>=1.5f && r>1 && r<=501 &&
         std::hypot(p.x-a.x-r*d.x,p.y-a.y-r*d.y,p.z-a.z-r*d.z)<1))return {};
    // Sample two neighbouring points for the native cursor orientation.
    auto height=[&](float x,float z){
        alignas(16) float top[]={x,p.y+1,z,0},bottom[]={x,p.y-1,z,0};
        alignas(16) uint8_t ground[64]{};
        query(ground,terrain,top,bottom,flags);
        auto y=readAt<float>(ground,4);
        return ground[0x12] && ground[0x13] && std::abs(y-p.y)<1.f?y:p.y;
    };
    float x=p.y-height(p.x+.25f,p.z),z=p.y-height(p.x,p.z+.25f);
    float len=std::hypot(x,.25f,z);
    return {p,r,-d.y,now,{x/len,.25f/len,z/len}};
}
Mark Probe(void* ctx,View v,Point p,ULONGLONG now){
    __try{return Cast(ctx,v,p,now);}
    __except(EXCEPTION_EXECUTE_HANDLER){ray=nullptr;Log("Terrain preview disabled after query fault");return {};}
}
void Button(bool down,bool boost,ULONGLONG now){
    AcquireSRWLockExclusive(&mutex);
    if(down && !button){
        boostWasDown=boost;
        if(locked){locked=false;goal={};preview={};}
        else if(shown.stamp && now>=shown.stamp && now-shown.stamp<100){
            goal=shown;pinned=true;
        }
        shown={};
    }else if(!down && pinned){
        pinned=false;goal={};preview={};shown={};sampled[0]=sampled[1]=0;
    }
    button=down;
    ReleaseSRWLockExclusive(&mutex);
}
DWORD commitTime{};
bool Confirm(bool boost,ULONGLONG now){
    AcquireSRWLockExclusive(&mutex);
    bool commit=button && pinned && boost && !boostWasDown;
    if(commit){commitTime=GetTickCount();goal.stamp=now;locked=true;pinned=false;}
    boostWasDown=boost;
    ReleaseSRWLockExclusive(&mutex);
    return commit;
}
// Only supply the same two normalized axes as the player's stick. The
// game owns bank, angular limits, lift, velocity and collision response.
struct Wing {Point p;float hx,hz,pitch;};
Wing ReadWing(const void* pose){
    float x=readAt<float>(pose,24),y=readAt<float>(pose,28),z=readAt<float>(pose,32),w=readAt<float>(pose,36);
    return {{float(readAt<int64_t>(pose,0)/units),float(readAt<int64_t>(pose,8)/units),float(readAt<int64_t>(pose,16)/units)},
        2*(x*z+w*y),1-2*(x*x+y*y),std::asin(std::clamp(2*(w*x-y*z),-1.f,1.f))};
}
float Error(Wing b,Point t){
    float x=t.x-b.p.x,z=t.z-b.p.z;
    return std::atan2(x*b.hz-z*b.hx,x*b.hx+z*b.hz);
}
struct Stick {float turn,dive;};
// Calibrate from the equipped wing rather than assuming every glider
// turns 90 degrees per second. Rates here are radians per second.
std::atomic<float> yawRate{.96f},pitchRate{1.22f};
void Rates(float yaw,float pitch){
    if(yaw>=10 && yaw<=360)yawRate=yaw*.017453293f;
    if(pitch>=10 && pitch<=360)pitchRate=pitch*.017453293f;
}
struct Plan {Stick stick;bool finish,boost;};
Plan Course(Wing b,Point t,Point velocity,float yaw,float pitch,bool finish){
    float r=std::hypot(t.x-b.p.x,t.z-b.p.z),h=b.p.y-t.y;
    // The velocity vector trails the nose in a bank. Aim into the
    // turn early and bleed off this correction on final approach.
    float lag=(std::min)(.39f,r*.025f);
    float speed=std::hypot(velocity.x,velocity.z);
    if(speed>20)lag*=20/speed;
    Point lead{t.x-velocity.x*lag,t.y,t.z-velocity.z*lag};
    float turn=std::clamp(Error(b,lead)*3.6f/yaw,-1.f,1.f);
    // Estimate the distance flown while rolling into the dive. Once
    // committed keep pitching through the finish even if the nose passes
    // the mark and the bearing suddenly reverses.
    float run=std::clamp((14.55f-15.4f*b.pitch)*1.22f/pitch,1.5f,24.f);
    float error=std::abs(Error(b,t));
    if(finish || (r<run && error<.4f) || r<4.5f){
        turn=r<4 || error>1.4f?0.f:std::clamp(turn,-.28f,.28f);
        // Sprint multiplies forward travel too. Wait until nearly vertical
        // and use the remaining distance along the wing to time the boost.
        float along=((t.x-b.p.x)*b.hx+(t.z-b.p.z)*b.hz)/(std::max)(.12f,std::hypot(b.hx,b.hz));
        float threshold=along>1.5f?1.12f:1.22f;
        bool boost=r<5 && b.pitch>threshold && velocity.y<=-17.f;
        return {{turn,std::sqrt(1-turn*turn)},true,boost};
    }
    // Keep a reserve of altitude for the pull-over. At full bank let
    // the wing level first so it doesn't spend the turn descending.
    float slope=std::atan2(h-20.f,(std::max)(1.f,r-10.f));
    float aim=.087f+std::clamp(slope-.25f,0.f,.64f)*.70f*std::clamp(1-error*1.4f,0.f,1.f);
    if(r<run+3 && error<.4f)aim=(std::max)(aim,b.pitch);
    float dive=std::clamp((aim-b.pitch)*5.f,-1.f,1.f);
    float length=(std::max)(1.f,std::hypot(turn,dive));
    return {{turn/length,dive/length},false,false};
}
// A close side target can be inside the wing's turn radius. Fly past
// once to open a run-in instead of starting a dive across the mark.
bool NeedRunIn(float range,float error,float pitch,float yaw){
    float rollIn=(std::max)(0.f,14.55f-15.4f*pitch);
    float turn=18.f*std::abs(error)/yaw;
    return range<rollIn+turn+2 && (std::abs(error)>.48f || range<rollIn-2);
}
struct Recovery {
    int64_t sent=0,start=0;
    float top=0;
    bool need=false,climbing=false,leaving=false;
    int attempts=0;
    // Integral of the configured one-second lift curve plus the base
    // action. Stop early at the requested height on high power settings.
    float Rise(float seconds,float extra) const {
        float t=std::clamp(seconds,0.f,1.f);
        return 6.f*seconds+extra*64*t*t*(.5f-t/3.f);
    }
    bool Request(int64_t now){
        if(!need || attempts>=6 || (sent && now-sent<1100000000LL))return false;
        sent=now;start=0; ++attempts;need=false;return true;
    }
    bool Accept(int64_t now){
        if(!sent || now<sent || now-sent>350000000)return false;
        start=now;climbing=true;need=false;return true;
    }
    bool Update(Wing b,Point target,float yaw,float extra,int64_t now){
        float r=std::hypot(target.x-b.p.x,target.z-b.p.z);
        float angle=std::abs(Error(b,target));
        float room=18.f+(std::max)(0.f,r-14.f)*.245f+5.5f*angle/yaw;
        float margin=b.p.y-target.y-room;
        if(climbing){
            float age=float(now-start)*1e-9f;
            float next=Rise(age+.025f,extra)-Rise(age,extra);
            if(age>=1.8f || b.p.y+next>=top)climbing=false;
        }
        bool waiting=sent && !start && now-sent<350000000;
        need=!climbing && !waiting && margin<0 && attempts<6 && b.p.y<2470 &&
             (!sent || now-sent>=1100000000LL);
        if(need)top=(std::min)(2480.f,target.y+room+5);
        return climbing || waiting || need;
    }
};
struct Command {void* motion;Stick stick;ULONGLONG stamp;ULONGLONG commit=0;bool finish=false,boost=false;Recovery recovery{};};
Command orders[4]{};
bool Arriving(void*,double x,double y,double z){
    if(!locked)return false;
    bool inside=false;
    AcquireSRWLockShared(&mutex);
    for(auto& c:orders)if(locked && c.motion && c.commit==goal.stamp && c.finish && CameraMillis()<=c.stamp+200){
        inside=std::hypot(x-goal.p.x,z-goal.p.z)<=8 && std::abs(y-goal.p.y)<=8;
        break;
    }
    ReleaseSRWLockShared(&mutex);
    return inside;
}
// Called only for the motion row that supplied a local flight sample.
bool AutoAction(void* motion,int64_t now,bool depleted,bool manual,bool ready){
    if(!locked)return false;
    bool result=false;
    AcquireSRWLockExclusive(&mutex);
    for(auto& c:orders)if(locked && c.motion==motion && c.commit==goal.stamp){
        if(depleted)result=c.recovery.Accept(now);
        else if(!manual && ready)result=c.recovery.Request(now);
        break;
    }
    ReleaseSRWLockExclusive(&mutex);
    return result;
}
// Read the game's bound axes before applying guidance. Prediction and
// simulation can report the same press at different times.
struct ManualStick {
    void* motion{};
    ULONGLONG stamp{};
    int turn{},pitch{};
    static int Direction(float value,int prior){
        if(!std::isfinite(value) || std::abs(value)<.15f)return 0;
        if(std::abs(value)<.25f)return prior;
        return value>0?1:-1;
    }
    bool Sample(float x,float y){
        int a=Direction(x,turn),b=Direction(y,pitch);
        bool pressed=(a && a!=turn) || (b && b!=pitch);
        turn=a;pitch=b;
        return pressed;
    }
};
ManualStick sticks[4]{};
void ReleasePilot(void* motion,void* (&others)[std::size(orders)]);
// Called with mutex exclusive. Drop it before taking gestureLock in ReleasePilot.
void AbortLocked(void* motion){
    void* others[std::size(orders)]{};
    for(size_t i=0;i<std::size(orders);++i){
        if(orders[i].commit==goal.stamp)others[i]=orders[i].motion;
        orders[i]={};
    }
    ResetLocked();
    ReleaseSRWLockExclusive(&mutex);
    ReleasePilot(motion,others);
}
void Keyboard(DWORD time,LPARAM flags){
    if(!locked || (flags&(1LL<<30)))return; // Ignore key repeat.
    AcquireSRWLockExclusive(&mutex);
    // The boost key message may still be queued when polling commits the run.
    if(locked && LONG(time-commitTime)>0)AbortLocked(nullptr);
    else ReleaseSRWLockExclusive(&mutex);
}
bool Controls(void* motion,void* control,void* input){
    auto now=CameraMillis();
    if(!control || !input || now>activeUntil)return false;
    AcquireSRWLockExclusive(&mutex);
    auto sample=&sticks[0];
    for(auto& s:sticks){
        if(s.motion==motion){sample=&s;break;}
        if(s.stamp<sample->stamp)sample=&s;
    }
    if(sample->motion!=motion || now-sample->stamp>180)*sample={motion};
    sample->stamp=now;
    bool pressed=sample->Sample(readAt<float>(input,0x2c0),readAt<float>(input,0x2c4));
    if(locked && pressed){
        AbortLocked(motion);
        return true; // Keep both native axes intact and open the pitch gate.
    }
    bool applied=false;
    if(locked)for(auto& c:orders)if(c.motion==motion && c.commit==goal.stamp && now>=c.stamp && now-c.stamp<100){
        memcpy(static_cast<uint8_t*>(control)+0x18c,&c.stick.turn,4);
        memcpy(static_cast<uint8_t*>(control)+0x194,&c.stick.dive,4);
        applied=true;
        break;
    }
    ReleaseSRWLockExclusive(&mutex);
    return applied;
}
Wing latest{};
ULONGLONG wingStamp=0;
#include "approach.h"
// The action iterator owns a live terrain registry. The movement row's
// clock context does not. Never retain the registry between callbacks.
// Missing cells in one registry must not starve the other registry or
// tear down a valid native effect during a small camera movement.
bool Retain(Mark old,View v,ULONGLONG now){
    if(!old.stamp || now<old.stamp || now-old.stamp>85 || !v.stamp ||
       now<v.stamp || now-v.stamp>100 || v.axis.y>=-.045f)return false;
    float x=old.p.x-v.eye.x,y=old.p.y-v.eye.y,z=old.p.z-v.eye.z;
    float along=x*v.axis.x+y*v.axis.y+z*v.axis.z;
    float tolerance=std::clamp(along*.035f,1.f,4.f);
    return along>0 && std::hypot(x-along*v.axis.x,y-along*v.axis.y,z-along*v.axis.z)<tolerance;
}
void Preview(void* system,void* scene=nullptr){
    auto now=CameraMillis();
    if(!ray || !system || now>activeUntil)return;
    auto world=readAt<void*>(system,0);
    if(!world)return;
    unsigned source=readAt<uint8_t>(world,0xa1)!=0;
    AcquireSRWLockExclusive(&mutex);
    auto b=latest;
    auto v=view;
    bool probe=!locked && !pinned && now>=sampled[source]+16 && now>=wingStamp && now-wingStamp<100;
    if(probe)sampled[source]=now;
    ReleaseSRWLockExclusive(&mutex);
    if(locked || pinned){
        __try{CheckRoute(world,scene,b,now,source);}
        __except(EXCEPTION_EXECUTE_HANDLER){Cancel();ray=nullptr;Log("Approach cancelled after terrain query fault");}
        return;
    }
    if(!probe)return;
    auto result=Probe(system,v,b.p,now);
    AcquireSRWLockExclusive(&mutex);
    if(!locked && !pinned && sampled[source]==now && now>=preview.stamp){
        if(result.stamp)preview=result; // Recovery can climb or circle even for a mark directly below.
        else if(!Retain(preview,v,now))preview={};
    }
    ReleaseSRWLockExclusive(&mutex);
}
bool Tick(void* motion,const void* pose,Point velocity,bool& plunge,bool& climbing,int64_t tick,bool depleted=false){
    if(!ray)return false;
    auto now=CameraMillis();
    wingUntil=now+240;
    if(now>activeUntil)return false;
    auto b=ReadWing(pose);auto p=b.p;
    AcquireSRWLockExclusive(&mutex);
    latest=b;wingStamp=now;lastVelocity=velocity;lastInput={};
    bool fly=locked;
    if(fly){
        auto target=goal.p;
        if((now>=goal.stamp && now-goal.stamp>45000) || p.y<target.y-12 ||
           std::hypot(p.x-target.x,p.y-target.y,p.z-target.z)>550){
            locked=false;fly=false;
        }else{
            auto slot=&orders[0];
            for(auto& c:orders){
                if(c.motion==motion){slot=&c;break;}
                if(c.stamp<slot->stamp)slot=&c;
            }
            bool same=slot->motion==motion && slot->commit==goal.stamp;
            float yaw=yawRate.load()*TurnMultiplier(0,true,brakePercent.load());
            Recovery recovery=same?slot->recovery:Recovery{};
            float r=std::hypot(target.x-p.x,target.z-p.z);
            float error=Error(b,target);
            bool finish=same && slot->finish;
            if(!same && NeedRunIn(r,error,b.pitch,yaw) && p.y-target.y>22.f)
                recovery.leaving=true;
            auto opts=options.load();
            if(!finish && (opts&4) && !(UpdraftLimit(opts) && depleted)){
                float power=float((opts>>16)&511)*.1f;
                climbing=recovery.Update(b,target,yaw,power,tick);
                if(climbing && r<15.f && b.pitch<.65f)recovery.leaving=true;
            }
            if(r>(std::max)(24.f,31.f/yaw))recovery.leaving=false;
            auto plan=Course(b,target,velocity,yaw,pitchRate.load(),finish);
            if(climbing || recovery.leaving){
                float bank=recovery.leaving?0.f:std::clamp(error*3.6f/yaw,-.9f,.9f);
                plan={{bank,-std::sqrt(1-bank*bank)},false,false};
            }
            lastInput=plan.stick; // Always test the intended path before releasing an evasive turn.
            const auto& a=avoidance;
            bool recent=now>=a.stamp && now-a.stamp<170 && a.stamp &&
                        std::hypot(a.goal.x-target.x,a.goal.y-target.y,a.goal.z-target.z)<.15f;
            if((recent && a.turn==2) || (!recent && now>goal.stamp+220)){
                Log("Guided dive stopped at %.1fm range, %.1fm above mark (%s)",r,p.y-target.y,recent?"blocked":"missing collision data");
                blockedUntil=now+1800;
                climbing=plunge=false;
                AbortLocked(motion);
                return false;
            }
            if(recent && a.turn){
                recovery.leaving=false;
                plan={{float(a.turn),0},false,false};
            }
            if(plan.finish && !finish)Log("Guided final range %.1f height %.1f pitch %.2f speed Y %.1f",r,p.y-target.y,b.pitch,velocity.y);
            plunge=plan.boost || (same && slot->boost && plan.finish);
            *slot={motion,plan.stick,now,goal.stamp,plan.finish,plunge,recovery};
        }
    }
    ReleaseSRWLockExclusive(&mutex);
    return fly;
}
}
