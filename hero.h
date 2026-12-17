#pragma once
// Two simulation rows can report the same touchdown. Arm from a recent
// sprint or downward glide and consume it once at ground contact.
namespace guide {bool Arriving(void* motion,double x,double y,double z);}
struct Impact {
    static constexpr uint64_t holdMs=2500, fadeMs=160;
    uint64_t armed=0,start=0,released=0;
    double x=0,y=0,z=0;
    unsigned serial=0;
    uint8_t voxel=0;
    bool grounded=false,soundPending=false;
    bool TakeSound(uint64_t now){
        bool play=soundPending && start && now-start<=300;
        soundPending=false;
        return play;
    }
    uint64_t terminal=0,sprintAt=0,lastBoost=0;
    void SprintGlide(uint64_t now){
        sprintAt=armed=now;
        pending=0;
    }
    bool SprintContact(uint64_t now) const {
        return sprintAt && now>=sprintAt && now-sprintAt<=240;
    }
    unsigned style=0,pending=0; // 0 hero, 1 balance
    uint64_t Duration() const {return style?1380:holdMs;}
    void ArmStop(uint64_t now){
        armed=now;
        pending=1;
    }
    bool RecentContact(uint64_t now) const {
        return armed && now>=armed && now-armed<=((terminal || pending)?320:160);
    }
    bool SuppressRoll(uint64_t now,unsigned opts) const {
        if(SprintContact(now) && (opts&32))return true;
        if(RecentContact(now))return (opts&(pending?0x20000000u:32u))!=0;
        return start && now-start<240 && (opts&(style?0x20000000u:32u));
    }
    // Called only for the local automatic glide roll. It may precede
    // the first observed glide row on a very shallow approach.
    bool BlockGlideRoll(uint64_t now,unsigned opts){
        if(!(opts&0x20000000u))return SuppressRoll(now,opts);
        if(!SuppressRoll(now,opts))ArmStop(now);
        return true;
    }
    bool Brace(uint64_t now) const {
        return grounded && start && now-start<Duration() && !released;
    }
    void ResumeGlide(){
        // A freshly deployed wing shares the equipped-item visibility pass.
        // Retire the previous landing without clearing the next touchdown.
        grounded=false;
        start=released=0;
        soundPending=false;
    }
    bool HideCarried(uint64_t now) const {
        return style!=0 && Brace(now);
    }
    bool Step(uint64_t now,int mode,float vertical,double px,double py,double pz,bool moving=false,unsigned opts=32,bool sprint=false,bool guided=false){
        if(mode==4 && start && now-start>90)ResumeGlide();
        grounded=mode==0;
        if(sprintAt && (!(opts&32) || !SprintContact(now) ||
           (mode==4 && !sprint && now-sprintAt>85) ||
           (mode!=0 && mode!=4 && mode!=1 && (mode!=2 || vertical>0)))){
            sprintAt=0;
            armed=terminal;
        }
        if(terminal && (now-terminal>320 || !(opts&32))){
            terminal=0;
            if(!sprintAt)armed=0;
        }
        if(mode==4){
            if(guided && (opts&32) && vertical<=-16.f)terminal=now;
            if(sprint && (opts&32))SprintGlide(now);
            if(terminal || sprintAt){
                armed=sprintAt?sprintAt:terminal;
                pending=0;
            }else if(opts&0x20000000u){
                ArmStop(now);
            }else if((opts&32) && vertical<=-35.f){
                armed=now;
                pending=0;
            }else if(pending)armed=0;
        }
        // The wing can fold into a short fall before the ground row arrives.
        bool folding=pending && (mode==1 || (mode==2 && vertical<=0)) && RecentContact(now);
        if(mode!=4 && mode!=0 && !terminal && !sprintAt && !folding)armed=0;
        if(start && !released && ((mode!=0 && now-start>90) || (moving && now-start>=(style?150u:280u)) || std::hypot(px-x,pz-z)>10 || std::abs(py-y)>5))
            released=now;
        if(mode!=0 || (!SprintContact(now) && !RecentContact(now)))return false;
        const bool sprintHit=sprintAt!=0;
        lastBoost=sprintAt=terminal=armed=0;
        // Ignore duplicate simulation rows, but allow another sprint touchdown.
        if(!(opts&(pending?0x20000000u:32u)) || (start && now-start<(pending || sprintHit?160:1300)))return false;
        style=pending;
        soundPending=true;
        x=px;y=py;z=pz;start=now;released=0;if(!style)++serial;
        return true;
    }
    float Weight(uint64_t now) const {
        if(!start || now<start || now-start>=Duration()+fadeMs)return 0;
        float enter=std::clamp(float(now-start)/(style?125.f:75.f),0.f,1.f);
        if(released && style && now>=released){
            float entry=std::clamp(float(released-start)/125.f,0.f,1.f);
            float v=entry*std::clamp(1.f-float(now-released)/100.f,0.f,1.f);
            return v*v*(3-2*v);
        }
        auto end=released?(std::min)(released,start+Duration()):start+Duration();
        float w=now<=end?enter:(std::min)(enter,std::clamp(1.f-float(now-end)/float(fadeMs),0.f,1.f));
        return w*w*(3-2*w);
    }
};
SRWLOCK impactLock=SRWLOCK_INIT;
Impact impact{};
std::atomic<uint32_t> localEntity{0};
// This query only affects the local player's linked visual equipment.
using EquipmentFn=uint8_t(*)(void*,uint8_t);
EquipmentFn equipmentVisibility;
// Record visibility decisions separately from the local wing transform.
std::atomic<ULONGLONG> nativeHideAt{},balanceHideAt{},rollSkippedAt{},deployAt{};
uint8_t LandingEquipment(void* camera,uint8_t mode){
    greeneye::Lease lease;
    auto hidden=equipmentVisibility(camera,mode);
    if(lease && hidden)nativeHideAt=GetTickCount64();
    if(!lease || hidden || !localEntity.load() || !(options.load()&0x20000000u))return hidden;
    AcquireSRWLockShared(&impactLock);
    bool hide=impact.HideCarried(GetTickCount64());
    ReleaseSRWLockShared(&impactLock);
    if(hide)balanceHideAt=GetTickCount64();
    return hide?1:hidden;
}
using OwnerFn=uint32_t*(*)(void*,uint32_t*);
OwnerFn ownerOf;
uint32_t Entity(void* system){
    uint32_t id=0;
    if(!system || !ownerOf)return 0;
    __try {return *ownerOf(system,&id);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
void HeroFrame(uint8_t* client,volatile LONG* p){
    uint32_t h=0;
    if(client)Peek(client,air_layout::R.clientHandle-0x1f0,h);
    uint32_t local=h?(h&63)+1:0;
    auto prev=localEntity.exchange(local);

    static uint32_t lastPlayer=0;
    if(local && local!=lastPlayer){tricks::Reset();lastPlayer=local;}
    if(!local && !prev)return;
    AcquireSRWLockExclusive(&impactLock);
    auto opts=options.load();
    if(local!=prev || !(opts&0x20000020u) ||
       (impact.start && !(opts&(impact.style?0x20000000u:32u))))impact={};
    bool sound=impact.TakeSound(GetTickCount64());
    Impact event=impact;
    ReleaseSRWLockExclusive(&impactLock);
    if(sound && greeneye::input::GameHasFocus())airburst::Start(airburst::LandingClip(event.style!=0,event.voxel),true);
    if(!p || event.style || !event.start || GetTickCount64()-event.start>300)return;
    // Publish the sequence last. This unused range is below the key tables.
    if(p[20]==LONG(event.serial) && p[21]==LONG(event.start))return;
    InterlockedExchange(p+20,0);

    p[21]=LONG(event.start);p[22]=LONG(local);
    p[23]=LONG(event.x*1000);p[24]=LONG(event.y*1000);p[25]=LONG(event.z*1000);
    InterlockedExchange(p+20,LONG(event.serial));
}
// locomotion_execution, MovementCollider.results at +0x10.
inline uint8_t ContactVoxel(const uint8_t* collider){
    return collider && collider[0x50] && collider[0x49]?collider[0x40]:0;
}
bool ObserveLanding(void** row){
    auto local=localEntity.load();
    if(!local || !(options.load()&0x20000020u) || !row[4] || !row[0xf8/8] || !row[0x158/8] || Entity(row[0])!=local)return false;
    int mode=static_cast<uint8_t*>(row[0xf8/8])[89];
    float vy=static_cast<float*>(row[0x158/8])[1];
    int64_t p[3];memcpy(p,row[4],sizeof p);
    bool guided=mode==4 && guide::Arriving(row[0xf8/8],p[0]/4294967296.,p[1]/4294967296.,p[2]/4294967296.);
    AcquireSRWLockExclusive(&impactLock);
    auto input=static_cast<uint8_t*>(row[0x98/8]);
    float stick[3]={};
    if(input)memcpy(stick,input+0x198,sizeof stick);
    bool moving=stick[0]*stick[0]+stick[2]*stick[2]>.02f;
    auto now=GetTickCount64();
    bool sprint=impact.lastBoost && now-impact.lastBoost<=85;
    bool hit=impact.Step(now,mode,vy,p[0]/4294967296.,p[1]/4294967296.,p[2]/4294967296.,moving,options.load(),sprint,guided);
    if(hit)impact.voxel=ContactVoxel(static_cast<const uint8_t*>(row[0x40/8]));
    bool brace=impact.Brace(now) || (hit && impact.style);
    bool hero=hit && !impact.style;
    ReleaseSRWLockExclusive(&impactLock);
    if(hero)Log("Hero landing at %.2f %.2f %.2f",p[0]/4294967296.,p[1]/4294967296.,p[2]/4294967296.);
    if(hit && !hero)Log("Stop on landing at %.2f %.2f %.2f",p[0]/4294967296.,p[1]/4294967296.,p[2]/4294967296.);
    return brace;
}
struct PoseSpan {flypose::Joint* data; uint64_t count;};
using PoseFn=void(*)(void*,uint32_t,PoseSpan*);
PoseFn submitPose;
extern "C" void PoseEntry();
// A roll rotates the root and spine even after forward travel is stopped.
// Anchor the kneel to the last standing pose instead of bending the roll.
struct Standing {flypose::Joint joints[102]; bool valid=false;};
Standing standing{};
SRWLOCK standingLock=SRWLOCK_INIT;
void LandingPose(const flypose::Joint* in,flypose::Joint* out,float weight,unsigned style,float t){
    using namespace flypose;
    memcpy(out,in,sizeof(Joint)*kJoints);
    AcquireSRWLockShared(&standingLock);
    if(standing.valid){
        for(int j=0;j<=17;++j)out[j]=standing.joints[j];
        for(int j:{39,40,41,42,43,44,69,70,71,72,73,74})out[j]=standing.joints[j];
    }
    ReleaseSRWLockShared(&standingLock);
    Quat q[kJoints]; detail::Model(out,q);
    auto aim=[&](int joint,V3 dir){detail::Model(out,q);detail::Aim(out,q,joint,dir);};
    if(style){
        auto smooth=[](float u){u=std::clamp(u,0.f,1.f);return u*u*(3-2*u);};
        {
            // A short catch step, then two successively smaller corrections.
            auto beat=[&](float peak,float width){
                float x=(t-peak)/width;
                return std::exp(-x*x);
            };
            float catchStep=beat(.22f,.145f),check=beat(.52f,.12f);
            float reach=smooth(t/.24f)*(1-smooth((t-.61f)/.34f));
            float rock=catchStep-.64f*beat(.38f,.10f)+.40f*check-.16f*beat(.68f,.09f);
            float sway=.064f*rock;
            float tip=29*catchStep+16*check+4*beat(.70f,.14f);
            out[kPelvis].p[0]-=sway;
            out[kPelvis].p[1]-=.105f*catchStep+.052f*check;
            out[kPelvis].p[2]+=.13f*reach+.045f*rock;
            detail::TurnModel(out,q,10,Mul(Rz(Deg(7*rock)),Rx(Deg(tip))));
            detail::Model(out,q);
            detail::TurnModel(out,q,kHead,Mul(Rz(Deg(-5*rock)),Rx(Deg(-.63f*tip))));
            for(int side=0;side<2;side++){
                float sign=side?1.f:-1.f;
                int leg=2+side*4,arm=40+side*30;
                float lead=side?-.26f*reach:.38f*reach;
                float flex=.09f+.37f*catchStep+.22f*check+(side?.16f*beat(.37f,.1f):.32f*beat(.11f,.07f));
                aim(leg,{sign*.13f+sway,-1,lead+flex});
                aim(leg+1,{sway,-1,lead-flex});
                aim(leg+2,{0,-.35f+(side?-.32f:.17f)*reach,1});
                float u=t-side*.065f;
                float arc=1-smooth((u-.21f)/.58f);
                float phase=14.f*u-1.8f;
                float y=-1+arc*(.87f+.79f*std::sin(phase));
                float z=arc*(.18f+.89f*std::cos(phase));
                for(int j:{arm,arm+1})aim(j,{sign*(.14f+.68f*arc),y,z});
                for(int j:{arm+2,arm+3,arm+4})
                    aim(j,{sign*(.08f+.36f*arc),y+.22f*arc,.22f+arc*(.33f+.79f*std::cos(phase-.52f))});
            }
        }
        weight*=1-smooth((t-.79f)/.21f);
    }else{
    out[kPelvis].p[1]=.505f;
    detail::TurnModel(out,q,10,Rx(Deg(57)));
    detail::Model(out,q);
    detail::TurnModel(out,q,kHead,Rx(Deg(-42)));
    // Rear knee and fist brace the landing.
    aim(2,{-.15f,-1,.06f});aim(3,{0,.1f,-1});aim(4,{0,-1,-.3f});
    aim(6,{.5f,.18f,1});aim(7,{.08f,-1,-.12f});aim(8,{.15f,-.38f,1});
    for(int j:{40,41})aim(j,{-.28f,-1,-.08f});
    for(int j:{42,43,44})aim(j,{.1f,-1,.36f});
    for(int j:{70,71})aim(j,{.75f,.2f,-1});
    for(int j:{72,73,74})aim(j,{.36f,-1,-.24f});
    }
    for(int i=0;i<kJoints;++i)SetQ(out[i],Slerp(Q(in[i]),Q(out[i]),weight));
    for(int j:{0,1})for(int k=0;k<3;++k)
        out[j].p[k]=in[j].p[k]+weight*(out[j].p[k]-in[j].p[k]);
}
extern "C" void AirTimePose(void* scene,uint32_t handle,PoseSpan* span,void* system){
    greeneye::Lease lease;
    if(lease && (options.load()&1) && span && span->count==flypose::kJoints && span->data && localEntity.load()){
        auto move=tricks::Current();
        const auto stamp=GetTickCount64();
        const auto age=stamp-tricks::splash;
        bool heaving=age<5500 && stamp-tricks::lastGlide<110;
        if((move.active || heaving) && Entity(system)==localEntity.load()){
            thread_local flypose::Joint rig[flypose::kJoints];
            memcpy(rig,span->data,sizeof rig);
            if(heaving){
                using namespace flypose;
                Quat q[kJoints];
                detail::Model(rig,q);
                float dip=tricks::Nod(float(age));
                detail::TurnModel(rig,q,kHead,Mul(Rz(Deg(-.23f*dip)),Rx(Deg(dip))));
            }
            tricks::Head(rig,move);
            if(move.active)tricks::RotateRig(rig,move);
            PoseSpan posed{rig,span->count};
            return submitPose(scene,handle,&posed);
        }
        AcquireSRWLockShared(&impactLock);
        auto now=GetTickCount64();
        float w=impact.Weight(now);
        unsigned style=impact.style;
        float t=float(now-impact.start)/impact.Duration();
        bool capture=impact.grounded && now-impact.armed>1000 && now-impact.start>Impact::holdMs+Impact::fadeMs;
        ReleaseSRWLockShared(&impactLock);
        static thread_local ULONGLONG sample;
        if(capture && now-sample>180 && Entity(system)==localEntity.load() &&
           span->data[1].p[1]>.94f && span->data[1].p[1]<1.07f && std::abs(span->data[0].q[1])>.96f){
            AcquireSRWLockExclusive(&standingLock);
            memcpy(standing.joints,span->data,sizeof standing.joints);
            standing.valid=true;
            ReleaseSRWLockExclusive(&standingLock);
            sample=now;
        }
        if(w>0 && Entity(system)==localEntity.load()){
            thread_local flypose::Joint out[flypose::kJoints];
            LandingPose(span->data,out,w,style,t);
            PoseSpan posed{out,span->count};
            return submitPose(scene,handle,&posed);
        }
    }
    submitPose(scene,handle,span);
}
