#pragma once
namespace tricks {
using namespace flypose;
constexpr float tau=6.283185307f;
constexpr float mountHeight=1.10f;
constexpr int64_t duration=1620000000;
struct Move {
    float u=0;
    int side=0;
    bool active=false;
    float entrySpeed=0;
    bool diving=false;
    V3 plane{};
    float pitch=0;
    float Angle()const{
        if(side && (diving || entrySpeed>0))
            return tau*u-.65f*std::sin(tau*u);
        if(diving && entrySpeed<32.f)return tau*u;
        // A normal dive needs an even rotation. Blend in the faster
        // pull-through only as entry speed rises above the loop minimum.
        if(diving){
            float gain=std::clamp((entrySpeed-32.f)/16.f,0.f,1.f);
            return tau*u+(.06f+.22f*gain)*std::sin(2*tau*u);
        }
        return entrySpeed?tau*u:tau*u-0.35f*std::sin(tau*u);
    }
    Quat Rotation()const{return side?Rz(-side*Angle()):Rx(-Angle());}
    // Tangent of a vertical circle or a forward helix. No position writes.
    V3 Path(V3 v,V3 heading)const{
        float a=tau*u,c=std::cos(a),s=std::sin(a);
        float speed=std::hypot(v.x,v.z);
        if(side && (diving || entrySpeed>0)){
            // Roll about live travel, including vertical speed. Project the
            // entry right vector onto its normal plane so near-vertical yaw
            // flips cannot reverse the roll. A hard turn reduces the radius.
            float pace=std::hypot(speed,v.y);
            if(pace<.01f || u<=0 || u>=1)return v;
            V3 f{v.x/pace,v.y/pace,v.z/pace};
            V3 right{plane.z,0,-plane.x};
            float dot=right.x*f.x+right.z*f.z;
            V3 lateral{right.x-dot*f.x,-dot*f.y,right.z-dot*f.z};
            V3 up{f.y*right.z,f.z*right.x-f.x*right.z,-f.y*right.x};
            // Both offsets integrate to zero on a straight run and ease
            // in and out with zero slope. Cap the radius at high boost.
            float gain=(std::min)(.16f,10.f/pace);
            float x=side*gain*(c-std::cos(2*a));
            float y=1.6f*gain*s*(1-c);
            V3 bend{lateral.x*x+up.x*y,lateral.y*x+up.y*y,lateral.z*x+up.z*y};
            float along=std::sqrt(1-bend.x*bend.x-bend.y*bend.y-bend.z*bend.z);
            return {v.x*along+pace*bend.x,v.y*along+pace*bend.y,v.z*along+pace*bend.z};
        }
        if(!side && entrySpeed>0){
            // Rotate the incoming tangent, including descent. A vertical dive
            // arcs through forward flight instead of braking to level first.
            float nativePitch=std::atan2(v.y,speed);
            float angle=Angle()+nativePitch;
            // Lock the plane on entry, even if the horizontal projection
            // of the nose changes sign at the bottom of a vertical dive.
            if(diving && (plane.x || plane.z)){
                float t=std::clamp((u-.78f)/.22f,0.f,1.f);
                t=t*t*(3-2*t);
                angle=Angle()+pitch+t*(nativePitch-pitch);
                if(speed>.2f){
                    float yaw=t*std::atan2(plane.z*v.x-plane.x*v.z,plane.x*v.x+plane.z*v.z);
                    heading={plane.x*std::cos(yaw)+plane.z*std::sin(yaw),0,
                             plane.z*std::cos(yaw)-plane.x*std::sin(yaw)};
                }else heading=plane;
            }
            float magnitude=std::hypot(speed,v.y);
            float edge=std::clamp((std::min)(u,1-u)*10.f,0.f,1.f);
            if(diving)edge=edge*edge*(3.f-2.f*edge);
            float pace=magnitude+(entrySpeed-magnitude)*edge;
            float along=pace*std::cos(angle);
            return {heading.x*along,pace*std::sin(angle),heading.z*along};
        }
        float radiusSpeed=std::clamp(speed,13.f,19.f);
        float blend=std::clamp((std::min)(u,1-u)*9,0.f,1.f);
        float forward=side?speed:radiusSpeed*c;
        float cross=side*6.f*(c-std::cos(2*a));
        float y=(side?8.f:radiusSpeed)*s+25.f/60.f;
        return {v.x+blend*(heading.x*forward-v.x)+heading.z*cross,
                v.y+blend*(y-v.y),
                v.z+blend*(heading.z*forward-v.z)-heading.x*cross};
    }
};
struct Chain {
    int64_t start=0;
    int side=0,count=0;
    int64_t length=duration;
    float entrySpeed=0;
    bool diving=false;
    V3 plane{};
    float pitch=0;
    int Step(int64_t tick,bool press,float turn,float pace=0,bool dive=false,V3 velocity={},V3 nose={},bool normal=false){
        int cue=0;
        if(start && tick-start>=length){
            start=0;
            // Keep the finale pending until the UI has handled its cue.
            if(count<20 && ++count%5==0)cue=count/5;
        }
        if(press && !start){
            start=tick;
            side=std::abs(turn)>.22f?(turn<0?-1:1):0;
            diving=dive;
            length=diving?1330000000LL:duration;
            entrySpeed=std::clamp(pace,0.f,205.f);
            plane={};pitch=0;
            if(side && (dive || pace>0)){
                length=dive?1180000000LL:1330000000LL;
                plane=Unit(V3{nose.x,0,nose.z});
                if(!plane.x && !plane.z)plane=Unit(V3{velocity.x,0,velocity.z});
            }else if(diving && normal){
                float horizontal=std::hypot(velocity.x,velocity.z);
                plane=Unit(horizontal>.2f?V3{velocity.x,0,velocity.z}:nose);
                pitch=std::atan2(velocity.y,horizontal);
            }else if(diving)entrySpeed=(std::max)(entrySpeed,32.f);
        }
        return cue;
    }
    Move At(int64_t tick)const{
        if(!start || tick-start>=length)return {};
        return {std::clamp(float(tick-start)/length,0.f,1.f),side,true,entrySpeed,diving,plane,pitch};
    }
};
SRWLOCK lock=SRWLOCK_INIT;
Chain chain{};
Move pose{};
std::atomic<ULONGLONG> request{},lastGlide{},splash{};
std::atomic<int> cue{};
struct Reactions {
    ULONGLONG until=0;
    bool Ready(ULONGLONG now,bool enabled)const{return enabled && now>=until;}
    bool Finish(ULONGLONG now,int line,bool audible){
        if(!audible || line!=4 || now<until)return false;
        until=now+30*60*1000;
        return true;
    }
};
Reactions localReactions{},*reactions=&localReactions;
std::atomic<unsigned> wingHandle{};
ULONGLONG onGround=0;
void Acknowledge(){
    AcquireSRWLockExclusive(&lock);
    if(chain.count==20)chain.count=0;
    ReleaseSRWLockExclusive(&lock);
}
void Ground(ULONGLONG now){
    AcquireSRWLockExclusive(&lock);
    if(!onGround)onGround=now;
    if(now>=onGround+250){
        chain={};pose={};wingHandle=0;request=0;lastGlide=0;cue=0;
    }
    ReleaseSRWLockExclusive(&lock);
}
void Reset(){
    AcquireSRWLockExclusive(&lock);
    onGround=0;
    chain={};pose={};wingHandle=0;request=0;lastGlide=0;cue=0;
    ReleaseSRWLockExclusive(&lock);
}
struct Button {
    bool wasDown=false;
    bool Press(bool held,bool allowed){
        bool edge=allowed && held && !wasDown;
        wasDown=held;
        return edge;
    }
};
Move Update(int64_t tick,float turn,bool blocked,float pace=0,bool dive=false,V3 velocity={},V3 nose={},bool normal=false){
    AcquireSRWLockExclusive(&lock);
    auto now=GetTickCount64();
    // A slow frame, prediction replay or glider redeploy is not a landing.
    onGround=0;
    if(!lastGlide || now>lastGlide+350)wingHandle=0;
    lastGlide=now;
    auto pressed=request.exchange(0);
    if(blocked)chain.start=0;
    int line=chain.Step(tick,!blocked && pressed && now<pressed+180,turn,pace,dive,velocity,nose,normal);
    if(line){cue=line;Log("Trick milestone %d",line*5);}
    auto result=chain.At(tick);
    // Prediction can run an earlier tick after the current one. The rig
    // and prop must never rewind while replaying the same dive.
    if(result.diving && pose.diving && !pressed && result.u<pose.u)result.u=pose.u;
    pose=result;
    ReleaseSRWLockExclusive(&lock);
    return result;
}
Move Current(){
    if(!lastGlide || GetTickCount64()>lastGlide+130)return {};
    AcquireSRWLockShared(&lock);
    auto m=pose;
    ReleaseSRWLockShared(&lock);
    return m;
}
// Milliseconds from the start of the fourth voice clip. A travelling pulse
// lets the tail keep moving after the mouth closes.
inline float Heave(float ms){
    auto pulse=[](float u){return u<=0 || u>=1 ? 0.f : std::sin(3.14159265f*u);};
    return .73f*pulse((ms-560)/555)+pulse((ms-2930)/1330);
}
inline float Nod(float ms){
    return 22*Heave(ms+65)-7*std::exp(-std::pow((ms-330)/110,2.f))
           -6*std::exp(-std::pow((ms-2520)/170,2.f))
           +5*std::exp(-std::pow((ms-4770)/225,2.f));
}
struct Mouth {V3 offset;ULONGLONG stamp;};
Mouth mouth{};
void Head(const Joint*,Move);
void RotateRig(Joint* out,Move m){
    auto r=m.Rotation();
    V3 pivot{0,mountHeight,0};
    auto p=out[0].p;
    auto offset=Rotate(r,{p[0],p[1]-pivot.y,p[2]});
    p[0]=offset.x;p[1]=offset.y+pivot.y;p[2]=offset.z;
    SetQ(out[0],Mul(r,Q(out[0])));
}
}
