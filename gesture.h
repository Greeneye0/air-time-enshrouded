using PressFn=bool(*)(void*,uint8_t);
using TimeFn=int64_t*(*)(void*,int64_t*);
PressFn jumpPressed,glidePressed;
TimeFn simulationTime;
struct InputRoute {void* input;Action action;bool repeat=false,automatic=false,recover=false;};
thread_local InputRoute route{};
struct GestureSlot {void* input;void* motion;Gesture gesture;bool used=false;bool held=false;bool forward=false,cutLift=false;int64_t lift=0,firstLift=0;uint32_t owner=0;};
std::array<GestureSlot,128> gestures{};
SRWLOCK gestureLock=SRWLOCK_INIT;
void Route(void** row,uint32_t owner=0){
    auto input=row[0x2f8/8];
    auto m=static_cast<Bytes>(row[0x238/8]);
    if(!input || !m)return;
    const auto opts=options.load();
    bool eligible=Repeat(opts,m[89],m[341]);
    // A shared key produces both logical actions on the same press. Separate
    // binds go straight through. Never consume or rewrite the game's input.
    bool pressed=(opts&2) && m[89]==2 && jumpPressed(input,32) && glidePressed(input,37);
    bool down=(readAt<uint64_t>(input,8)&(1ull<<32))!=0;
    int64_t time=0;
    if(eligible || m[89]==4)time=*simulationTime(row[0],&time);
    AcquireSRWLockExclusive(&gestureLock);
    GestureSlot* slot=nullptr;
    for(auto& entry:gestures){
        if(entry.motion==m){slot=&entry;break;}
        if(!entry.input && !slot)slot=&entry;
    }
    static unsigned next=0;
    if(!slot)slot=&gestures[next++%gestures.size()];
    if(slot->motion!=m)*slot={input,m,{}};
    // The game can replace an input buffer without starting a new glide.
    slot->input=input;
    slot->owner=owner;
    // A real glide ends this jump chain. Until touchdown a new shared
    // press redeploys on its first frame, even if the jump count changed.
    auto& gesture=slot->gesture;
    if(m[89]==4 && (opts&2)){
        gesture.phase=Gesture::WingUsed;
        gesture.since=0;
        route={input,Action::Native};
    }else if(m[89]==2 && (opts&2) && gesture.phase==Gesture::WingUsed){
        route={input,pressed?Action::Glide:Action::Native};
    }else{
        route={input,gesture.Tick(eligible,pressed,down,time,readAt<int64_t>(m,184),glideHoldMs.load())};
    }
    // Keep native timing on repeats and only recover the Jump selector
    // for a new local press when its original check refuses the action.
    if(m[89]!=4 || !(opts&4)){
        slot->used=slot->held=slot->forward=slot->cutLift=false;
        slot->lift=slot->firstLift=0;
    }else{
        bool automatic=guide::AutoAction(m,time,(m[248]&64)!=0,down,
            !slot->used || time-slot->firstLift>=1000000000LL);
        if(automatic){
            route.automatic=true;
            if(!(m[248]&64)){
                route.action=Action::Jump;
                route.repeat=slot->used;
            }
        }
        if(m[248]&64){
            slot->used=true;
            slot->firstLift=time;
            slot->cutLift=false;
            slot->lift=0;
        }
        // The native Jump selector can already be spent when joining a
        // glide in progress. Only retry a real, newly pressed local Jump.
        if(!slot->used && down && !slot->held && jumpPressed(input,32) && localEntity &&
           Entity(row[0])==localEntity.load())route.recover=true;
        if(slot->used && down){
            route.action=Action::Wait;
            if(!slot->held && !(m[248]&64) && jumpPressed(input,32) &&
               time-slot->firstLift>=1000000000 && (!slot->lift || time-slot->lift>=1000000000)){
                slot->lift=time;
                route.action=Action::Jump;
                route.repeat=true;
            }
        }
        slot->held=down;
    }
    ReleaseSRWLockExclusive(&gestureLock);
}
PressFn canJump;
bool CanUpdraft(void* actor,uint8_t ability){
    greeneye::Lease lease;
    if(canJump(actor,ability))return true;
    if(!lease || ability!=9)return false;
    if(route.recover && (options.load()&5)==5){
        route.repeat=true;
    }
    return route.repeat;
}
template<PressFn* original,Action wanted>
bool Press(void* input,uint8_t type){
    greeneye::Lease lease;
    if(lease && route.input==input && route.action!=Action::Native)return route.action==wanted;
    return (*original)(input,type);
}

// A one-second arc with zero extra thrust at both ends.
float Lift(void* motion,int64_t now,bool* lifting=nullptr,int forward=-1,bool* arc=nullptr){
    int64_t start=0;

    AcquireSRWLockExclusive(&gestureLock);
    for(auto& g:gestures)if(g.motion==motion){
        // Only a new forward press interrupts the one-second arc. Holding W
        // still permits Updraft from a dive. Preserve the native cooldown.
        if(forward>=0){
            if(forward && g.used && now>g.firstLift &&
               (!g.forward || guide::locked))g.cutLift=true;
            g.forward=forward!=0;
        }
        if(g.used && !g.cutLift)start=g.firstLift;
        break;
    }
    ReleaseSRWLockExclusive(&gestureLock);
    // The first Updraft moves the actor through animation for about two seconds,
    // even while the physics velocity still points down.
    if(lifting)*lifting=start && now>=start && now-start<2200000000LL;
    if(arc)*arc=start && now>=start && now-start<1000000000LL;
    if(!start || now<start || now-start>=1000000000)return 0;
    float t=float(now-start)*1e-9f;
    float extra=float((options.load()>>16)&0x1ff)*0.1f;
    // Native lift is already supplied by the animation on every use.
    return 64.f*t*(1-t)*extra;
}
