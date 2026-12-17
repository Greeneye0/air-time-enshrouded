// Included inside guide. Only query the game's terrain on the same
// simulation callback as the mining preview, never on a render thread.
// Same solid-object query and self exclusion as Town Portal visibility.
using PhysicsRay=void*(*)(void*,void*,const float*,uint32_t,uint32_t,uint32_t,uint8_t,void*);
std::atomic<PhysicsRay> objectRay{};
bool SceneReady(void* scene){
    return objectRay && scene && (readAt<void*>(scene,0x1a0) || readAt<void*>(scene,0x118));
}
bool Solid(void* scene,Point a,Point b,Point& p){
    auto fn=objectRay.load();
    if(!fn || !scene)return false;
    __try{
        if(!readAt<void*>(scene,0x1a0) && !readAt<void*>(scene,0x118))return false;
        alignas(16) float path[8]={a.x,a.y,a.z,0,b.x,b.y,b.z,0};
        alignas(16) uint8_t hit[128]={0x1f};
        auto self=localEntity.load();
        fn(hit,scene,path,self,self,0x829u,0,nullptr);
        static std::atomic<bool> verified{};
        if((!hit[0] || hit[0]==0x1f) && !verified.exchange(true))
            Log("Approach player collision query returned %u",unsigned(hit[0]));
        if(hit[0])return false;
        p=readAt<Point>(hit,0x14);
        return std::isfinite(p.x+p.y+p.z);
    }__except(EXCEPTION_EXECUTE_HANDLER){
        objectRay=nullptr;Log("Approach object checks disabled after query fault");return false;
    }
}
struct Lookahead {
    Point goal{};
    ULONGLONG stamp{};
    int turn=0; // +/-1 evade, 2 no path
};
Lookahead avoidance{};
Point lastVelocity{};
Stick lastInput{};
std::atomic<ULONGLONG> blockedUntil{};
template<class Blocked>
int ClearTurn(Wing b,Point v,Point mark,Stick input,float yaw,int previous,Blocked blocked){
    if(!std::isfinite(v.x+v.y+v.z))return 2;
    auto clear=[&](float turn){
        Point p=b.p,vel=v;
        float angle=std::atan2(b.hx,b.hz),pitch=b.pitch;
        bool alternate=turn!=input.turn;
        // Carry inertia through each turn. Cast chords along the curved flight
        // path, including steep dives with no forward velocity.
        for(int i=0;i<10;i++){
            Point q=p;
            for(int j=0;j<3;j++){
                constexpr float dt=.05f;
                Stick u=alternate?Stick{turn,0}:input;
                if(!alternate && i>=2 && input.dive>=0)
                    u=Course({q,std::sin(angle),std::cos(angle),pitch},mark,vel,yaw,pitchRate,input.dive>.94f).stick;
                angle+=u.turn*yaw*dt;
                pitch=std::clamp(pitch+u.dive*pitchRate*dt,.087f,1.396f);
                float down=(std::min)(20.f,2.5f+19*std::sin(pitch)+1.1f*std::abs(u.turn));
                float boost=std::clamp(-v.y/20.f,1.f,10.f);
                if(v.y<=0)vel.y+=(-down*boost-vel.y)*dt/.13f;
                else vel.y=(std::max)(-4.f,vel.y-20.f*dt);
                float f=std::sqrt((std::max)(0.f,19.25f*19.25f-vel.y*vel.y));
                vel.x+=(f*std::sin(angle)-vel.x)*dt/.4f;
                vel.z+=(f*std::cos(angle)-vel.z)*dt/.4f;
                float travel=DiveTravel(-vel.y,std::hypot(vel.x,vel.z));
                q.x+=dt*vel.x*travel;q.z+=dt*vel.z*travel;q.y+=dt*vel.y;
                if(q.y<=mark.y && p.y>=mark.y)break;
            }
            float dx=std::sin(angle),dz=std::cos(angle);
            for(float offset:{0.f,-.85f,.85f}){
                Point a{p.x+offset*dz,p.y,p.z-offset*dx};
                Point z{q.x+offset*dz,q.y,q.z-offset*dx};
                if(blocked(a,z))return false;
            }
            if(q.y<=mark.y && std::hypot(q.x-mark.x,q.z-mark.z)<7)return true;
            p=q;
        }
        return true;
    };
    if(clear(input.turn))return 0;
    int side=std::abs(previous)==1?previous:(Error(b,mark)>=0?1:-1);
    if(clear(float(side)))return side;
    if(clear(float(-side)))return -side;
    return 2;
}
void CheckRoute(void* world,void* scene, Wing b, ULONGLONG now,unsigned source){
    AcquireSRWLockExclusive(&mutex);
    bool check=(pinned || locked) && now>=sampled[source]+65 && now>=wingStamp && now-wingStamp<100;
    auto target=goal;auto v=lastVelocity;auto input=lastInput;auto prev=avoidance;
    if(check)sampled[source]=now;
    ReleaseSRWLockExclusive(&mutex);
    if(!check)return;
    auto storage=readAt<void*>(world,0x30);
    auto terrain=storage?readAt<void*>(storage,0x478):nullptr;

    auto realm=readAt<uint8_t>(world,0xbb);
    if(!terrain || !SceneReady(scene))return;
    auto realms=readAt<uint8_t*>(terrain,0x1bf8);
    auto count=readAt<uint64_t>(terrain,0x1c00);
    auto query=ray.load();
    if(!query || !realms || count>256 || realm>=count || !readAt<void*>(realms+realm*0x3870,0))return;
    const uint8_t flags[]={realm,0,1,1};
    auto obstructs=[&](Point h){
        return std::hypot(h.x-target.p.x,h.z-target.p.z)>7.f || std::abs(h.y-target.p.y)>1.5f;
    };
    auto blocked=[&](Point a,Point z){
        Point object{};
        if(Solid(scene,a,z,object) && obstructs(object))return true;
        alignas(16) float from[]={a.x,a.y,a.z,0},to[]={z.x,z.y,z.z,0};
        alignas(16) uint8_t hit[64]{};
        query(hit,terrain,from,to,flags);
        if(!hit[0x12] || !hit[0x13])return false;
        // The landing surface within the last few metres is intentional.
        return obstructs(readAt<Point>(hit,0));
    };
    float yaw=yawRate.load()*TurnMultiplier(0,true,brakePercent.load());
    int turn=ClearTurn(b,v,target.p,input,yaw,now-prev.stamp<350?prev.turn:0,blocked);
    AcquireSRWLockExclusive(&mutex);
    if(!objectRay)turn=2;
    bool keepHazard=!turn && avoidance.turn && now>=avoidance.stamp && now-avoidance.stamp<100 &&
        std::hypot(avoidance.goal.x-target.p.x,avoidance.goal.y-target.p.y,avoidance.goal.z-target.p.z)<.15f;
    if(!keepHazard && (locked || pinned) && target.stamp==goal.stamp && now>=avoidance.stamp)
        avoidance={target.p,now,turn};
    ReleaseSRWLockExclusive(&mutex);
}
