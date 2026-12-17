// Keep the map's normal destination selection, closing and spell. Only the
// falling refusal belongs to Air Time. The world's other rules still apply.
namespace glide_travel {
constexpr uint32_t sequence=0x1cc90f15;
using Gate=uint8_t*(*)(uint8_t*,char,uint64_t);
Gate next[6]{};
std::atomic<bool> ready{};
thread_local uint32_t glidingPlayer=0;
std::atomic<uint32_t> caster{};
std::atomic<ULONGLONG> until{};
// Do not start an old, unconsumed destination on a hot reload.
struct Requests {
    uint32_t player=0,initial=0;
    bool fresh=false;
    bool Observe(uint32_t id,uint32_t serial){
        if(id!=player){player=id;initial=serial;fresh=false;}
        if(serial!=initial)fresh=true;
        return fresh;
    }
};
Requests requests{};
SRWLOCK requestLock=SRWLOCK_INIT;
thread_local bool fresh=false;
void Observe(uint32_t id,void* input){
    glidingPlayer=id;
    fresh=false;
    if(!id || id!=localEntity.load() || !input)return;
    AcquireSRWLockExclusive(&requestLock);
    fresh=requests.Observe(id,readAt<uint32_t>(input,0x17c));
    ReleaseSRWLockExclusive(&requestLock);
}
bool Casting(){return until && GetTickCount64()<until;}
bool Enabled(){return ready && glideTravel && (options.load()&1);}
// This call only runs after the native travel input serial changes.
using CanInterrupt=bool(*)(void*,uint8_t);
CanInterrupt interrupt{};
bool LocalGlide(){
    return Enabled() && glidingPlayer && glidingPlayer==localEntity.load();
}
bool TravelAction(void* actor,uint8_t action){
    greeneye::Lease lease;
    bool normal=interrupt(actor,action);
    if(!lease || normal || action!=11 || !LocalGlide() || !fresh)return normal;
    Log("Glide travel allowing map request during glide");
    return true;
}
uint8_t Allowed(uint8_t refusal,bool gliding){
    return gliding?uint8_t(refusal & ~2u):refusal;
}
template<int I> uint8_t* Check(uint8_t* out,char fog,uint64_t flags){
    greeneye::Lease lease;
    auto result=next[I](out,fog,flags);
    if(!lease || !result || !Enabled())return result;
    auto now=GetTickCount64();
    auto local=localEntity.load();
    auto last=tricks::lastGlide.load();
    // The player system also processes guests on a host. Never use the
    // local UI's last-glide timestamp to grant a guest a travel action.
    bool flying=local && (I==0 ? glidingPlayer==local : last && now>=last && now-last<200);
    if constexpr(I==0)if(flying && *result)Log("Glide travel gate refusal=%u",unsigned(*result));
    *result=Allowed(*result,flying);
    if(I==0 && flying && !*result){
        caster=local;
        until=now+7000;
        Log("Glide travel requested, waiting for the native spell");
    }
    return result;
}
bool Channel(uint32_t actor,uint32_t local,uint32_t player,uint64_t now){
    return actor==sequence && local && local==player && caster==local && now<until;
}
bool Hover(void** row){
    if(!Enabled() || !until || !row[0x68/8] || !row[0x158/8])return false;
    auto now=GetTickCount64();
    if(now>=until){until=0;return false;}
    if(!Channel(readAt<uint32_t>(row[0x68/8],0),localEntity.load(),Entity(row[0]),now))return false;
    // Velocity is written before integration. Never pin coordinates or
    // overwrite the teleport destination. Leaving the spell ends the hold.
    static std::atomic<ULONGLONG> seen{};
    auto deadline=until.load();
    if(seen.exchange(deadline)!=deadline){
        guide::Cancel();tricks::request=0;
        Log("Glide travel hovering during native spell");
    }
    return true;
}
void Install(const GreeneyeHost* h,const air_layout::Addresses& L){
    Bytes sites[]={L.gate0,L.gate1,L.gate2,L.gate3,L.gate4,L.gate5};
    static_assert(std::size(next)==std::size(sites));
    constexpr Gate hooks[]={Check<0>,Check<1>,Check<2>,Check<3>,Check<4>,Check<5>};
    static_assert(std::size(hooks)==std::size(sites));
    for(size_t i=0;i<std::size(sites);i++){
        next[i]=Gate(h->redirectCall(sites[i],reinterpret_cast<void*>(hooks[i])));
        if(!next[i])return;
    }
    interrupt=CanInterrupt(h->redirectCall(L.gate6,reinterpret_cast<void*>(&TravelAction)));
    ready=interrupt!=nullptr;
}
}
