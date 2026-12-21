#include "layout_table.h"
#include "flight_layout.h"
#include "shared/greeneye.h"
#include "shared/game_hints.h"
#include "strings.h"
#include "kiln_controls.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>

#include "shared/game_bindings.h"
#include "rules.h"
#include "burst.h"
#include "shared/fly_pose.h"
namespace {
std::wstring g_ini;
void Log(const char* format, ...) {
    char line[512];
    int n = snprintf(line, sizeof(line), "Air Time: ");
    va_list args;
    va_start(args, format);
    vsnprintf(line + n, sizeof(line) - n, format, args);
    va_end(args);
    if (auto* host = greeneye::Host()) host->log(line);
}

using rad_layout::R;
bool SafeCopy(const void* from, void* to, size_t size) {
    __try {
        std::memcpy(to, from, size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <class T> bool Peek(const void* base, size_t offset, T& out) {
    return SafeCopy(static_cast<const uint8_t*>(base) + offset, &out, sizeof(T));
}

Settings g_settings;
std::atomic<unsigned> options{g_settings.Pack()};
std::atomic<bool> landingCircle{true};
std::atomic<bool> glideTravel{false};
std::atomic<bool> airCurrents{false};
std::atomic<int> heightHalfSeconds{20};
std::atomic<int> glideHoldMs{250};
std::atomic<int> sinkPercent{g_settings.sink};
std::atomic<int> brakePercent{g_settings.brake};
std::atomic<bool> g_off{false},g_keysChanged{false};
SRWLOCK g_settingsLock=SRWLOCK_INIT;
constexpr auto section=L"AirTime";
const wchar_t* keysIni[]={L"Enabled",L"DoubleJumps",L"Updrafts",L"UnlimitedStamina",L"NoFallDamage",L"HeroLanding",L"StopOnLanding",L"RequireDeliberateForward",L"VoiceLines",L"AirCurrents",L"GlideTravel",L"HideGlideHotbar",L"LandingCircle"};
static_assert(std::size(keysIni)==Settings::switches);
void SaveSettings(Settings s){
    g_settings=s;
    options.store(s.Pack());
    landingCircle=s[12];
    WritePrivateProfileStringW(section,L"UpdraftLimit",std::to_wstring(s.updraftLimit).c_str(),g_ini.c_str());
    brakePercent.store(s.brake);
    sinkPercent.store(s.sink);
    airCurrents=s[9];glideTravel=s[10];
    heightHalfSeconds=s.heightHalfSeconds;
    WritePrivateProfileStringW(section,L"HeightWarningHalfSeconds",std::to_wstring(s.heightHalfSeconds).c_str(),g_ini.c_str());
    glideHoldMs.store(s.holdMs);
    WritePrivateProfileStringW(section,L"GlideHoldMs",std::to_wstring(s.holdMs).c_str(),g_ini.c_str());
    for(int i=0;i<Settings::switches;++i)WritePrivateProfileStringW(section,keysIni[i],s[i]?L"1":L"0",g_ini.c_str());
    WritePrivateProfileStringW(section,L"UpdraftPowerTenths",std::to_wstring(s.power).c_str(),g_ini.c_str());
    WritePrivateProfileStringW(section,L"GlideDescent",std::to_wstring(s.sink).c_str(),g_ini.c_str());
    WritePrivateProfileStringW(section,L"DiveKnockback",std::to_wstring(s.knockback).c_str(),g_ini.c_str());
    WritePrivateProfileStringW(section,L"AirBrakes",std::to_wstring(s.brake).c_str(),g_ini.c_str());
    WritePrivateProfileStringW(section,L"GlideSpeedTenths",std::to_wstring(s.speed).c_str(),g_ini.c_str());
}
void LoadSettings(){
    Settings s;
    for(int i=0;i<Settings::switches;++i)s[i]=GetPrivateProfileIntW(section,keysIni[i],s[i],g_ini.c_str())!=0;
    s.updraftLimit=std::clamp(int(GetPrivateProfileIntW(section,L"UpdraftLimit",1,g_ini.c_str())),1,15);
    landingCircle=s[12];
    s.heightHalfSeconds=std::clamp(int(GetPrivateProfileIntW(section,L"HeightWarningHalfSeconds",20,g_ini.c_str())),5,60);
    s.holdMs=std::clamp(int(GetPrivateProfileIntW(section,L"GlideHoldMs",250,g_ini.c_str())),100,1000);
    s.sink=std::clamp(int(GetPrivateProfileIntW(section,L"GlideDescent",100,g_ini.c_str())),0,200);
    s.knockback=std::clamp(int(GetPrivateProfileIntW(section,L"DiveKnockback",5,g_ini.c_str())),0,5);
    s.brake=std::clamp(int(GetPrivateProfileIntW(section,L"AirBrakes",s.brake,g_ini.c_str())),0,100);
    s.power=WholePower(int(GetPrivateProfileIntW(section,L"UpdraftPowerTenths",10,g_ini.c_str())));
    s.speed=std::clamp(int(GetPrivateProfileIntW(section,L"GlideSpeedTenths",10,g_ini.c_str())),10,100);
    if(GetFileAttributesW(g_ini.c_str())==INVALID_FILE_ATTRIBUTES){
        WritePrivateProfileStringW(L"Keys",L"OpenMenu",L"Alt+F6, Pad:RB+Right",g_ini.c_str());
        WritePrivateProfileStringW(L"Keys",L"Aerobatics",L"Mouse3, Pad:RS",g_ini.c_str());
        SaveSettings(s);
    }else{g_settings=s;options=s.Pack();brakePercent=s.brake;sinkPercent=s.sink;heightHalfSeconds=s.heightHalfSeconds;glideHoldMs=s.holdMs;airCurrents=s[9];glideTravel=s[10];}
}
std::atomic<ULONGLONG> sprintSample{0};
#include "tricks.h"
#include "hero.h"
template<class T>T readAt(const void* base,size_t off){
    T v;
    memcpy(&v,static_cast<const uint8_t*>(base)+off,sizeof v);
    return v;
}
#include "camera.h"
#include "mining.h"
#include "wing.h"
#include "menu.h"
}

namespace {
using Bytes=uint8_t*;
using Iterator=bool(*)(void*,void**,size_t);
using JumpFn=void*(*)(void*,Bytes,void*,void*,void*,int64_t,bool);
using Mover=void(*)(void**,void*);
using Access=Bytes(*)(void**);
using Lookup=void*(*)(void*,uint32_t,void*);
using Change=void(*)(void*,void*,int,uint32_t);
Iterator first,more;
JumpFn jump;
Mover glide,finishMovement;
Lookup lookup;
Change change;
Access motionWrite,attributeWrite,velocityWrite;
#include "glide_travel.h"
// Resolve the game's current and maximum attribute slots like network_stamina_attribute.
int Attribute(Bytes data,void* registry,uint32_t id){
    alignas(16) uint8_t result[32]{};
    if(!lookup)return -1;
    lookup(result,id,registry);
    auto def=readAt<Bytes>(result,8);
    if(result[0] || !def || readAt<unsigned>(def,0)!=readAt<unsigned>(data,0))return -1;
    auto index=readAt<uint16_t>(def,12);
    auto offset=readAt<uint16_t>(data,4)+4*index;
    return offset>=8 && offset<=36 ? readAt<int>(data,offset) : -1;
}
#include "gesture.h"
// Only the double-jump selector's own skill query can see this override.
// Prediction and host simulation can run concurrently. Never edit learned skills.
using SkillQuery=bool(*)(uint32_t,void*,void*);
SkillQuery jumpSkill{};
thread_local void* jumpMask=nullptr;
struct JumpScope {
    void* previous=jumpMask;
    explicit JumpScope(void* skills){jumpMask=skills;}
    ~JumpScope(){jumpMask=previous;}
};
bool LocalAirJump(Bytes motion,unsigned opts){
    auto local=localEntity.load();
    if(!local || !motion || (opts&3)!=3 || motion[89]!=2)return false;
    AcquireSRWLockShared(&gestureLock);
    bool found=false;
    for(auto& g:gestures)if(g.motion==motion){found=g.owner==local;break;}
    ReleaseSRWLockShared(&gestureLock);
    return found;
}
bool HasAirJump(uint32_t id,void* skills,void* registry){
    greeneye::Lease lease;
    if(jumpSkill(id,skills,registry))return true;
    if(!lease || !skills || skills!=jumpMask || (options.load()&3)!=3)return false;
    static std::atomic<bool> logged{};
    if(!logged.exchange(true))Log("Double jump supplied for local player without learned skill");
    return true;
}
// Ask the original skill and timing check about the last jump instead of
// changing the player's takeoff time (also used by fall and landing logic).
void* Jump(void* result,Bytes motion,void* skills,void* registry,void* flags,int64_t now,bool extra){
    greeneye::Lease lease;
    const auto opts=options.load();
    auto original=motion;
    alignas(16) uint8_t preview[0x1c8]{};
    if(lease && motion && Repeat(opts,motion[89],motion[341])){
        memcpy(preview,motion,sizeof preview);
        preview[341]=1;
        int64_t last=readAt<int64_t>(motion,184);
        if(now>500000000 && last<now-500000000)last=now-500000000;
        memcpy(preview+176,&last,8);
        motion=preview;
    }
    if(lease && jumpSkill && skills && registry && LocalAirJump(original,opts)){
        JumpScope scope(skills);
        return jump(result,motion,skills,registry,flags,now,extra);
    }
    return jump(result,motion,skills,registry,flags,now,extra);
}

// ActorSequenceResource IDs for this build, from the game registry.
constexpr uint32_t updraftSequence=0x48845200,glideRollSequence=0xd977c78b;
Iterator impulseFirst,impulseMore;
bool DiveRequested(void* motion){
    bool cut=false;
    AcquireSRWLockShared(&gestureLock);
    for(auto& g:gestures)if(g.motion==motion){cut=g.used && g.cutLift;break;}
    ReleaseSRWLockShared(&gestureLock);
    return cut;
}
// The native action can enqueue several vertical pushes at different
// points in playback. Match the full Updraft sequence, allowing one tick
// of prediction skew before it starts. Never match lateral or unscoped lift.
bool UpdraftImpulse(const uint8_t* data,int64_t trigger,int64_t duration){
    auto start=readAt<int64_t>(data,16),end=readAt<int64_t>(data,24);
    if(start<=0 || trigger<=0 || duration<=0 || end<=start || end<=trigger)return false;
    const int64_t offset=start-trigger;
    return offset>=-16666667LL && offset<duration &&
           readAt<uint64_t>(data,32)==(1ull<<37) &&
           readAt<float>(data,0)==0 && readAt<float>(data,8)==0 && readAt<float>(data,4)>0;
}
template<Iterator* next>bool ApplyImpulse(void* sys,void** row,size_t n){
    greeneye::Lease lease;
    bool ok=(*next)(sys,row,n);
    if(!lease || !ok || n!=0x80 || !(options.load()&4) || !row[1] || !row[3] || !row[10] ||
       readAt<uint8_t>(row[3],89)!=4 || readAt<uint32_t>(row[1],0)!=updraftSequence)return ok;
    auto local=localEntity.load();
    auto owner=Entity(sys);
    if(!owner || (owner!=local && !GuestWing(owner,row[3])))return ok;
    if(!DiveRequested(row[3]))return ok;
    auto trigger=readAt<int64_t>(row[1],8);
    auto duration=readAt<int64_t>(row[1],0x188); // playbackContext.sequenceLength
    for(int i=0;i<4;++i){
        size_t offset=16+i*40;
        auto data=static_cast<Bytes>(row[10])+offset;
        // Same 40-byte inactive entry as normal expiry in locomotion_impulse.
        if(UpdraftImpulse(data,trigger,duration))memset(motionWrite(row+10)+offset,0,40);
    }
    return ok;
}
constexpr uint16_t jumpTrigger=10,externalOverride=24;
using StartSkill=void*(*)(void*,void*,void*,uint32_t,uint16_t,uint8_t,void*);
StartSkill startSkill;
void* StartUpdraft(void* out,void* actor,void* context,uint32_t id,uint16_t trigger,uint8_t input,void* item){
    greeneye::Lease lease;
    // The regular Jump selector is no longer available after first use.
    // Only this Updraft call site, after native cost and equipment checks,
    // can request a new instance of the same sequence.
    if(lease && route.repeat && id==0 && trigger==jumpTrigger && input==32 && (options.load()&4)){
        id=updraftSequence;
        trigger=externalOverride;
    }
    return startSkill(out,actor,context,id,trigger,input,item);
}
using StartRoll=void*(*)(void*,void*,void*,uint32_t,uint16_t,uint8_t);
StartRoll rollA,rollB;
template<StartRoll* next>
void* GlideRoll(void* out,void* actor,void* context,uint32_t id,uint16_t trigger,uint8_t input){
    greeneye::Lease lease;
    auto local=localEntity.load();
    if(lease && local && context && readAt<uint32_t>(context,0)==local &&
       id==glideRollSequence && trigger==externalOverride && input==57){
        AcquireSRWLockExclusive(&impactLock);
        bool stop=impact.BlockGlideRoll(GetTickCount64(),options.load());
        ReleaseSRWLockExclusive(&impactLock);
        if(stop){
            rollSkippedAt=GetTickCount64();
            memset(out,0,24);
            return out;
        }
    }
    return (*next)(out,actor,context,id,trigger,input);
}
// Stamina and Mana share the same eight-slot integer attribute layout.
void TopUp(void** slot,void* registry,uint32_t current,uint32_t maximum){
    auto data=static_cast<Bytes>(*slot);
    if(!data || !registry || !(data[6]&1))return;
    int value=Attribute(data,registry,current),cap=Attribute(data,registry,maximum);
    if(value>=0 && cap>value)change(attributeWrite(slot),registry,cap-value,current);
}
void Update(void** row,uint32_t owner=0){
    Route(row,owner);
    auto o=options.load();
    auto m=static_cast<Bytes>(row[0x238/8]);
    if(!m || !(o&1))return;
#ifdef AIR_TEST
    static thread_local int last=-1;
    auto in=static_cast<uint64_t*>(row[0x2f8/8]);
    int tag=m[89]+m[341]*16+int(route.action)*256+(in?int(in[1]>>32&33)*1024:0);
    if(last!=tag || Updraft(o,m[89],m[248])){
        last=tag;
        auto st=static_cast<Bytes>(row[0x358/8]);
        Log("motion=%u jumps=%u input=%llx consumed=%llx action=%d depleted=%d stamina=%d options=%x",m[89],m[341],in?in[1]:0,in?in[0]:0,int(route.action),!!(m[248]&64),st?Attribute(st,row[0x430/8],0x04b6aa8b):-1,o);
    }
#endif
    if(m[89]==2 && m[341]>=250 && (o&2))motionWrite(row+0x238/8)[341]=2;
#ifdef AIR_DEDICATED_TRACE
    if(route.accepted || route.repeat || route.recover)
        Log("Player %u Updraft accepted=%d repeat=%d recover=%d spent=%d",owner,route.accepted,route.repeat,route.recover,route.exhausted);
#endif
    if(route.accepted && guide::locked && !route.automatic && localEntity.load() && Entity(row[0])==localEntity.load())guide::Cancel();
    if(route.rearm || (!route.input && !UpdraftLimit(o) && Updraft(o,m[89],m[248])))
        motionWrite(row+0x238/8)[248]&=0xbf;
    if(!lookup || !Refill(o,m[89],m[341]))return;
    auto reg=row[0x430/8];
    TopUp(row+0x358/8,reg,0x04b6aa8b,0xf443c410); // Stamina
    TopUp(row+0x268/8,reg,0x6aa2574e,0x17536777); // Mana
}
// Native safe-zone update owns the mask, countdown, UI and final teleport.
// Extend just the first tick over the main box, after the native state write.
using ZoneTick=bool(*)(void**);
ZoneTick zoneTick;
constexpr int64_t nativeGrace=2500000000LL;
bool AboveWorld(const int64_t* pos,const int64_t* box){
    return box && pos && pos[1]>=box[4] && pos[0]>=box[0] && pos[0]<box[3]
        && pos[2]>=box[2] && pos[2]<box[5] && box[4]>box[1];
}
int64_t HeightTime(int64_t remaining,bool entered,bool above,int halves){
    if(!above)return (std::min)(remaining,nativeGrace);
    if(!entered || remaining<=0 || remaining>nativeGrace)return remaining;
    return remaining+(std::clamp(halves,5,60)-5)*500000000LL;
}
bool HeightTick(void** row){
    greeneye::Lease lease;
    auto local=localEntity.load();
    if(!lease || !local || !row || !row[12] || !row[36] || Entity(row[0])!=local)
        return zoneTick(row);
    const bool entered=!(readAt<uint32_t>(row[12],0x34)&0x20000);
    const bool outside=zoneTick(row);
    if(!outside || !row[12])return outside;
    auto state=static_cast<Bytes>(row[12]);
    auto remaining=readAt<int64_t>(state,0x20);
    if(!entered && remaining<=nativeGrace)return outside;
    auto box=readAt<const int64_t*>(row[36],0xb0);
    bool above=(options.load()&1) && readAt<size_t>(row[36],0xb8) &&
        AboveWorld(static_cast<const int64_t*>(row[2]),box);
    auto updated=HeightTime(remaining,entered,above,heightHalfSeconds.load());
    if(updated!=remaining){
        memcpy(state+0x20,&updated,sizeof updated);
        Log("Height warning remaining %.3f s",updated/1e9);
    }
    return outside;
}
template<Iterator* next>bool Walk(void* system,void** row,size_t size){
    greeneye::Lease lease;
    route={};
    glide_travel::glidingPlayer=0;
    bool found=(*next)(system,row,size);
    if(lease && found && size==0x5c8){
        if(glide_travel::Enabled() && row[0x238/8] && readAt<uint8_t>(row[0x238/8],89)==4)
            glide_travel::Observe(Entity(system),row[0x80/8]);
        Update(row,Entity(system));
        if(route.action==Action::Glide && localEntity && Entity(system)==localEntity.load())deployAt=GetTickCount64();
        if(guide::activeUntil && localEntity.load() && Entity(system)==localEntity.load())
            guide::Preview(system,row[0x400/8]); // current player physics descriptor, not the terrain registry
    }
    return found;
}
// Undo the previous speed and descent multipliers before
// the physics step so thrust and drag always work in normal speed units.
struct Factors {float horizontal=1, descent=1, baseY=0, x=0, z=0; bool boosted=false, diving=false; float cruise=0; float sinkDelta=0; bool trick=false; flypose::V3 before{},after{};};
struct Flight {void* actor; void* motion; int64_t start; Factors scale;};
std::array<Flight,128> flights{};
SRWLOCK flightLock=SRWLOCK_INIT;
// Greeneye keeps this block for the process lifetime. Pointers here are
// identity tokens only. Never carry locks or function pointers across DLLs.
struct FlightSnapshot {
    decltype(gestures) inputs;
    decltype(flights) movement;
    bool shift;
};
FlightSnapshot* retained=nullptr;
void SaveFlight(){
    if(!retained)return;
    AcquireSRWLockShared(&gestureLock);
    retained->inputs=gestures;
    ReleaseSRWLockShared(&gestureLock);
    AcquireSRWLockShared(&flightLock);
    retained->movement=flights;
    ReleaseSRWLockShared(&flightLock);
    retained->shift=menu::boostHeld.load();
}
void RestoreFlight(){
    if(!retained)return;
    gestures=retained->inputs;
    flights=retained->movement;
    menu::boostHeld=retained->shift;
}
Factors Previous(void* actor,void* m,int64_t start,Factors scale){
    AcquireSRWLockExclusive(&flightLock);
    Flight* slot=nullptr;
    for(auto& f:flights){
        if(f.motion==m){slot=&f;break;}
        if(!slot && !f.motion)slot=&f;
    }
    static unsigned cursor=0;
    if(!slot)slot=&flights[cursor++%flights.size()];
    if(slot->actor!=actor || slot->motion!=m || slot->start!=start)
        *slot={actor,m,start,{}};
    Factors old=slot->scale;
    slot->scale=scale;
    ReleaseSRWLockExclusive(&flightLock);
    return old;
}
using CapFn=float(*)(void*);
CapFn terminal;
PressFn actorState;
PressFn diveState;
std::atomic<ULONGLONG> pullUpUntil{};
void guide::ReleasePilot(void* motion,void* (&others)[std::size(guide::orders)]){
    pullUpUntil=0;
    AcquireSRWLockExclusive(&gestureLock);
    for(auto& g:gestures)if(g.motion && g.used &&
        (g.motion==motion || std::find(std::begin(others),std::end(others),g.motion)!=std::end(others)))
        g.cutLift=true;
    ReleaseSRWLockExclusive(&gestureLock);
}
extern "C" void DiveInputEntry();
// Mark the local wing ready before player control filters forward, not
// in the later physics pass where the first input has already been lost.
extern "C" bool AirTimeDiveInput(void* actor,uint8_t state,void* system,void** motion,void* control=nullptr,void* input=nullptr){
    greeneye::Lease lease;
    bool gliding=diveState(actor,state);
    const auto opts=options.load();
    if(!lease || !gliding || state!=37 || !(opts&1))return gliding;
    auto local=localEntity.load();
    const auto owner=Entity(system);
    const bool mine=local && owner==local;
    if(!motion || !*motion || (!mine && !GuestWing(owner,*motion)))return gliding;
    if(mine && guide::Controls(*motion,control,input)){
        if(!readAt<uint8_t>(*motion,0xe0))motionWrite(motion)[0xe0]=1;
        return gliding;
    }
    // Reuse the game's takeoff gate until the pre-Updraft stick is released.
    bool held=false,pullUp=false;
    if(opts&4){
        int64_t tick=0;
        auto now=control && simulationTime?*simulationTime(system,&tick):0;
        AcquireSRWLockShared(&gestureLock);
        for(auto& g:gestures)if(g.motion==*motion){
            held=g.used && !g.cutLift && g.forward;
            // Apply the native Back axis to the wing rotation system. It
            // drives both flight pitch and the rendered glider transform.
            pullUp=control && g.used && !g.cutLift && now>=g.firstLift &&
                   now-g.firstLift<1000000000LL && !(input && !g.forward && readAt<float>(input,0x2c4)>.24f);
            break;
        }
        ReleaseSRWLockShared(&gestureLock);
    }
    if(pullUp){
        const auto until=CameraMillis()+65;
        if(mine)pullUpUntil=until;
        else{
            AcquireSRWLockExclusive(&gestureLock);
            for(auto& g:gestures)if(g.motion==*motion && g.owner==owner){g.pullUntil=until;break;}
            ReleaseSRWLockExclusive(&gestureLock);
        }
        constexpr float climb=-1.f;
        memcpy(static_cast<Bytes>(control)+0x194,&climb,4);
    }
    if((held || !(opts&deliberateForward)) && readAt<uint8_t>(*motion,0xe0)!=!held)
        motionWrite(motion)[0xe0]=!held; // isGliderForwardInputDeliberate
    return gliding;
}
// gravity_apply_velocity_actor applies a separate vertical limit after gliding.
// Match the most recent glide step for this actor, never ordinary falling.
float GlideCap(void* actor){
    greeneye::Lease lease;
    float cap=terminal(actor);
    if(!lease || cap!=20.f || !(options.load()&1) || !actorState(actor,37))return cap;
    AcquireSRWLockShared(&flightLock);
    for(auto& f:flights)if(f.actor==actor){cap*=f.scale.descent;break;}
    ReleaseSRWLockShared(&flightLock);
    return cap;
}
extern std::atomic<uint32_t> localEntity;
uint32_t Entity(void* system);
// Only the glider rotation branch reads this view. The flight physics
// lookup continues to use the unmodified item, including its drag and lift.
struct SteeringView {
    uint8_t prefix[0x4d4];
    float yaw,pitch,roll;
};
static_assert(offsetof(SteeringView,roll)==0x4dc);
using SteeringLookup=const SteeringView*(*)(uint32_t,void*);
SteeringLookup steeringLookup;
extern "C" void SteeringEntry();
extern "C" const SteeringView* AirTimeSteering(uint32_t id,void* registry,void* system,void* input,void* control=nullptr){
    greeneye::Lease lease;
    auto original=steeringLookup(id,registry);
    if(!lease || !original || !input || !(options.load()&1))return original;
    const auto local=localEntity.load();
    const auto owner=Entity(system);
    const bool mine=local && owner==local;
    ULONGLONG until=mine?pullUpUntil.load():0;
    if(!mine && !GuestWing(owner,nullptr,&until))return original;
    float back=readAt<float>(input,0x2c4);
    if(mine)guide::Rates(original->yaw,original->pitch);
    const bool guiding=mine && guide::locked;
    float gain=TurnMultiplier(back,guiding || (mine && menu::brakeHeld.load()),brakePercent.load());
    bool rising=control && (options.load()&4) && CameraMillis()<until &&
                readAt<float>(control,0x194)<=-.99f;
    // Yaw controls both the input response and the native wind-induced
    // rotation. Keep pitch and bank live, releasing yaw on the first steer.
    bool holdYaw=control && !airCurrents && !guiding &&
        std::abs(readAt<float>(input,0x2c0))<.05f;
    if(gain==1.f && !rising && !holdYaw)return original;
    // One short-lived view per worker. Never modify the shared item.
    alignas(16) static thread_local SteeringView view;
    memcpy(&view,original,sizeof view);
    view.yaw=holdYaw?0.f:view.yaw*gain;
    // Let the real wing swing from full dive to the native upward stop
    // during the boost. The angle clamp and bank remain the game's.
    if(rising)view.pitch=(std::max)(view.pitch,175.f);
    return &view;
}
void Glide(void** row,void* arg){
    greeneye::Lease lease;
    auto m=static_cast<Bytes>(row[0xf8/8]);
    if(!lease || !m || m[89]!=4 || !row[0x158/8] || !row[0x50/8])return glide(row,arg);
    const auto local=localEntity.load();
    const auto owner=Entity(row[0]);
    const bool mine=local && owner==local;
    const bool player=mine || GuestWing(owner,m);
    // Physical shortcuts belong to this PC. A guest supplies Sprint
    // through the game's own input row, never the host's keyboard or pad.
    const auto& layout=air_layout::R;
    const bool nativeSprint=layout.sprintMask && row[0x50/8] &&
        (readAt<uint64_t>(row[0x50/8],layout.digitalInput)&layout.sprintMask)!=0;
    const bool sprint=(mine && menu::boostHeld.load()) || nativeSprint;
    const auto flight=readAt<int64_t>(m,160);
    int64_t tick=0;
    const auto now=(mine && (options.load()&1)) || (options.load()&4) ? *simulationTime(row[0],&tick) : 0;
    bool plunge=false,climbing=false;
    bool guiding=mine && (options.load()&1) && row[4] && guide::Tick(m,row[4],readAt<guide::Point>(row[0x158/8],0),plunge,climbing,now,(m[248]&64)!=0);
    if(guiding || (sprint && (options.load()&1) && mine))
        sprintSample.store(GetTickCount64());
    // Arm before the native glide can fold the wing or request a roll,
    // including level approaches with no sprint or descent.
    const unsigned landingOpts=options.load();
    if(mine && (landingOpts&0x20000020u)){
        const auto stamp=GetTickCount64();
        bool boosted=sprint || (guiding && plunge);
        AcquireSRWLockExclusive(&impactLock);
        if(!tricks::lastGlide || stamp-tricks::lastGlide>120)impact.ResumeGlide();
        if(boosted)impact.lastBoost=stamp;
        if(boosted && (landingOpts&32))impact.SprintGlide(stamp);
        else if((landingOpts&0x20000000u) && !impact.SprintContact(stamp) && !impact.terminal)
            impact.ArmStop(stamp);
        ReleaseSRWLockExclusive(&impactLock);
    }
    float speed=(guiding?plunge:sprint) ? ((options.load()>>8)&255)*0.1f : 1.f;
    bool lifting=false,arc=false;
    float lift=0;
    const unsigned opts=options.load();

    int forward=-1;
    if(player && (opts&1)){
        float axis=readAt<float>(row[0x50/8],0x2c4);
        forward=guiding?!climbing:axis>.24f;
        // Track raw release even while the native pitch gate is closed.
    }
    if(opts&4){
        lift=Lift(m,now,&lifting,forward,&arc,guiding);
        if(lift>0 && row[4])lift=BoundedLift(lift,readAt<int64_t>(row[4],8)/units);
    }
    // A world streaming stall can suspend position updates even when the
    // velocity is correct. Never feed that pause back into the multiplier.
    float descent=lifting?1.f:speed;
    Factors old=Previous(row[0x68/8],m,flight,{speed,descent});
#ifdef AIR_TEST
    auto incoming=static_cast<float*>(row[0x158/8]);
    float vin=std::hypot(incoming[0],incoming[2]);
#endif
    auto scale=[&](float horizontal,float down){
        if(horizontal==1 && down==1)return;
        float* v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        v[0]*=horizontal;
        if(v[1]<0)v[1]*=down;
        v[2]*=horizontal;
    };
    if(old.trick){
        auto v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        if(std::hypot(v[0]-old.after.x,v[2]-old.after.z)<1.f){
            v[0]=old.before.x;v[2]=old.before.z;
        }
        if(std::abs(v[1]-old.after.y)<1.f)v[1]+=old.before.y-old.after.y;
    }
    // Undo only our contribution before the next native step, including
    // when a dive starts or the slider changes. Never divide by the setting.
    if(old.sinkDelta && readAt<float>(row[0x158/8],4)<=.5f)
        reinterpret_cast<float*>(velocityWrite(row+0x158/8))[1]-=old.sinkDelta;
    scale(1/old.horizontal,1/old.descent);
    // After a prediction replay the incoming row can already carry a
    // sprint multiplier. Never save that boosted speed as a cruise floor.
    const float factor=(std::max)(speed,old.horizontal);
    if(factor>1){
        auto v=static_cast<float*>(row[0x158/8]);
        float magnitude=std::hypot(v[0],v[2]);
        if(magnitude>26.f){
            float base=RecoverCruise(magnitude,factor);
            scale(base/magnitude,1.f);
        }
        old.cruise=RecoverCruise(old.cruise,factor);
    }
    // The previous frame removed horizontal travel from the rendered dive.
    // Restore the wing's own steering vector for physics so it can pull out
    // even after a completely vertical descent.
    if(old.diving){
        auto v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        if(v[1]<0 || old.boosted){
            v[0]=old.x;
            v[2]=old.z;
        }
    }
    // Keep the boost out of the wing's steering calculation. Prediction
    // can replay an earlier, stronger impulse on the downslope of the arc.
    const bool cruising=speed>1.f;
    const bool protect=old.boosted || lift>0 || cruising;
    float x=0,z=0,cruise=0;
    if(protect){
        auto v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        if(old.boosted && v[1]>0)v[1]=old.baseY;
        x=v[0]; z=v[2];
        if(old.boosted && x*x+z*z>0.01f && x*old.x+z*old.z<0){
            v[0]=x=old.x;
            v[2]=z=old.z;
        }
        // Carry momentum for the whole hold, including the transition out
        // of Updraft. Do not keep a speed from before a stop or landing.
        if(cruising && x*x+z*z>0.01f){
            float entry=std::hypot(x,z);
            cruise=old.cruise>0 ? old.cruise : entry;
            // Let a slow takeoff build toward normal glide speed. A fast
            // dive or a prediction spike must not become a new speed floor.
            if(!lifting && !old.boosted)
                cruise=(std::max)(cruise,(std::min)(18.f,entry));
        }
    }
    glide(row,arg);
    if(protect){
        auto v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        // Reject a single-step reversal or surge while still moving.
        // Keep normal turns and let collisions stop the glider.
        float dx=v[0]-x,dz=v[2]-z;
        if((old.boosted || lift>0 || (lifting && cruising)) &&
           x*x+z*z>0.01f && v[0]*v[0]+v[2]*v[2]>0.01f &&
           (v[0]*x+v[2]*z<0 || dx*dx+dz*dz>9.f)){
            v[0]=x; v[2]=z;
        }
        // The wing can bleed forward speed even with Sprint held.
        // Preserve steering direction and respect a stop against terrain.
        if(cruise>0){
            float current=std::hypot(v[0],v[2]);
            if(current<=0.1f)cruise=0;
            // Pitching down trades forward speed for descent. Release the
            // cruise floor progressively before the vertical part of a dive.
            float floor=cruise*std::clamp((v[1]+15.f)/6.f,0.f,1.f);
            if(current<floor){
                v[0]*=floor/current;
                v[2]*=floor/current;
            }
        }
    }
    // Native Updraft supplies its rise separately from wing velocity.
    // Discard dive speed during the boost, retaining normal glide sink.
    if(player && arc && readAt<float>(row[0x158/8],4)<-4.f)
        reinterpret_cast<float*>(velocityWrite(row+0x158/8))[1]=-4.f;
    auto native=static_cast<float*>(row[0x158/8]);
    if(cruising){
        float magnitude=std::hypot(native[0],native[2]);
        if(magnitude>26.f){
            scale(RecoverCruise(magnitude,speed)/magnitude,1.f);
            native=static_cast<float*>(row[0x158/8]);
        }
    }
    float travel=(options.load()&1) && native[1]<-9.f ?
        DiveTravel(-native[1],std::hypot(native[0],native[2])) : 1.f;
    const bool shallow=native[1]>-9.f;
    scale(speed,descent);
    float delta=0;
    const int sink=sinkPercent.load();
    if(sink!=100 && player && (opts&1) && !guiding && !lifting && !lift && travel==1 &&
       shallow){
        // Back is a pull-up, including diagonal turns. At zero descent
        // retain altitude hold once the wing has recovered from a dive.
        float axis=readAt<float>(row[0x50/8],0x2c4);
        if(std::abs(axis)<.15f || (sink==0 && axis<=-.15f)){
            float pitch=row[4]?guide::ReadWing(row[4]).pitch:0.f;
            delta=SinkCorrection(readAt<float>(row[0x158/8],4),pitch,sink);
        }
    }
    if(lift>0 || cruise>0 || travel<1 || delta){
        float* v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        float baseY=v[1];
        bool added=lift>0 && lift-4.f>baseY;
        if(added)v[1]=lift-4.f;
        if(delta)v[1]+=delta;
        if(added || cruise>0 || travel<1 || delta){
            AcquireSRWLockExclusive(&flightLock);
            for(auto& f:flights)if(f.motion==m && f.actor==row[0x68/8]){
                f.scale.sinkDelta=delta;
                f.scale.cruise=cruise;
                f.scale.boosted=added;
                f.scale.diving=travel<1;
                f.scale.x=v[0]/speed;
                f.scale.z=v[2]/speed;
                f.scale.baseY=baseY;
                break;
            }
            ReleaseSRWLockExclusive(&flightLock);
            v[0]*=travel;
            v[2]*=travel;
        }
    }
    if(row[4] && player){
        auto v=static_cast<float*>(row[0x158/8]);
        bool diveLoop=false;
        if(opts&1){
            bool dive=v[1]<-10.f*speed;
            float pace=(speed>1 || dive)?std::hypot(v[0],v[1],v[2]):0.f;
            auto wing=guide::ReadWing(row[4]);
            auto move=mine?tricks::Update(now,readAt<float>(row[0x50/8],0x2c0),guiding || arc || !tricks::drawWing || !submitPose,pace,dive,
                {v[0],v[1],v[2]}, {wing.hx,0,wing.hz},speed==1.f):tricks::Move{};
            diveLoop=move.active && move.diving;
            // Track each prediction row independently. Leave vertical speed
            // and pitch to the game and the descent slider.
            static std::array<StraightFlight,std::size(flights)> courses{};
            static std::array<int64_t,std::size(flights)> courseTimes{};
            float vx=v[0],vz=v[2];
            bool steady=(!mine || (menu::flightHud && !glide_travel::Casting())) && !airCurrents && !guiding && !move.active && !lifting && !arc &&
                shallow && std::abs(readAt<float>(row[0x50/8],0x2c0))<.05f &&
                std::abs(readAt<float>(row[0x50/8],0x2c4))<.05f;
            bool correct=false;
            AcquireSRWLockExclusive(&flightLock);
            for(auto& f:flights)if(f.motion==m && f.actor==row[0x68/8]){
                auto index=&f-flights.data();
                auto& course=courses[index];
                if(courseTimes[index]!=flight)course={};
                courseTimes[index]=flight;
                correct=course.Correct(steady,vx,vz,wing.hx,wing.hz);
                break;
            }
            ReleaseSRWLockExclusive(&flightLock);
            if(correct){
                v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
                v[0]=vx;v[2]=vz;
            }
            if(move.active){
                auto heading=flypose::Unit({wing.hx,0,wing.hz});
                flypose::V3 before{v[0],v[1],v[2]};
                auto after=move.Path(before,heading);
                AcquireSRWLockExclusive(&flightLock);
                for(auto& f:flights)if(f.motion==m && f.actor==row[0x68/8]){
                    f.scale.trick=true;f.scale.before=before;f.scale.after=after;
                    break;
                }
                ReleaseSRWLockExclusive(&flightLock);
                v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
                v[0]=after.x;v[1]=after.y;v[2]=after.z;
            }
        }
#ifdef AIR_DEDICATED_TRACE
        static std::atomic<ULONGLONG> nextSample{0};
        auto sample=GetTickCount64();
        if(sample>=nextSample || old.horizontal!=speed){
            nextSample=sample+500;
            Log("Player %u sprint=%d scale=%.1f speed=%.2f vertical=%.2f altitude=%.2f",owner,sprint,speed,std::hypot(v[0],v[2]),v[1],readAt<int64_t>(row[4],8)/units);
        }
#endif
        if(mine)TrackGlider(row[4],v,speed,diveLoop);
    }
#ifdef AIR_TEST
    static thread_local unsigned samples=0;
    if(old.horizontal!=speed || samples++%6==0){
        auto v=static_cast<float*>(row[0x158/8]);
        int64_t t=0;
        Log("airtrace %p %lld %d%d%d %.1f %.1f %.1f %.1f %.1f %.2f %.2f %.2f",m,*simulationTime(row[0],&t)/1000000,int(menu::boostHeld.load()),int(nativeSprint),int(GetAsyncKeyState(VK_SHIFT)<0),speed,vin,v[0],v[1],v[2],readAt<int64_t>(row[4],0)/4294967296.,readAt<int64_t>(row[4],8)/4294967296.,readAt<int64_t>(row[4],16)/4294967296.);
    }
#endif
}
// The glide mover is skipped on cancel. Consume the previous glide state
// once, before integration, even if the user paused Air Time mid-boost.
void EndGlide(void** row){
    auto m=static_cast<Bytes>(row[0xf8/8]);
    auto actor=row[0x68/8];
    if(!m || !actor || m[89]==4)return;
    if(m[89]==0 && tricks::lastGlide && localEntity.load() && Entity(row[0])==localEntity.load())
        tricks::Ground(GetTickCount64());
    if(guide::wingUntil && localEntity.load() && Entity(row[0])==localEntity.load()){
        if(guide::locked){
            AcquireSRWLockShared(&guide::mutex);
            auto p=guide::latest.p,t=guide::goal.p;
            ReleaseSRWLockShared(&guide::mutex);
            Log("Guided glide ended mode %u range %.1f height %.1f",unsigned(m[89]),std::hypot(p.x-t.x,p.z-t.z),p.y-t.y);
        }
        guide::wingUntil=0;
        guide::activeUntil=0;
        guide::Cancel();
    }
    Factors last{};
    AcquireSRWLockExclusive(&flightLock);
    for(auto& f:flights)if(f.motion==m && f.actor==actor){
        last=f.scale;
        f={};
        break;
    }
    ReleaseSRWLockExclusive(&flightLock);
    auto velocity=row[0x158/8];
    if(!last.boosted || !velocity || m[89]!=2)return;
    float y=readAt<float>(velocity,4);
    // Preserve a fresh jump or a collision that already stopped the boost.
    float keep=std::clamp(last.baseY,0.f,12.f);
    if(y>12.f){
        auto v=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        v[1]=keep;
        Log("Updraft cancelled: vertical speed %.1f -> %.1f",y,keep);
    }
}
// Prediction and host simulation have separate motion rows. Remember descent
// per row so a jump on the way up keeps the game's usual diminishing impulse.
struct FallSample {
    const void* motion=nullptr;
    int64_t fallingAt=0;
    bool Launch(const void* m,int64_t tick,int64_t last,int count,float vy){
        if(motion!=m){motion=m;fallingAt=0;}
        if(tick!=last || !tick || count<2){
            if(vy<0)fallingAt=tick;
            return false;
        }
        return vy<10.f && (vy<=0 || (fallingAt && tick>fallingAt && tick-fallingAt<=34000000));
    }
};
void JumpFromFall(void** row){
    auto m=static_cast<Bytes>(row[0xf8/8]);
    auto v=row[0x158/8];
    auto local=localEntity.load();
    if(!m || !v || m[89]!=2 || !(options.load()&2) || !local || Entity(row[0])!=local)return;
    int64_t tick=0;
    simulationTime(row[0],&tick);
    static SRWLOCK lock=SRWLOCK_INIT;
    static FallSample samples[8];
    static unsigned next=0;
    AcquireSRWLockExclusive(&lock);
    FallSample* slot=nullptr;
    for(auto& sample:samples)if(sample.motion==m){slot=&sample;break;}
    if(!slot)slot=&samples[next++%8];
    bool launch=slot->Launch(m,tick,readAt<int64_t>(m,184),m[341],readAt<float>(v,4));
    ReleaseSRWLockExclusive(&lock);
    if(launch)reinterpret_cast<float*>(velocityWrite(row+0x158/8))[1]=10.f;
}
void FinishMovement(void** row,void* arg){
    greeneye::Lease lease;
    bool hovering=lease && row && glide_travel::Hover(row);
    bool brace=lease && row && !hovering && ObserveLanding(row);
    if(lease && row)EndGlide(row);
    if(hovering){
        if(auto v=velocityWrite(row+0x158/8))memset(v,0,3*sizeof(float));
    }else if(lease && row)JumpFromFall(row);
    finishMovement(row,arg);
    if(brace){
        auto velocity=reinterpret_cast<float*>(velocityWrite(row+0x158/8));
        velocity[0]=velocity[2]=0.f;
    }
}
Iterator fallFirst,fallMore;
// Only player locomotion rows seen in the action sequence system qualify.
// Let the game do its usual landing bookkeeping with a zero damage fraction.
bool PlayerMotion(void* m){
    if(!m)return false;
    AcquireSRWLockShared(&gestureLock);
    bool found=false;
    for(auto& slot:gestures)if(slot.motion==m){found=true;break;}
    ReleaseSRWLockShared(&gestureLock);
    return found;
}
template<Iterator* next>bool Landing(void* sys,void** row,size_t n){
    greeneye::Lease lease;
    bool ok=(*next)(sys,row,n);
    if(ok && lease && n==0xc8 && (options.load()&16) && row[10] &&
       readAt<float>(row[10],12)>0 && PlayerMotion(row[3])){
#ifdef AIR_TEST
        Log("Fall damage suppressed %.3f",readAt<float>(row[10],12));
#endif
        float zero=0;
        memcpy(motionWrite(row+10)+12,&zero,4);
    }
    return ok;
}
using ViewFn=void*(*)(void*,Bytes,void*,void*);
ViewFn view,orbitView;
void* OrbitCamera(void* out,Bytes cam,void* a,void* b){
    greeneye::Lease lease;
    void* r=orbitView(out,cam,a,b);
    if(lease && out && cam && (options.load()&1))FollowGlider<0>(out,readAt<float>(cam,0x14a4));
    return r;
}
void* Camera(void* out,Bytes cam,void* a,void* b){
    greeneye::Lease lease;
    void* r=view(out,cam,a,b);
    if(lease && out && cam && (options.load()&1))FollowGlider<1>(out,readAt<float>(cam,0x14a4));
#ifdef AIR_TEST
    static thread_local unsigned n;
    if(lease && out && cam && ++n%5==0){
        Log("lens %.3f %.3f %.3f %.4f %.4f %.4f %.4f %.3f %.3f %.3f",readAt<int64_t>(out,0)/4294967296.,readAt<int64_t>(out,8)/4294967296.,readAt<int64_t>(out,16)/4294967296.,readAt<float>(out,24),readAt<float>(out,28),readAt<float>(out,32),readAt<float>(out,36),readAt<float>(cam,0x14a4),readAt<float>(cam,0x1558),readAt<float>(cam,0x155c));
    }
#endif
    return r;
}
bool Install(const GreeneyeHost* h){
    layout::Table table(layout::GameSource(h,[](const char* line){Log("%s",line);}),"Air Time flight");
    air_layout::Resolve(table);
    table.Report();
    const auto& L=air_layout::R;
    Log("Sprint mask %llx at PlayerInput +%zx",L.sprintMask,L.digitalInput);
    if(!table.On("core"))return false;
    ownerOf=OwnerFn(L.ownerOf);
#ifndef AIR_DEDICATED
    if(table.On("target")){
        guide::ray=reinterpret_cast<guide::Ray>(L.ray);
        guide::objectRay=reinterpret_cast<guide::PhysicsRay>(L.objectRay);
    }
    Log("Guided dive object checks %s",guide::objectRay?"active":"unavailable");
    Log("Guided dive terrain %s",guide::ray?"active":"unavailable");
    if(table.On("camera"))
        view=ViewFn(h->redirectCall(L.view,(void*)&Camera));
    if(view)
        orbitView=ViewFn(h->redirectCall(L.orbitView,(void*)&OrbitCamera));
    if(table.On("tricks"))
        tricks::drawWing=tricks::Draw(h->redirectCall(L.drawWing,(void*)&tricks::Wing));
    Log("Glider aerobatics %s",tricks::drawWing?"active":"unavailable");
    Log("Glide camera %s",orbitView?"active":view?"draw only":"unavailable");
    if(table.On("pose")){
        submitPose=PoseFn(h->redirectCall(L.submitPose,(void*)&PoseEntry));
    }
#endif
    if(table.On("turn"))
        steeringLookup=SteeringLookup(h->redirectCall(L.steeringLookup,(void*)&SteeringEntry));
    if(table.On("dive"))
        diveState=PressFn(h->redirectCall(L.diveState,(void*)&DiveInputEntry));
    if(!diveState)guide::ray=nullptr;
    if(guide::ray && table.On("target")){
        guide::playFx=guide::PlayFx(L.playFx);
        guide::moveFx=guide::MoveFx(L.moveFx);
        guide::stopFx=guide::StopFx(L.stopFx);
        guide::findFx=guide::FindFx(L.findFx);
        if(h->keep)if(auto saved=h->keep("air-time.cursor.1",sizeof(guide::Cursor)))
            guide::cursor=static_cast<guide::Cursor*>(saved);
        if(h->keep)if(auto saved=h->keep("air-time.spray.1",sizeof(guide::Spray)))
            guide::spray=static_cast<guide::Spray*>(saved);
        guide::updateFx=guide::UpdateFx(h->redirectCall(L.updateFx,(void*)&guide::CursorUpdate));
        guide::nativeReady=guide::updateFx!=nullptr;
    }
    Log("Native mining cursor %s",guide::nativeReady?"active":"unavailable");
    if(table.On("impulse")){
        impulseFirst=Iterator(h->redirectCall(L.impulseFirst,(void*)&ApplyImpulse<&impulseFirst>));
        impulseMore=Iterator(h->redirectCall(L.impulseMore,(void*)&ApplyImpulse<&impulseMore>));
    }
    Log("Updraft dive %s",impulseFirst && impulseMore?"active":"unavailable");
    Log("Forward dive input %s",diveState?"active":"vanilla only");
    Log("Tight turns %s",steeringLookup?"active":"unavailable");
    // Preserve the camera decision and any other mod on this call chain.
    if(submitPose && table.On("gear"))
        equipmentVisibility=EquipmentFn(h->redirectCall(L.equipmentVisibility,(void*)&LandingEquipment));
    Log("Soft landing equipment visibility %s",equipmentVisibility?"ready":"unavailable");
    Log("Hero landing pose %s",submitPose?"ready":"unavailable");
    if(table.On("resources")){
        lookup=Lookup(L.lookup);
        change=Change(L.change);
        attributeWrite=Access(L.attributeWrite);
    }
    motionWrite=Access(L.motionWrite);
    velocityWrite=Access(L.velocityWrite);
    simulationTime=TimeFn(L.simulationTime);
    startSkill=StartSkill(h->redirectCall(L.startSkill,(void*)&StartUpdraft));
    rollA=StartRoll(h->redirectCall(L.rollA,(void*)&GlideRoll<&rollA>));
    rollB=StartRoll(h->redirectCall(L.rollB,(void*)&GlideRoll<&rollB>));
    canJump=PressFn(h->redirectCall(L.canJump,(void*)&CanUpdraft));
    jumpPressed=PressFn(h->redirectCall(L.jumpPressed,(void*)&Press<&jumpPressed,Action::Jump>));
    glidePressed=PressFn(h->redirectCall(L.glidePressed,(void*)&Press<&glidePressed,Action::Glide>));
    actorState=PressFn(L.actorState);
    terminal=CapFn(h->redirectCall(L.terminal,(void*)&GlideCap));
    fallFirst=Iterator(h->redirectCall(L.fallFirst,(void*)&Landing<&fallFirst>));
    fallMore=Iterator(h->redirectCall(L.fallMore,(void*)&Landing<&fallMore>));
    first=Iterator(h->redirectCall(L.first,(void*)&Walk<&first>));
    more=Iterator(h->redirectCall(L.more,(void*)&Walk<&more>));
    if(table.On("airJump"))
        jumpSkill=SkillQuery(h->redirectCall(L.jumpSkill,(void*)&HasAirJump));
    Log("Unlearned double jump %s",jumpSkill?"ready":"unavailable");
    jump=JumpFn(h->redirectCall(L.jump,(void*)&Jump));
    glide=Mover(h->redirectCall(L.glide,(void*)&Glide));
    finishMovement=Mover(h->redirectCall(L.finishMovement,(void*)&FinishMovement));
#ifndef AIR_DEDICATED
    if(table.On("tips")){
        menu::divider=menu::DividerFn(L.divider);
        menu::cancelTip=menu::ActionTip(h->redirectCall(L.cancelTip,(void*)&menu::GlideTip));
    }
    if(table.On("bar"))
        menu::barOffset=0x33fc2;
    Log("Glide HUD native tips %d bar %d",int(menu::cancelTip!=nullptr),int(menu::barOffset!=0));
    if(table.On("height"))
        zoneTick=ZoneTick(h->redirectCall(L.zoneTick,(void*)&HeightTick));
    Log("Height warning %s",zoneTick?"ready":"unavailable");
    if(table.On("travel") && first && more)glide_travel::Install(h,L);
    Log("Glide travel %s",glide_travel::ready?"ready":"unavailable");
#endif
    return startSkill && rollA && rollB && finishMovement && terminal && fallFirst && fallMore && canJump && jumpPressed && glidePressed && first && more && jump && glide;
}
}
GREENEYE_MOD_START {
#ifdef AIR_DEDICATED
    constexpr auto expectedSide=kGreeneyeServer;
#else
    constexpr auto expectedSide=kGreeneyeClient;
#endif
    if(!greeneye::HostHasHooks(host)||host->side!=expectedSide||!host->modDir)return false;
    greeneye::UseHost(host);
    if(!greeneye::ClaimProcess(L"AirTime",host))return false;
    kiln_controls::Storage(host->modDir,"air-time");
    kiln_controls::Import(L"air-time.ini");
    g_ini=kiln_controls::saves+L"air-time.ini";
    LoadSettings();
#ifdef AIR_DEDICATED
    if(!Install(host))return false;
    Log("Dedicated server ready. Speed %d tenths, descent %d%%, lift %d tenths, repeat %d",g_settings.speed,g_settings.sink,g_settings.power,g_settings[2]);
    return true;
#else
    if(host->keep)if(auto saved=host->keep("air-time.reactions.1",sizeof(tricks::Reactions)))
        tricks::reactions=static_cast<tricks::Reactions*>(saved);
    Log("Air sounds %s, Master x Game %.3f",airburst::Init(host)?"ready":"unavailable",airburst::GameGain());
    if(host->keep){
        retained=static_cast<FlightSnapshot*>(host->keep("air-time.flight.4",sizeof(FlightSnapshot)));
        RestoreFlight();
    }
    if(!Install(host)){Log("Unsupported game build or unavailable hook");return false;}
    layout::Table table(layout::GameSource(host,[](const char* line){Log("%s",line);}),"Air Time");
    rad_layout::Resolve(table);
    greeneye::hints::Init(host);
    if(!menu::Init(host))Log("Settings available via air-time.ini only");
    Log("Air Time active");
    return true;
#endif
}

GREENEYE_MOD_HOT {
    static const GreeneyeHot api{sizeof(GreeneyeHot),
        [](){g_off=true;menu::Shutdown();return true;},
        [](){SaveFlight();return true;},[](){g_off=false;}};
    return &api;
}

