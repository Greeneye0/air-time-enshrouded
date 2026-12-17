constexpr double units=4294967296.;
inline ULONGLONG CameraMillis(){
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    static const double ms=[](){LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);return 1000./hz.QuadPart;}();
    return static_cast<ULONGLONG>(ticks.QuadPart*ms);
}
#include "guide.h"
struct Track {
    double x,y,z;
    float vx,vz,vy;
    ULONGLONG stamp;
    float boost=1;
    bool diveLoop=false;
};
SRWLOCK trackLock=SRWLOCK_INIT;
Track glider{};
void TrackGlider(const void* pos,const float* velocity,float speed,bool diveLoop=false){
    Track next{readAt<int64_t>(pos,0)/units,readAt<int64_t>(pos,8)/units,readAt<int64_t>(pos,16)/units,
               velocity[0],velocity[2],velocity[1],CameraMillis(),speed,diveLoop};
    AcquireSRWLockExclusive(&trackLock);
    glider=next;
    ReleaseSRWLockExclusive(&trackLock);
}

// Velocity expressed in screen right, screen down and lens forward.
// Rotation is read from the final camera, including pitch and roll.
struct SlipDirection {
    float x=0,y=0,z=1,down=0;
    ULONGLONG stamp=0;
    float Behind() const {
        float rear=std::clamp((z-.45f)/.48f,0.f,1.f);
        return rear*rear*(3-2*rear)*(1-.75f*std::clamp((down-.42f)/.5f,0.f,1.f));
    }
};
SlipDirection SlipAxis(Track t,const float* q){
    double speed=std::hypot(t.vx,t.vy,t.vz);
    if(!(speed>.1))return {};
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float a=float(t.vx/speed),b=float(t.vy/speed),c=float(t.vz/speed);
    return {a*(1-2*(y*y+z*z))+b*2*(x*y+w*z)+c*2*(x*z-w*y),
            -a*2*(x*y-w*z)-b*(1-2*(x*x+z*z))-c*2*(y*z+w*x),
            a*2*(x*z+w*y)+b*2*(y*z-w*x)+c*(1-2*(x*x+y*y)),2*(w*x-y*z),t.stamp};
}
SlipDirection slipDirection{};
SlipDirection CurrentSlip(){
    AcquireSRWLockShared(&trackLock);
    auto dir=slipDirection;
    ReleaseSRWLockShared(&trackLock);
    return dir;
}

// Filter the moving world pivot. Frame-to-frame differences in the simulation
// samples must not get added to the camera. Leave orbit and zoom untouched.
struct CameraFollow {
    double x=0,y=0,z=0;
    double ax=0,ay=0,az=0;
    double rx=0,ry=0,rz=0;
    float lastX=0,lastZ=0;
    ULONGLONG stamp=0,lastFollow=0;
    void Apply(void* out,float distance,Track t,ULONGLONG now){
        if(!t.stamp || !(distance>1 && distance<40)){*this={};return;}
        auto age=now-(std::min)(now,t.stamp);
        if(age>350){*this={};return;}
        // Stay engaged through the rising half of a dive loop, including
        // both zero crossings. Do not manufacture a sprint for the effects.
        const bool tracking=t.boost>1 || t.diveLoop || t.vy < -9.f;
        if(tracking && age<80)lastFollow=now;
        if(!lastFollow || now-lastFollow>=320){*this={};return;}
        int64_t pos[3];memcpy(pos,out,sizeof pos);
        float q[4];memcpy(q,static_cast<uint8_t*>(out)+24,sizeof q);
        double px=pos[0]/units+distance*2*(q[0]*q[2]+q[3]*q[1]);
        double pz=pos[2]/units+distance*(1-2*(q[0]*q[0]+q[1]*q[1]));
        double py=pos[1]/units+distance*2*(q[1]*q[2]-q[3]*q[0]);
        if(!(std::hypot(t.x-px,t.z-pz)<35 && std::abs(t.y-py)<65)){*this={};return;}
        double dt=stamp && now>=stamp ? (std::min)(double(now-stamp),40.)*.001 : 0;
        if(!stamp || now-stamp>120){ax=px;ay=py;az=pz;dt=0;}
        stamp=now;
        double blend=1-std::exp(-dt/.11);
        double weight=1-std::clamp((double(now-lastFollow)-85)/235.,0.,1.);
        auto advance=[&](double& anchor,double& drift,double pivot,double actor,double velocity,double limit){
            if(age>80 || !(std::abs(velocity)<265)){
                anchor=pivot+(anchor-pivot)*std::exp(-dt/.055);
                drift=0;
            }else{
                anchor+=velocity*dt;
                double residual=actor-anchor;
                // A repeated tick or a late packet can be a whole frame off.
                // Feed only sustained errors back into the velocity estimate.
                drift+=(1-std::exp(-dt/.061))*(std::clamp(residual,-3.,3.)-drift);
                anchor+=blend*drift;
            }
            anchor=pivot+std::clamp(anchor-pivot,-limit,limit);
            return (anchor-pivot)*weight;
        };
        // Ignore isolated prediction spikes without stopping the camera.
        if(std::hypot(t.vx,t.vz)<250){lastX=t.vx;lastZ=t.vz;}
        x=advance(ax,rx,px,t.x,lastX,23);
        z=advance(az,rz,pz,t.z,lastZ,23);
        // Keep the game's own lift during Updraft. Never predict its impulse.
        if((t.vy>0 && !t.diveLoop) || std::abs(t.vy)>210){y*=std::exp(-dt/.06);ay=py+y;ry=0;}
        else y=advance(ay,ry,py,t.y+1.85,t.vy,18);
        pos[0]+=int64_t(x*units);pos[1]+=int64_t(y*units);pos[2]+=int64_t(z*units);
        memcpy(out,pos,sizeof pos);
    }
};
template<int Pass> void FollowGlider(void* out,float distance){
    AcquireSRWLockShared(&trackLock);
    auto t=glider;
    ReleaseSRWLockShared(&trackLock);
    auto now=CameraMillis();
    if constexpr(Pass==0){
        if(t.stamp && now-t.stamp<100){
            float q[4];memcpy(q,static_cast<uint8_t*>(out)+24,sizeof q);
            auto dir=SlipAxis(t,q);
            AcquireSRWLockExclusive(&trackLock);
            slipDirection=dir;
            ReleaseSRWLockExclusive(&trackLock);
        }
    }
    static thread_local CameraFollow follow;
    follow.Apply(out,distance,t,now);
    if constexpr(Pass==0)if(t.stamp && now-t.stamp<100)guide::Camera(out,now);
}
