// Included in guide, on the native FX update thread. These are visual
// instances only. No projectile entity, spell, damage or decal is created.
struct Spray {Cursor drops[5]{};};
Spray spareSpray{},*spray=&spareSpray;
void SprayFrame(void* sys,int64_t time){
    constexpr uint32_t acid[]={0x27a5b082,0x42aa0895,0x07d6628b,0x957704d7};
    auto now=GetTickCount64();
    auto age=now-tricks::splash;
    bool emit=age<4480 && now-tricks::lastGlide<110 && (options.load()&1);
    Track t{};flypose::V3 p{0,1,.52f};
    if(emit){
        AcquireSRWLockShared(&trackLock);t=glider;ReleaseSRWLockShared(&trackLock);
        AcquireSRWLockShared(&tricks::lock);auto head=tricks::mouth;ReleaseSRWLockShared(&tricks::lock);
        if(now-head.stamp<140)p=head.offset;
    }
    float speed=std::hypot(t.vx,t.vz);
    float dx=speed>.01f?t.vx/speed:0,dz=speed>.01f?t.vz/speed:1;
    for(int i=0;i<5;i++){
        auto& d=spray->drops[i];
        if(d.handle){
            auto e=d.owner==sys?findFx(static_cast<uint8_t*>(sys)+0x98,d.handle):nullptr;
            if(!e || *e!=1 || memcmp(e+0x160,acid,16))d.handle=0;
        }
        float u=i*.25f;
        float pressure=emit?tricks::Heave(float(age)-210*u):0;
        if(pressure<.035f){
            if(d.handle){
                alignas(16) uint8_t fade[16]{};
                stopFx(sys,&d.handle,time,fade);d.handle=0;
            }
            continue;
        }
        float side=p.x+u*(.17f*std::sin(age*.017f-3*u)+.07f*std::sin(age*.043f-5*u));
        float f=p.z+.38f*u-(1.25f+(std::min)(speed*.038f,1.7f))*u*u;
        float scale=(.16f+.19f*u)*(.36f+.64f*pressure);
        alignas(16) Transform at{{int64_t((t.x+dx*f+dz*side)*units),
            int64_t((t.y+p.y-(.64f+.54f*pressure)*u-.42f*u*u)*units),int64_t((t.z+dz*f-dx*side)*units)},
            {0,0,0,1},{scale,scale,scale}};
        if(!d.handle){
            alignas(16) uint32_t params[20]={0x3e800000,0xff31b577};
            params[16]=1;
            d={sys,playFx(sys,time,acid,&at,params)};
        }else moveFx(sys,d.handle,&at);
    }
}
