#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
inline int WholePower(int tenths){return ((std::clamp(tenths,10,500)+5)/10)*10;}
inline float RecoverCruise(float magnitude,float factor){
    if(magnitude<=26.f || factor<=1.f)return magnitude;
    return std::clamp(magnitude/factor, 0.f, 26.f);
}
// Native glider steering uses a signed lateral input and caps angular
// travel using the same yaw rate. Scale both through that single rate.
inline float TurnMultiplier(float back,bool shortcut,int percent){
    if(!shortcut && !(back<-.24f && back>=-1.01f))return 1.f;
    return 1.f+.02f*std::clamp(percent,0,100);
}
// The gravity pass after gliding takes 25 m/s² for one 60 Hz physics step.
// Correct only passive sinking, fading out as the wing pitches into a dive.
inline float SinkCorrection(float vertical,float pitch,int percent){
    if(percent==100 || vertical>=0)return 0;
    float neutral=std::clamp((.27f-pitch)/.17f,0.f,1.f);
    return (25.f/60.f-vertical)*((100-percent)*.01f)*neutral;
}
constexpr unsigned deliberateForward=0x40000000u;
struct StraightFlight {
    float x=0,z=0;
    bool Correct(bool enabled,float& vx,float& vz,float hx=0,float hz=0){
        float speed=std::hypot(vx,vz);
        if(!enabled || !(speed>2 && speed<250)){*this={};return false;}
        // Let the visible wing lead after a bank. A neutral stick does
        // not mean the wing finished turning on the previous tick.
        float len=std::hypot(hx,hz);
        if(len>.5f){
            hx/=len;hz/=len;
            float dot=(vx*hx+vz*hz)/speed;
            if(dot<.45f){*this={};return false;} // collision or reversal
            float angle=std::clamp(std::atan2(vz*hx-vx*hz,vx*hx+vz*hz),-.035f,.035f);
            float c=std::cos(angle),s=std::sin(angle);
            float nx=vx*c+vz*s,nz=vz*c-vx*s;
            vx=nx;vz=nz;x=vx/speed;z=vz/speed;
            return true;
        }
        // Keep small lateral impulses from accumulating. Give collisions
        // and abrupt changes of direction a fresh course.
        if(vx*x+vz*z<speed*.90f){
            x=vx/speed;z=vz/speed;
            return false;
        }
        vx=x*speed;vz=z*speed;return true;
    }
};
// Bits 25..28 sit between lift power and landing flags. Zero means unlimited.
inline unsigned UpdraftLimit(unsigned opts){return (opts>>25)&15u;}
struct Settings {
    static constexpr int switches=13;
    std::array<bool,switches> flags{true,true,true,false,false,true,true,false,true,false,false,false,true};
    int updraftLimit=1, speed=10, power=10, brake=100, knockback=5, sink=100, holdMs=250, heightHalfSeconds=20;
    bool& operator[](int i){return flags[i];}
    bool operator==(const Settings&) const = default;
    unsigned Pack() const {
        unsigned limit=flags[2]?0u:unsigned(std::clamp(updraftLimit,1,15));
        return (flags[0] ? 1 | flags[1]*2 | (limit!=1?4u:0u) | (limit<<25) | flags[3]*8 | flags[4]*16 | flags[5]*32 | (flags[6]?0x20000000u:0u) | (flags[7]?deliberateForward:0u) : 0) |
            (flags[0]?std::clamp(speed,10,100):10)<<8 | (flags[0] ? (WholePower(power)-10)<<16 : 0);
    }
};
inline bool Repeat(unsigned options,int state,int jumps){
    return (options&2) && state==2 && jumps>=2;
}
inline bool Updraft(unsigned options,int state,int flags){
    return (options&4) && state==4 && (flags&64);
}
inline bool Refill(unsigned options,int state,int jumps){
    return (options&8) && (state==4 || ((options&2) && state==2 && jumps>0));
}
enum class Action { Native, Wait, Jump, Glide };
struct Gesture {
    enum Phase { Idle, Pending, Tapped, Held, WingUsed } phase=Idle;
    int64_t since=0;
    Action Tick(bool eligible,bool pressed,bool down,int64_t now,int64_t last,int holdMs=250){
        if(!eligible || now<since){
            phase=Idle;
            return Action::Native;
        }
        if(phase==Idle && pressed){
            since=now;
            phase=Pending;
        }
        if(phase==Idle)return Action::Native;
        if(phase==Held){
            if(!down)phase=Idle;
            return Action::Wait;
        }
        if(phase==Pending){
            if(now-since>=holdMs*1000000LL){
                phase=down?Held:Idle;
                return Action::Glide;
            }
            if(!down)phase=Tapped;
        }
        // Queue a quick tap until the game's 200 ms jump interval expires.
        if(phase==Tapped && now>=last && uint64_t(now)-uint64_t(last)>=200000000){
            phase=Idle;
            return Action::Jump;
        }
        return Action::Wait;
    }
};

// The hosted world's upper bound is 2560 m. Reserve room for native
// animation and prediction. Only limit extra lift, never native motion.
inline float BoundedLift(float lift,double altitude){
    float room=float(2500.0-altitude);
    return (std::min)(lift, (std::max)(0.f,room*5.f));
}

// Use native (unmultiplied) velocity. At full pitch the wing still has
// about 15% forward speed. Blend out that last bit of travel.
inline float DiveTravel(float down,float forward){
    if(down<=9.f)return 1.f;
    float steepness=(std::max)((down-15.f)/3.75f,(.55f-forward/down)/.37f);
    float t=std::clamp(steepness,0.f,1.f);
    return 1.f-t*t*(3.f-2.f*t);
}
