#include "main.cpp"
#include <cassert>
#include <iostream>
int main(){
    {
        menu::inp::Binding key{};
        assert(menu::inp::ParseBinding("Mouse3, NoPad",{},key) && key.keyCount==1 && key.keys[0].vk==VK_MBUTTON);
        tricks::Button press;
        assert(!press.Press(true,false) && !press.Press(true,true));
        assert(!press.Press(false,true) && press.Press(true,true) && !press.Press(true,true));
        assert(tricks::Heave(250)==0 && tricks::Nod(330)<0);
        assert(tricks::Heave(840)>.70f && tricks::Nod(770)>15);
        assert(tricks::Heave(1200)==0 && tricks::Heave(2800)==0);
        assert(tricks::Heave(3590)>.99f && tricks::Nod(3525)>21);
        assert(tricks::Heave(4300)==0 && tricks::Nod(4770)>4);
        tricks::Reactions gag{};
        assert(!gag.Ready(100,false) && gag.Ready(100,true));
        assert(!gag.Finish(100,4,false) && !gag.Finish(100,3,true));
        assert(gag.Finish(100,4,true) && !gag.Ready(1800099,true));
        assert(!gag.Finish(101,4,true) && gag.Ready(1800100,true));
        tricks::Chain run{};
        int64_t t=100000000;
        for(int n=1;n<=20;n++){
            float axis=n%3-1.f;
            assert(run.Step(t,true,axis)==0);
            auto halfway=run.At(t+tricks::duration/2);
            assert(halfway.active && halfway.side==axis);
            assert(run.Step(t+1000,true,-axis)==0 && run.start==t);
            assert(run.Step(t+tricks::duration,false,0)==(n%5==0?n/5:0));
            assert(!run.At(t+tricks::duration).active);
            assert(run.Step(t+tricks::duration,false,0)==0);
            t+=tricks::duration+50000000;
        }
        assert(run.count==20);
        for(float pace:{20.f,42.f,100.f,195.f})for(bool dive:{false,true}){
            tricks::Chain loop{};
            loop.Step(1,true,0,pace,dive);
            assert((loop.length<tricks::duration)==dive);
            for(int n=0;n<100;n++){
                auto move=loop.At(1+n*loop.length/100);
                auto vel=move.Path({0,dive?-pace:0,dive?0:pace},{0,0,1});
                assert(std::hypot(vel.y,vel.z)>=pace-.001f);
                if(dive && n==25)assert(vel.z>pace-.001f);
                if(dive && n==50)assert(vel.y>pace-.001f);
            }
        }
        // Side rolls must carry the dive, even when horizontal speed is zero.
        for(int side:{-1,1})for(float pace:{20.f,55.f,120.f,205.f})
        for(float slope:{0.f,-.8f,-1.f})for(int hz:{30,60,120}){
            using namespace flypose;
            V3 v{0,slope*pace,pace*std::sqrt(1-slope*slope)};
            tricks::Chain roll{};
            roll.Step(1,true,float(side),pace,slope<0,v,{0,0,1});
            assert(roll.length<tricks::duration && roll.side==side);
            int frames=int(std::round(hz*roll.length*1.e-9));
            float dx=0,dy=0,angle=0;
            for(int i=0;i<frames;i++){
                auto move=roll.At(1+roll.length*i/frames);
                auto p=move.Path(v,{0,0,i%2?1.f:-1.f});
                assert(std::abs(std::hypot(p.x,p.y,p.z)-pace)<.001f);
                assert(p.y*v.y+p.z*v.z>.94f*pace*pace);
                assert(move.Angle()>=angle && move.Angle()-angle<.31f);
                angle=move.Angle();
                dx+=p.x;dy+=(p.y*v.z-p.z*v.y)/pace;
                if(i==frames/4)assert(p.x*side>0);
                if(!i)assert(p.x==0 && p.y==v.y && p.z==v.z);
                auto stopped=move.Path({},{0,0,1});
                assert(!stopped.x && !stopped.y && !stopped.z);
            }
            assert(std::abs(dx)<.01f && std::abs(dy)<.01f);
        }
        tricks::chain.count=15;
        tricks::lastGlide=GetTickCount64()-900;
        tricks::Update(t,0,false);
        assert(tricks::chain.count==15);
        tricks::Ground(100);tricks::Ground(155);
        tricks::Update(t+1,0,false);
        assert(tricks::chain.count==15);
        tricks::chain=run;tricks::Acknowledge();assert(tricks::chain.count==0);
        tricks::chain.count=19;tricks::Ground(300);tricks::Ground(551);
        assert(!tricks::chain.count);tricks::Reset();
        // The local handhold and its corresponding wing attachment must
        // coincide at every roll phase, including banks and pitched dives.
        for(int side:{-1,0,1})for(float bank:{-1.f,-.35f,0.f,.35f,1.f})for(int k=0;k<=64;k++){
            using namespace flypose;
            auto body=Mul(Axis({0,1,0},1.73f),Mul(Rx(.4f),Rz(bank)));
            auto wing=Mul(body,Quat{0,1,0,0});
            guide::Transform at{};at.xyz[1]=int64_t(tricks::mountHeight*units);
            memcpy(at.rotation,&wing,16);
            V3 grip{.5f,.22f,.31f};
            auto world=Rotate(wing,grip);world.y+=tricks::mountHeight;
            auto hand=Rotate(Conj(body),world);
            Joint root{};SetQ(root,{});
            root.p[0]=hand.x;root.p[1]=hand.y;root.p[2]=hand.z;
            tricks::Move move{k/64.f,side,true};
            tricks::RotateRig(&root,move);
            tricks::TurnWing(at,move);
            auto result=Rotate(body,{root.p[0],root.p[1],root.p[2]});
            auto actual=Rotate(readAt<Quat>(at.rotation,0),grip);
            assert(std::hypot(actual.x+at.xyz[0]/units-result.x,actual.y+at.xyz[1]/units-result.y,
                              actual.z+at.xyz[2]/units-result.z)<.00001);
        }
        for(int side:{-1,0,1}){
            tricks::Move a{.25f,side,true},b{.5f,side,true},c{.75f,side,true};
            flypose::V3 v{0,0,18},dir{0,0,1};
            assert(a.Path(v,dir).y>0 && c.Path(v,dir).y<0);
            assert(side?b.Path(v,dir).z>0:b.Path(v,dir).z<0);
            if(side)assert(side*a.Path(v,dir).x>0);
            auto upside=flypose::Rotate(b.Rotation(),{0,1,0});
            assert(upside.y<-.999f);
            float dy=0,dx=0;
            for(int i=0;i<120;i++){
                auto vel=tricks::Move{i/120.f,side,true}.Path(v,dir);
                dy+=vel.y;dx+=vel.x;
            }
            assert(std::abs(dx)<7 && std::abs(dy-50)<7);
        }
    }
    {
        using namespace guide;
        Wing b{{0,100,0},0,1,0};
        assert(Course(b,{100,0,0},{},2.67f,1.22f,false).stick.turn>.9f);
        assert(Course(b,{-100,0,0},{},2.67f,1.22f,false).stick.turn<-.9f);
        assert(Course(b,{0,0,9},{},2.67f,1.22f,false).finish);
        assert(Course(b,{0,0,-3},{},2.67f,1.22f,true).stick.dive>.99f);
        // Replay the off-axis approach with the observed wing rates,
        // initial heading, sink and bank lag. Approximate flight model.
        auto replay=[](Point offset,float heading,int hz){
            float yaw=55*.017453293f*TurnMultiplier(0,true,89);
            Wing sim{{0,offset.y,0},std::sin(heading),std::cos(heading),.087f};
            Point target{offset.x,0,offset.z};
            Point v{sim.hx*18.7f,-4.1f,sim.hz*18.7f};
            bool finish=false,boost=false;Recovery recovery{};
            float dt=1.f/hz;
            for(int i=0;i<hz*30 && sim.p.y>0;i++){
                auto plan=Course(sim,target,v,yaw,1.22f,finish);
                int64_t time=1000000000LL+int64_t(i*dt*1e9);
                if(!finish && recovery.Update(sim,target,yaw,1,time)){
                    if(recovery.Request(time))assert(recovery.Accept(time));
                    float age=float(time-recovery.start)*1e-9f;
                    sim.p.y+=recovery.Rise(age+dt,1)-recovery.Rise(age,1)+4*dt;
                    plan.finish=plan.boost=false;plan.stick.dive=0;
                }
                auto u=plan.stick;
                assert(std::hypot(u.turn,u.dive)<=1.0001f);
                assert(!finish || plan.finish);
                finish=plan.finish;boost|=plan.boost;
                heading+=u.turn*yaw*dt;
                sim.pitch=std::clamp(sim.pitch+u.dive*1.22f*dt,.087f,1.396f);
                sim.hx=std::sin(heading);sim.hz=std::cos(heading);
                float down=(std::min)(20.f,2.5f+19*std::sin(sim.pitch)+1.1f*std::abs(u.turn));
                v.y+=(-down-v.y)*dt/.13f;
                float f=std::sqrt((std::max)(0.f,19.25f*19.25f-v.y*v.y));
                v.x+=(f*sim.hx-v.x)*dt/.4f;
                v.z+=(f*sim.hz-v.z)*dt/.4f;
                float travel=DiveTravel(-v.y,std::hypot(v.x,v.z));
                float step=dt*(boost?2.6f:1.f);
                sim.p.x+=v.x*step*travel;sim.p.z+=v.z*step*travel;sim.p.y+=v.y*step;
            }
            float miss=std::hypot(sim.p.x-target.x,sim.p.z-target.z);
            if(!boost || miss>=5)std::cout<<"offset "<<offset.y<<" "<<offset.z<<" miss "<<miss<<" boost "<<boost<<" pitch "<<sim.pitch<<std::endl;
            assert(sim.p.y<=0 && miss<5 && boost && -v.y*2.6f>=35);
            return miss;
        };
        for(int hz:{30,60,120}){
            std::cout<<"Off-axis model "<<hz<<" Hz miss "<<replay({13.01f,18.37f,37.47f},-1.22f,hz)<<std::endl;
            for(float angle:{-2.5f,-1.2f,-.6f,0.f,.6f,1.2f,2.5f}){
                replay({0,100,100},angle,hz);
                replay({0,50,30},angle,hz);
                replay({0,50,75},angle,hz);
            }
        }
        assert(NeedRunIn(14.9f,-.849f,.087f,2.67f));
        assert(!NeedRunIn(26.3f,-.992f,.087f,2.67f));
        assert(!NeedRunIn(5.f,.1f,1.12f,2.67f));
        // Wall on the right half of the approach. A left bank clears it.
        Wing approach{{0,40,0},0,1,.087f};
        Point toward{0,-4,18},mark{0,0,90};
        auto tower=[](Point,Point b){return b.z>=7 && b.x>=-1;};
        assert(ClearTurn(approach,toward,mark,{},2.7f,0,tower)==-1);
        assert(ClearTurn(approach,toward,mark,{},2.7f,0,[](Point,Point z){return z.z>=2;})==2);
        assert(!ClearTurn(approach,toward,mark,{},2.7f,0,[](Point,Point){return false;}));
        Wing vertical{{0,32,0},0,1,1.39f};
        assert(ClearTurn(vertical,{0,-40,0},{},{0,1},2.7f,0,[](Point,Point z){return z.y<24;})==2);
        Recovery rise;
        Wing low{{0,11,0},-1,0,.6f};
        Point side{25.84f,0,21.28f};
        assert(rise.Update(low,side,2.67f,1,1000000000LL));
        assert(rise.Request(1000000000LL) && !rise.Request(1010000000LL));
        assert(rise.Accept(1030000000LL));
        auto strong=rise;
        low.p.y=rise.top-4;
        assert(rise.Update(low,side,2.67f,1,1220000000LL));
        assert(!strong.Update(low,side,2.67f,49,1220000000LL));
        assert(!strong.climbing && rise.climbing);
        uint8_t scene[0x1a8]{};
        scene[0x118]=1;
        objectRay=[](void* out,void*,const float* path,uint32_t self,uint32_t ignored,uint32_t mask,uint8_t,void*)->void*{
            assert(self==ignored && mask==0x829 && path[6]==3);
            *static_cast<uint8_t*>(out)=0;
            memcpy(static_cast<uint8_t*>(out)+0x14,path+4,12);return out;
        };
        Point object{};
        assert(Solid(scene,{0,0,0},{1,2,3},object) && object.z==3 && object.y==2);
        objectRay=nullptr;
        uint8_t world[256]{},storage[0x488]{},terrain[0x1c08]{};
        void* ctx=world;void* table=world;
        auto put=[](uint8_t* p,int off,void* value){memcpy(p+off,&value,8);};
        put(world,0x30,storage);put(storage,0x478,terrain);put(terrain,0x1bf8,&table);
        terrain[0x1c00]=1;
        ray=[](void* out,void*,const float*,const float*,const uint8_t*)->void*{
            Point hit{0,0,100};memcpy(out,&hit,12);
            static_cast<uint8_t*>(out)[0x12]=static_cast<uint8_t*>(out)[0x13]=1;return out;
        };
        auto now=CameraMillis();
        View v{b.p,{0,-.70710678f,.70710678f},now};
        assert(!Cast(&ctx,v,b.p,now+101).stamp);
        activeUntil=now+120;
        guide::view=v;latest=b;wingStamp=now;
        Preview(&ctx);
        assert(preview.stamp && preview.p.z==100);
        assert(CircleTarget(preview,true).stamp==preview.stamp);
        assert(!CircleTarget(preview,false).stamp && shown.stamp==preview.stamp);
        assert(!CircleTarget({},false).stamp && !shown.stamp);
        assert(!CircleTarget(preview,false).stamp); // pin the hidden target below
        now=CameraMillis();
        auto hit=shown;
        assert(MiningParams{}.radius==8 && MiningParams{}.present==1);
        auto shifted=v;shifted.eye.x=2.f;
        assert(Retain(hit,shifted,hit.stamp+50));
        assert(!Retain(hit,shifted,hit.stamp+86));
        shifted.eye.x=10;
        assert(!Retain(hit,shifted,hit.stamp+10));
        // Same tick, different registry. A miss cannot block a good hit.
        auto good=ray.load();
        ray=[](void* out,void*,const float*,const float*,const uint8_t*)->void*{return out;};
        preview={};sampled[0]=sampled[1]=0;
        Preview(&ctx);
        assert(!preview.stamp && sampled[0]);
        world[0xa1]=1;ray=good;Preview(&ctx);
        assert(preview.stamp && sampled[1]);
        world[0xa1]=0;
        assert(hit.stamp);
        Button(true,false,now);
        auto before=Location(goal);
        preview.p.z+=10;
        assert(pinned && !locked && !Confirm(false,now));
        assert(Location(goal).xyz[2]==before.xyz[2] && goal.p.z==100);
        Button(false,false,now);
        assert(!pinned && !locked && !Confirm(true,now));
        Button(true,false,now);assert(!Confirm(true,now)); // no visible mark
        Button(false,false,now);
        shown=hit;
        Button(true,true,now); // already sprinting
        assert(pinned && !Confirm(true,now));
        Button(true,true,now); // second raw/legacy report
        assert(!Confirm(false,now) && Confirm(true,now) && locked);
        Button(false,false,now);
        assert(locked && !pinned);
        int assisted=0;
        orders[1]={&assisted,{},now,goal.stamp};
        orders[1].recovery.need=true;
        assert(!AutoAction(&assisted,1000000000LL,false,true,true));
        assert(!AutoAction(&assisted,1000000000LL,false,false,false));
        assert(AutoAction(&assisted,1000000000LL,false,false,true));
        assert(!AutoAction(&assisted,1010000000LL,false,false,true));
        assert(AutoAction(&assisted,1030000000LL,true,false,true) && locked);
        assert(!Arriving(&assisted,0,1,100));
        orders[1].finish=true;
        assert(Arriving(&assisted,0,1,100) && !Arriving(&assisted,0,1,110));
        orders[1]={};
        activeUntil=now+120;
        int motion=0;uint8_t control[0x200]{},input[0x300]{};
        orders[0]={&motion,{.4f,.2f},now,goal.stamp};
        assert(!Controls(&ctx,control,input));
        assert(Controls(&motion,control,input) && readAt<float>(control,0x18c)==.4f && readAt<float>(control,0x194)==.2f);
        Button(true,false,now+1);
        assert(!locked && !Controls(&motion,control,input));
        Cancel();
        auto axes=[&](float x,float y){
            memcpy(input+0x2c0,&x,4);memcpy(input+0x2c4,&y,4);
            memcpy(control+0x18c,&x,4);memcpy(control+0x194,&y,4);
            return Controls(&motion,control,input);
        };
        auto startRun=[&](){
            now=CameraMillis();activeUntil=now+120;shown=hit;shown.stamp=now;
            Button(true,false,now);assert(Confirm(true,now));
            orders[0]={&motion,{.4f,.2f},now,goal.stamp,true,true};
        };
        {
            startRun();
            bool plunge=true,climb=true;
            alignas(16) uint8_t pose[64]{};
            float identity=1;memcpy(pose+36,&identity,4);
            avoidance={goal.p,CameraMillis(),2};
            assert(!guide::Tick(&motion,pose,toward,plunge,climb,1000000000LL));
            assert(!locked && !plunge && !climb && !orders[0].motion);
            assert(blockedUntil>CameraMillis());blockedUntil=0;
            startRun();avoidance={goal.p,CameraMillis(),-1};
            assert(guide::Tick(&motion,pose,toward,plunge,climb,1000000000LL));
            assert(orders[0].stick.turn==-1 && !orders[0].finish && !plunge);
            Cancel();avoidance={};orders[0]={};wingUntil=0;
        }
        for(auto axis:{Stick{1,0},Stick{-1,0},Stick{0,1},Stick{0,-1}}){
            assert(!axes(0,0));startRun();
            assert(axes(.08f,0) && locked);
            assert(axes(axis.turn,axis.dive) && !locked && !pinned && !orders[0].boost);
            assert(readAt<float>(control,0x18c)==axis.turn && readAt<float>(control,0x194)==axis.dive);
            assert(!Confirm(true,now) && !axes(0,0));
        }
        assert(!axes(0,1));startRun();
        assert(axes(0,1) && locked && axes(0,0) && locked && axes(0,1) && !locked);
        startRun();assert(axes(0,-1) && !locked);
        startRun();
        Keyboard(commitTime,0);Keyboard(commitTime+5,1LL<<30);assert(locked);
        gestures[0].motion=&motion;gestures[0].used=true;gestures[0].firstLift=100;
        gestures[1].motion=&assisted;gestures[1].used=true;
        pullUpUntil=now+65;
        Keyboard(commitTime+6,0);assert(!locked && !goal.stamp);
        assert(!pullUpUntil && DiveRequested(&motion) && !DiveRequested(&assisted));
        gestures[0]={};gestures[1]={};
        // A valid hit below the wing stays visible regardless of yaw or turn radius.
        latest={{0,3,101},0,1,0};guide::view={{0,3,101},{0,-.9486833f,-.3162278f},now};
        wingStamp=now;sampled[0]=0;Preview(&ctx);assert(preview.stamp && preview.p.z==100);
        Cancel();ray=nullptr;activeUntil=0;
    }
    struct Pose {int64_t xyz[3]; float q[4];};
    Pose pose{{0,0,0},{0,0,0,1}};
    CameraFollow follow;
    // Render a uniform flight over noisy, alternating position samples.
    // Rotate the lens while checking the world pivot, separately from zoom.
    for(int hz:{30,60,144}){
        follow={};
        double prior=0;
        for(int i=0;i<3*hz;i++){
            ULONGLONG now=1000+1000*i/hz;
            double t=(now-1000)*.001;
            float yaw=float(t*2),sn=std::sin(yaw),cs=std::cos(yaw);
            pose={{int64_t((90*t-6*sn-6)*units),0,int64_t(-6*cs*units)},{0,std::sin(yaw/2),0,std::cos(yaw/2)}};
            Track frame{90*t+(i%2?.75:-.75),-1.85,0,90,0,0,now,4.9f};
            if(i==hz+4)frame.vx=357;
            follow.Apply(&pose,6,frame,now);
            double err=pose.xyz[0]/units+6*sn-90*t;
            if(i>hz)assert(std::abs(err-prior)<.26 && std::abs(err)<.3);
            prior=err;
            assert(pose.q[1]==std::sin(yaw/2));
        }
    }
    pose={{0,0,0},{0,0,0,1}};
    follow={};
    Track dive{0,-8,6,0,0,-80,300,5};
    for(int i=0;i<70;++i){
        pose.xyz[1]=int64_t(-.8*i*units);
        dive.y=-8-.8*i;
        dive.stamp=300+i*10;
        follow.Apply(&pose,6,dive,dive.stamp);
    }
    assert(follow.y < -5 && !pose.xyz[0] && !pose.xyz[2]);
    pose.xyz[1]=0;
    follow.Apply(&pose,6,dive,1500);
    assert(!pose.xyz[1]);
    // A lagging native camera during a 1x dive and a complete pull-through.
    // The glider rises even when the native view stays at the dive bottom.
    for(int hz:{30,60,144}){
        CameraFollow normal{};
        tricks::Chain loop{};
        loop.Step(1,true,0,20,true);
        Pose descent{{0,0,0},{0,0,0,1}};
        normal.Apply(&descent,6,{0,-1.85,6,0,0,-20,900,1},900);
        assert(normal.lastFollow==900);
        normal={};
        int frames=int(std::round(hz*loop.length*1.e-9));
        double height=0,forward=6;
        float angle=0;
        for(int i=0;i<=frames;i++){
            auto now=ULONGLONG(1000+1000*i/hz);
            auto move=loop.At(1+loop.length*i/frames);
            auto v=move.active?move.Path({0,-20,0},{0,0,1}):flypose::V3{0,-20,0};
            if(move.active){
                assert(move.Angle()>=angle && move.Angle()-angle<5.5f/hz);
                angle=move.Angle();
            }
            if(i){height+=v.y/hz;forward+=v.z/hz;}
            Pose frozen{{0,0,0},{0,0,0,1}};
            Track frame{0,height-1.85,forward,0,v.z,v.y,now,1,move.active};
            normal.Apply(&frozen,6,frame,now);
            assert(normal.lastFollow==now);
            assert(std::abs(frozen.xyz[1]/units-height)<.8);
            assert(std::abs(frozen.xyz[2]/units+6-forward)<.8);
            assert(frozen.q[3]==1);
        }
        Pose level{{0,0,0},{0,0,0,1}};
        normal.Apply(&level,6,{0,0,6,0,0,-2,3400,1},3400);
        assert(!normal.lastFollow && !level.xyz[1]);
    }
    float q[]={0,0,0,1};
    Track wingView{0,0,0,0,90,0,1,5};
    assert(SlipAxis(wingView,q).Behind()==1);
    float sideQ[]={0,.70710678f,0,.70710678f};
    auto side=SlipAxis(wingView,sideQ);
    assert(side.Behind()==0 && side.x<-.99f);
    assert(SlipAxis(dive,q).Behind()==0);
    int64_t actorPos[3]={int64_t(6*units),0,int64_t(6*units)};
    float sideways[]={90,796,0};
    TrackGlider(actorPos,sideways,5);
    FollowGlider<0>(&pose,6);
    assert(!pose.xyz[1] && !pose.xyz[2]);
    pose.xyz[0]=0;
    TrackGlider(actorPos,sideways,1);
    FollowGlider<1>(&pose,6);
    assert(!pose.xyz[0]);
    pose.xyz[0]=int64_t(1000*units);
    TrackGlider(actorPos,sideways,10);
    FollowGlider<0>(&pose,6);
    assert(pose.xyz[0]==int64_t(1000*units));
    glider={};
    assert(BoundedLift(800,2000)==800 && BoundedLift(800,2500)==0);
    for(double hz:{15.,30.,60.,120.}){
        double height=2300;
        for(int i=0;i<5*hz;++i){
            double t=(i/hz)-int(i/hz);
            height+=(BoundedLift(float(3200*t*(1-t)),height)-4)/hz;
            assert(height<2500);
        }
        assert(height>2490);
    }
    // A committed run must still respect the Hero landing switch.
    for(unsigned opts:{1u,0x20000001u}){
        Impact noHero;
        assert(!noHero.Step(100,4,-60,0,8,0,false,opts,true,true));
        bool stop=(opts&0x20000000u)!=0;
        assert(noHero.SuppressRoll(101,opts)==stop);
        noHero.Step(135,1,-4,0,2,0,false,opts);
        noHero.Step(205,2,-2,0,1,0,false,opts);
        assert(noHero.SuppressRoll(300,opts)==stop);
        assert(noHero.Step(350,0,0,0,0,0,false,opts)==stop);
        assert(!noHero.serial && noHero.Brace(351)==stop && noHero.style==unsigned(stop));
        assert(noHero.SuppressRoll(352,opts)==stop);
        assert(!noHero.Step(355,0,0,0,0,0,false,opts));
    }
    for(float sink:{0.f,-.01f,-1.f}){
        Impact skim;
        constexpr unsigned stopOnly=0x20000001u;
        assert(!skim.BlockGlideRoll(90,1));
        assert(skim.BlockGlideRoll(100,stopOnly));
        assert(skim.Step(110,0,sink,0,0,0,true,stopOnly));
        assert(skim.style && !skim.serial && skim.Brace(111));
        assert(!skim.Step(180,0,0,0,0,0,true,stopOnly) && skim.Brace(180));
        assert(!skim.Step(270,0,0,0,0,0,true,stopOnly) && !skim.Brace(270));
        assert(!skim.BlockGlideRoll(280,1));
        Impact ordinary;
        ordinary.Step(500,4,sink,0,0,0,true,stopOnly|32);
        assert(ordinary.Step(501,0,0,0,0,0,true,stopOnly|32) && ordinary.style);
    }
    Impact guidedHit;
    assert(!guidedHit.Step(100,4,-18,2,5,6,false,32,true,true));
    assert(!guidedHit.Step(115,4,-2,2,4,6,false,32|0x20000000));
    assert(!guidedHit.Step(130,1,-1,2,4,6));
    assert(guidedHit.Step(350,0,0,2,4,6) && !guidedHit.style);
    Impact shallow;
    assert(!shallow.Step(100,4,-9,2,5,6,false,32,true,true));
    assert(shallow.Step(115,0,0,2,4,6) && !shallow.style);
    for(float vy:{0.f,-1.f,-34.f,-80.f,2.f}){
        for(unsigned opts:{32u,0x20000020u}){
            Impact land;
            land.SprintGlide(100);
            assert(land.SuppressRoll(101,opts));
            assert(!land.Step(120,4,vy,0,1,0,false,opts,true));
            assert(!land.Step(140,2,-1,0,1,0,false,opts));
            assert(land.SuppressRoll(305,opts));
            assert(land.Step(310,0,0,0,0,0,true,opts) && !land.style);
            assert(land.Brace(311) && land.SuppressRoll(311,opts));
            assert(!land.Step(315,0,0,0,0,0,false,opts));
            land.SprintGlide(610);
            assert(land.Step(620,0,0,0,0,0,false,opts) && land.serial==2);
            land.SprintGlide(1000);
            assert(!land.Step(1300,0,0,0,0,0,false,opts));
            land.SprintGlide(1500);
            land.Step(1510,2,10,0,0,0,false,opts);
            assert(!land.Step(1520,0,0,0,0,0,false,opts));
        }
    }
    Impact hit;
    assert(!hit.Step(100,4,-20,2,4,6));
    assert(!hit.Step(120,0,0,2,4,6));
    assert(!hit.Step(180,4,-90,2,5,6));
    assert(hit.Step(205,0,0,2,4,6));
    assert(!hit.Step(206,0,0,2,4,6));
    Impact staleSound=hit;
    assert(!staleSound.TakeSound(506));
    assert(!hit.HideCarried(207));
    assert(hit.TakeSound(207) && !hit.TakeSound(208));
    assert(hit.Weight(300)==1 && hit.Weight(2705)==1 && hit.Weight(2865)==0);
    assert(hit.Brace(2704) && !hit.Brace(2705));
    Impact lateMove=hit;
    lateMove.Step(2205,0,0,2,4,6,true);
    assert(!lateMove.Brace(2205) && lateMove.Weight(2365)==0);
    Impact fading=hit;
    fading.Step(2785,0,0,2,4,6,true);
    assert(fading.Weight(2785)==0.5f);
    hit.Step(510,0,0,2.3,4,6,true);
    assert(hit.Weight(700)==0 && !hit.Brace(510));
    hit.Step(1800,4,-88,0,0,0);
    hit.Step(1820,2,0,0,0,0);
    assert(!hit.Step(1830,0,0,0,0,0));
    assert(hit.serial==1);
    for(unsigned opts:{0x20000020u,0x60000020u}){
        constexpr unsigned style=1;
        flypose::Joint actor[flypose::kJoints]{},posed[flypose::kJoints]{};
        for(auto& joint:actor){joint.q[3]=1; joint.p[1]=.15f;}
        for(int sample=0;sample<=60;sample++){
            LandingPose(actor,posed,1,style,sample/60.f);
            for(auto& joint:posed)for(auto component:joint.q)assert(std::isfinite(component));
        }
        Impact stop;
        Impact boosted;
        boosted.Step(900,4,-8,0,1,0,false,opts & ~32u,true);
        assert(boosted.Step(910,0,0,0,0,0,false,opts & ~32u));
        assert(boosted.style && !boosted.serial);
        Impact expired;
        expired.ArmStop(900);
        assert(!expired.SuppressRoll(1221,opts));
        assert(!expired.Step(1221,0,0,0,0,0,false,opts));
        expired.ArmStop(1400);
        expired.Step(1410,2,10,0,1,0,false,opts);
        assert(!expired.SuppressRoll(1420,opts));
        stop.Step(980,4,-9,0,1,0,false,opts);
        assert(stop.Step(1000,0,0,0,0,0,false,opts));
        assert(stop.TakeSound(1001) && !stop.TakeSound(1002));
        auto reopened=stop;
        reopened.SprintGlide(1010);
        reopened.ResumeGlide();
        assert(!reopened.HideCarried(1011) && !reopened.Weight(1011));
        assert(reopened.Step(1120,0,0,0,0,0,false,opts) && !reopened.style);
        assert(stop.HideCarried(1001) && !stop.HideCarried(1000+stop.Duration()));
        assert(stop.style==style && !stop.serial && stop.Brace(1000));
        assert(stop.SuppressRoll(1001,opts) && !stop.SuppressRoll(1001,0));
        assert(stop.Weight(1000)==0 && stop.Weight(1060)>.4f && stop.Weight(1125)==1);
        assert(!stop.SuppressRoll(1370,opts));
        stop.Step(1010,0,0,0,0,0,true,opts);
        assert(stop.HideCarried(1010) && stop.Brace(1010));
        stop.Step(1150,0,0,0,0,0,true,opts);
        assert(!stop.Brace(1150) && !stop.Weight(1250));
        stop.Step(2300,4,-80,0,1,0,false,opts,true);
        assert(stop.Step(2400,0,0,0,0,0,false,opts) && !stop.style);
    }
    Settings s;
    assert(s.Pack()==(2599u|0x20000000u));
    assert(!Repeat(s.Pack(),2,1) && Repeat(s.Pack(),2,2));
    assert(!Refill(s.Pack(),2,1) && !Refill(s.Pack(),4,0));
    s[3]=true;
    for(int i=0;i<12;i++)assert(Refill(s.Pack(),i,2)==(i==2 || i==4));
    assert(!Refill(s.Pack(),2,0));
    s[1]=false;
    for(int i=0;i<12;++i)for(int j:{0,1,2,254})assert(Refill(s.Pack(),i,j)==(i==4));
    s[1]=true;
    s[0]=false;
    s.speed=100;
    assert(s.Pack()==2560);
    s[0]=true;
    options=s.Pack();
    Gesture g;
    assert(g.Tick(false,true,true,1,0)==Action::Native);
    assert(g.Tick(true,false,true,2,0)==Action::Native);
    assert(g.Tick(true,true,true,100000000,0)==Action::Wait);
    assert(g.Tick(true,false,false,150000000,0)==Action::Wait);
    assert(g.Tick(true,false,false,200000000,0)==Action::Jump);
    assert(g.Tick(true,false,false,210000000,0)==Action::Native);
    assert(g.Tick(true,true,true,300000000,0)==Action::Wait);
    assert(g.Tick(true,false,true,549999999,0)==Action::Wait);
    assert(g.Tick(true,false,true,550000000,0)==Action::Glide);
    assert(g.Tick(true,false,true,650000000,0)==Action::Wait);
    assert(g.Tick(true,false,false,700000000,0)==Action::Wait);
    assert(g.Tick(true,true,true,900000000,0)==Action::Wait);
    assert(g.Tick(false,false,false,999000000,0)==Action::Native);
    uint8_t m[456]{};
    void* row[200]{};
    row[0x238/8]=m;
    m[89]=4;m[248]=0xff;
    motionWrite=velocityWrite=[](void** p){return (Bytes)*p;};
    Update(row);
    assert(m[248]==0xbf);
    m[89]=2;m[341]=2;
    int64_t t=1100000000;
    memcpy(m+184,&t,8);
    jump=[](void* r,Bytes v,void*,void*,void*,int64_t,bool){
        assert(v[341]==1 && readAt<int64_t>(v,176)==1100000000);return r;
    };
    Jump(nullptr,m,nullptr,nullptr,nullptr,1400000000,false);
    assert(m[341]==2 && readAt<int64_t>(m,176)==0);
    {
        auto oldOptions=options.load();auto oldEntity=localEntity.load();
        options=3;localEntity=1;
        gestures[0].motion=m;gestures[0].owner=1;
        int mask=0,registry=0;
        jumpSkill=[](uint32_t id,void*,void*){return id==77;};
        jump=[](void* r,Bytes,void* skills,void* reg,void*,int64_t,bool){
            assert(HasAirJump(77,skills,reg));
            assert(!HasAirJump(1,reg,reg));
            *static_cast<bool*>(r)=HasAirJump(1,skills,reg);return r;
        };
        auto allowed=[&](){bool value=false;Jump(&value,m,&mask,&registry,nullptr,1400000000,false);return value;};
        m[341]=1;assert(allowed() && !jumpMask && mask==0);
        m[341]=2;assert(allowed());
        gestures[0].owner=2;assert(!allowed());gestures[0].owner=1;
        options=1;assert(!allowed());options=3;
        m[89]=4;assert(!allowed());m[89]=0;assert(!allowed());
        m[89]=2;gestures[0]={};jumpSkill=nullptr;options=oldOptions;localEntity=oldEntity;
    }
    uint64_t inputs[184]{};
    air_layout::R.digitalInput=0x3b8;
    air_layout::R.sprintMask=1ull<<54;
    inputs[0x3b0/8]=1ull<<53; // Old offset and bit must never trigger Sprint.
    float vel[]={2,3,-5};
    row[0x68/8]=row;
    terminal=[](void*){return 20.f;};
    actorState=[](void*,uint8_t bit){return bit==37;};
    row[0xf8/8]=m;row[0x158/8]=vel;row[0x50/8]=inputs;
    {
        auto saved=options.load();
        localEntity=1;
        ownerOf=[](void*,uint32_t* id){*id=1;return id;};
        row[0]=row;
        static int64_t now=1083333333;
        simulationTime=[](void*,int64_t* tick){*tick=now;return tick;};
        vel[1]=-20;
        JumpFromFall(row);
        assert(vel[1]==-20);
        now=t;
        vel[1]=-10;
        options=1;
        JumpFromFall(row);
        assert(vel[1]==-10);
        options=saved;
        JumpFromFall(row);
        assert(vel[0]==2 && vel[1]==10 && vel[2]==-5);
        vel[1]=4;
        JumpFromFall(row);
        assert(vel[1]==10);
        now+=16666667;
        vel[1]=3;
        JumpFromFall(row);
        assert(vel[1]==3);
        FallSample sample;
        assert(!sample.Launch(m,t,t,1,-6));
        assert(!sample.Launch(m,t,t,2,8.76f));
        assert(!sample.Launch(m,t,t,3,12));
        localEntity=0;ownerOf=nullptr;row[0]=nullptr;
    }
    simulationTime=[](void*,int64_t* t){return t;};
    glide=[](void**,void*){};
    m[89]=4;
    Glide(row,nullptr);
    assert(vel[0]==2);
    {
        Settings tunable;
        assert(tunable.brake==100 && tunable[6]);
        menu::Step(tunable,menu::BrakeRow,-1);
        assert(tunable.brake==99 && tunable.speed==10 && tunable.power==10);
        for(int j=0;j<120;j++)menu::Step(tunable,menu::BrakeRow,-1);
        assert(tunable.brake==0);
        static int64_t clockNs=0;
        simulationTime=[](void*,int64_t* tick){*tick=clockNs;return tick;};
        ownerOf=[](void*,uint32_t* id){*id=1;return id;};
        row[0]=row; localEntity=1;
        assert(std::abs(TurnMultiplier(-.707f,false,89)-2.78f)<.001f);
        assert(TurnMultiplier(-.12f,false,89)==1);
        assert(TurnMultiplier(1,false,89)==1);
        assert(TurnMultiplier(0,true,50)==2);
        assert(TurnMultiplier(-1,true,0)==1);
        static SteeringView original{};
        original.yaw=90;original.pitch=35;original.roll=40;
        steeringLookup=[](uint32_t,void*)->const SteeringView*{return &original;};
        auto stick=[&](float y){memcpy(reinterpret_cast<Bytes>(inputs)+0x2c4,&y,sizeof y);};
        auto steer=[&](){return AirTimeSteering(1,nullptr,row,inputs);};
        stick(-1);
        auto turn=steer();
        assert(turn!=&original && turn->yaw==270 && turn->pitch==35 && turn->roll==40);
        assert(original.yaw==90 && original.pitch==35);
        localEntity=2;assert(steer()==&original);localEntity=1;
        brakePercent=0;assert(steer()==&original);brakePercent=50;
        stick(0);assert(steer()==&original);
        {
            uint8_t control[0x200]{};
            auto course=[&](){return AirTimeSteering(1,nullptr,row,inputs,control);};
            airCurrents=false;
            assert(course()->yaw==0 && course()->pitch==35 && course()->roll==40);
            float side=.6f;
            memcpy(reinterpret_cast<Bytes>(inputs)+0x2c0,&side,4);
            assert(course()==&original);
            side=0;memcpy(reinterpret_cast<Bytes>(inputs)+0x2c0,&side,4);
            airCurrents=true;assert(course()==&original);airCurrents=false;
            guide::locked=true;assert(course()->yaw==180);guide::locked=false;
            localEntity=2;assert(course()==&original);localEntity=1;
        }
        stick(1);
        diveState=[](void*,uint8_t state){return state==37;};
        auto gate=[&](){return AirTimeDiveInput(row,37,row,row+0xf8/8);};
        assert(!AirTimeDiveInput(row,36,row,row+0xf8/8) && !m[0xe0]);
        assert(gate() && m[0xe0]); // first input, no elapsed time
        m[0xe0]=0;options=s.Pack()|deliberateForward;
        assert(gate() && !m[0xe0]);
        m[0xe0]=1;assert(gate() && m[0xe0]);
        m[0xe0]=0;options=0;assert(gate() && !m[0xe0]);
        options=s.Pack();localEntity=2;assert(gate() && !m[0xe0]);
        localEntity=1;stick(-.707f);
        assert(steer()->yaw==180 && steer()->pitch==35);
        vel[0]=16;vel[2]=0;vel[1]=2;
        ++m[160];
        for(int j=0;j<60;j++){
            clockNs+=16666667;
            Glide(row,nullptr);
            auto vx=vel[0];
            Glide(row,nullptr);
            assert(std::abs(vx-vel[0])<.001f);
        }
        assert(std::abs(vel[0]-16)<.001f && vel[1]==2);
        inputs[0x3b8/8]=1ull<<54;
        Glide(row,nullptr);
        assert(std::abs(vel[0]-160)<.001f);
        stick(0);menu::brakeHeld=false;brakePercent=50;
        for(int j=0;j<30;j++){clockNs+=16666667;Glide(row,nullptr);}
        assert(std::abs(vel[0]-160)<.01f);
        inputs[0x3b8/8]=0;
        Glide(row,nullptr);
        assert(std::abs(vel[0]-16)<.001f);
        brakePercent=100;menu::brakeHeld=true;
        assert(steer()->yaw==270 && steer()->pitch==35);
        for(int j=0;j<30;j++){clockNs+=16666667;Glide(row,nullptr);}
        assert(vel[0]==16);
        vel[0]=0;Glide(row,nullptr);assert(vel[0]==0);
        vel[0]=16;Glide(row,nullptr);assert(vel[0]==16);
        ++m[160];localEntity=2;vel[0]=16;vel[1]=3;Glide(row,nullptr);
        assert(vel[0]==16 && vel[1]==3);
        stick(0);menu::brakeHeld=false;brakePercent=50;
        localEntity=1;
        constexpr float gravityStep=25.f/60.f;
        for(int level:{0,50,100,150,200}){
            ++m[160];sinkPercent=level;vel[1]=-4;
            for(int j=0;j<60;j++){
                Glide(row,nullptr);
                assert(std::abs(vel[1]-gravityStep+(4+gravityStep)*level*.01f)<.0001f);
            }
            for(float back:{-1.f,-.707f,-.15f}){
                stick(back);
                for(int j=0;j<60;j++){
                    Glide(row,nullptr);
                    assert(std::abs(vel[1]-(level==0?gravityStep:-4.f))<.0001f);
                }
            }
            stick(1);Glide(row,nullptr);assert(std::abs(vel[1]+4)<.0001f);
            stick(0);
        }
        sinkPercent=0;vel[1]=-4;inputs[0x3b8/8]=1ull<<54;
        Glide(row,nullptr);assert(std::abs(vel[1]-gravityStep)<.0001f);
        stick(-1);Glide(row,nullptr);assert(std::abs(vel[1]-gravityStep)<.0001f);
        stick(0);
        sinkPercent=100;inputs[0x3b8/8]=0;Glide(row,nullptr);assert(std::abs(vel[1]+4)<.0001f);
        vel[1]=3;
        assert(SinkCorrection(-5,.5f,0)==0 && SinkCorrection(2,0,200)==0);
        localEntity=0;ownerOf=nullptr;row[0]=nullptr;
        simulationTime=[](void*,int64_t* t){return t;};
    }
    Settings replay;
    replay.speed=49;options=replay.Pack();
    inputs[0x3b8/8]=1ull<<54;
    vel[0]=18.7f*4.9f;vel[2]=0;
    ++m[160];
    for(int n=0;n<200;n++){
        if(n && n%5==0)vel[0]=18.7f*4.9f*4.9f;
        Glide(row,nullptr);
        assert(std::abs(vel[0]-18.7f*4.9f)<.01f);
    }
    ++m[160];options=s.Pack();vel[0]=2;vel[2]=-5;
    inputs[0x3b8/8]=1ull<<54;
    for(int i=0;i<1000;++i)Glide(row,nullptr);
    assert(vel[0]==20 && vel[1]==3 && vel[2]==-50);
    inputs[0x3b8/8]=0;
    Glide(row,nullptr);
    assert(vel[0]==2 && vel[1]==3 && vel[2]==-5);
    vel[1]=-8;
    inputs[0x3b8/8]=1ull<<54;
    for(int i=0;i<1000;++i)Glide(row,nullptr);
    assert(vel[1]==-80 && GlideCap(row)==200 && GlideCap(m)==20);
    actorState=[](void*,uint8_t){return false;};
    assert(GlideCap(row)==20);
    actorState=[](void*,uint8_t bit){return bit==37;};
    inputs[0x3b8/8]=0;
    Glide(row,nullptr);
    assert(vel[1]==-8 && GlideCap(row)==20);
    // Replay observed full dive, starting from a sprint cruise, then pull out.
    auto wing=glide;
    vel[0]=18;vel[2]=0;
    inputs[0x3b8/8]=1ull<<54;
    Glide(row,nullptr);
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        v[0]=2.22f;v[1]=-19.18f;v[2]=-1.83f;
    };
    for(int step=0;step<100;++step){
        Glide(row,nullptr);
        assert(vel[0]==0 && vel[2]==0 && std::abs(vel[1]+191.8f)<.01f);
    }
    inputs[0x3b8/8]=0;
    Glide(row,nullptr);
    assert(vel[0]==0 && vel[2]==0 && vel[1]==-19.18f);
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        assert(v[0]==2.22f && v[2]==-1.83f);
        v[0]=2;v[1]=-8;v[2]=-5;
    };
    Glide(row,nullptr);
    assert(vel[0]==2 && vel[1]==-8 && vel[2]==-5);
    assert(DiveTravel(12,12)==1 && DiveTravel(17,7)>0 && DiveTravel(17,7)<1);
    glide=wing;
    // Exercise both input call sites through the actual player row router.
    uint64_t consumer[3]{};
    row[0x2f8/8]=consumer;
    int64_t clock=1800000000;
    row[0]=&clock;
    simulationTime=[](void* p,int64_t*){return static_cast<int64_t*>(p);};
    jumpPressed=glidePressed=[](void* p,uint8_t bit){
        auto words=static_cast<uint64_t*>(p);
        return bool((words[1]&~words[0])&(1ull<<bit));
    };
    auto checkPress=[&](bool j,bool gl){
        Route(row);
        bool a=Press<&jumpPressed,Action::Jump>(consumer,32);
        bool b=Press<&glidePressed,Action::Glide>(consumer,37);
        assert(a==j && b==gl);
    };
    m[89]=2;
    consumer[1]=1ull<<32;
    checkPress(true,false);
    consumer[1]=1ull<<37;
    checkPress(false,true);
    consumer[1]|=1ull<<32;
    checkPress(false,false);
    clock+=100000000;
    consumer[1]=0;
    checkPress(true,false);
    consumer[1]=(1ull<<32)|(1ull<<37);
    checkPress(false,false);
    clock+=250000000;
    checkPress(false,true);
    // Cancel the wing. No automatic reopen, no tap delay, no jump on release.
    m[89]=4;
    consumer[1]=0;
    checkPress(false,false);
    m[89]=2;
    checkPress(false,false);
    consumer[1]=(1ull<<32)|(1ull<<37);
    checkPress(false,true);
    consumer[0]=consumer[1];
    checkPress(false,false);
    consumer[0]=consumer[1]=0;
    checkPress(false,false);
    consumer[1]=1ull<<32;
    checkPress(true,false);
    m[341]=1;
    consumer[1]|=1ull<<37;
    checkPress(false,true);
    m[89]=0;
    consumer[1]=0;
    checkPress(false,false);
    m[89]=2;m[341]=2;
    consumer[1]=(1ull<<32)|(1ull<<37);
    checkPress(false,false);
    consumer[1]=0;
    checkPress(true,false);
    m[89]=4;
    alignas(8) int stamina[10]={123,0x10008,47,100};
    row[0x358/8]=stamina;
    row[0x430/8]=stamina;
    attributeWrite=motionWrite;
    alignas(8) int mana[10]={456,0x10008,14,160};
    row[0x268/8]=mana;
    lookup=[](void* out,uint32_t id,void*)->void*{
        static int def[4]={123,0,0,0};
        def[0]=(id==0x6aa2574e || id==0x17536777)?456:123;
        def[3]=(id==0x04b6aa8b || id==0x6aa2574e)?0:1;
        static_cast<void**>(out)[1]=def;
        return out;
    };
    change=[](void* p,void*,int delta,uint32_t id){
        assert(id==(static_cast<int*>(p)[0]==456?0x6aa2574e:0x04b6aa8b));
        static_cast<int*>(p)[2]+=delta;
    };
    Update(row);
    assert(stamina[2]==100 && mana[2]==160);
    s[1]=false; options=s.Pack();
    stamina[2]=21;mana[2]=8;m[89]=2;m[341]=2;Update(row);
    assert(stamina[2]==21 && mana[2]==8);
    m[89]=4;Update(row);
    assert(stamina[2]==100 && mana[2]==160);
    s[1]=true;options=s.Pack();
    m[89]=2;mana[2]=0;Update(row);assert(mana[2]==160);
    m[89]=4;mana[2]=10;row[0x358/8]=nullptr;Update(row);
    assert(mana[2]==160);
    row[0x358/8]=stamina;
    mana[0]=123;mana[2]=20;stamina[2]=35;Update(row);
    assert(mana[2]==20 && stamina[2]==100);
    mana[0]=456;
    m[89]=0;stamina[2]=31;Update(row);
    assert(stamina[2]==31 && mana[2]==20);
    s[3]=false;options=s.Pack();
    m[89]=4;Update(row);
    assert(stamina[2]==31 && mana[2]==20);
    // A real native depletion must precede a second lift. Holding does not repeat.
    m[89]=4;
    m[248]=0;
    consumer[1]=1ull<<32;
    Route(row);
    assert(Lift(m,clock+500000000)==0);
    m[248]=64;
    ownerOf=[](void*,uint32_t* id){*id=1;return id;};
    localEntity=1;guide::locked=true;
    Update(row);
    assert(!guide::locked && !guide::pinned);
    localEntity=0;ownerOf=nullptr;
    assert(m[248]==0 && Lift(m,clock+500000000)==0);
    consumer[1]=0;
    Route(row);
    consumer[1]=1ull<<32;
    Route(row);
    static uint32_t triggered;
    static uint16_t kind;
    startSkill=[](void* out,void*,void*,uint32_t id,uint16_t type,uint8_t,void*)->void*{
        triggered=id;kind=type;return out;
    };
    StartUpdraft(nullptr,nullptr,nullptr,0,10,32,nullptr);
    assert(!triggered && kind==10);
    canJump=[](void*,uint8_t){return false;};
    assert(!route.repeat && !CanUpdraft(nullptr,9));
    {
        // Join an existing glide after the selector was consumed. The
        // recovery requires a fresh edge and only applies to local Updraft.
        auto savedRoute=route;
        auto savedGestures=gestures;
        ownerOf=[](void*,uint32_t* id){*id=1;return id;};
        localEntity=1;
        m[89]=0;Route(row);m[89]=4;
        Route(row);
        assert(route.recover && !CanUpdraft(nullptr,8));
        assert(CanUpdraft(nullptr,9) && route.repeat);
        StartUpdraft(nullptr,nullptr,nullptr,0,10,32,nullptr);
        assert(triggered==updraftSequence && kind==externalOverride);
        Route(row);assert(!route.recover && !CanUpdraft(nullptr,9));
        localEntity=2;consumer[1]=0;Route(row);
        consumer[1]=1ull<<32;Route(row);
        assert(!route.recover && !CanUpdraft(nullptr,9));
        // A guest identified by the action iterator supplies its own Jump
        // even if the native selector was spent before the host saw it.
        consumer[1]=0;Route(row,1);
        consumer[1]=1ull<<32;Route(row,1);
        assert(route.recover && CanUpdraft(nullptr,9));
        StartUpdraft(nullptr,nullptr,nullptr,0,10,32,nullptr);
        assert(triggered==updraftSequence && kind==externalOverride);
        Route(row,1);assert(!route.recover && !CanUpdraft(nullptr,9));
        ownerOf=nullptr;localEntity=0;
        gestures=savedGestures;route=savedRoute;
    }
    for(int i=0;i<2;i++){
        consumer[1]=0;Route(row);
        clock+=1300000000;
        consumer[1]=1ull<<32;Route(row);
        assert(route.repeat && route.action==Action::Jump);
        assert(CanUpdraft(nullptr,9) && !CanUpdraft(nullptr,10));
        StartUpdraft(nullptr,nullptr,nullptr,0,10,32,nullptr);
        assert(triggered==1216631296 && kind==24);
        StartUpdraft(nullptr,nullptr,nullptr,0,10,37,nullptr);
        assert(!triggered && kind==10);
        assert((Press<&jumpPressed,Action::Jump>(consumer,32)));
        assert(Lift(m,clock)==0);
        m[248]=64;Update(row);
        assert(!route.repeat && m[248]==0 && Lift(m,clock+500000000)==0);
    }
    {
        auto prior=gestures;auto priorRoute=route;auto priorClock=clock;
        Settings limited=s;limited[2]=false;limited.updraftLimit=3;
        options=limited.Pack();
        assert(UpdraftLimit(options)==3);
        m[89]=0;Update(row);m[89]=4;consumer[1]=0;
        for(int i=1;i<=3;i++){
            clock+=1200000000LL;
            m[248]=64;Update(row);
            assert(route.accepted && route.exhausted==(i==3));
            assert(m[248]==(i==3?64:0));
        }
        clock+=1500000000LL;consumer[1]=1ull<<32;Update(row);
        assert(!route.accepted && !route.repeat && route.exhausted && !CanUpdraft(nullptr,9));
        assert(Lift(m,clock)==0);
        limited.updraftLimit=4;options=limited.Pack();Update(row);
        assert(!route.accepted && !route.exhausted && m[248]==0);
        m[248]=64;Update(row);assert(route.exhausted);
        m[89]=2;consumer[1]=0;Update(row);m[89]=4;m[248]=64;Update(row);
        assert(route.accepted && !route.exhausted && m[248]==0);
        gestures=prior;route=priorRoute;clock=priorClock;options=s.Pack();
    }
    s.power=20;options=s.Pack();
    inputs[0x3b8/8]=1ull<<54;
    clock+=500000000;
    Glide(row,nullptr);
    assert(vel[1]==12 && vel[0]==20 && GlideCap(row)==20);
    clock-=500000000;
    s.power=500;
    options=s.Pack();
    assert(Lift(m,clock+500000000)==784 && ((options.load()>>8)&255)==100);
    // Simulate a diving wing that redirects incoming lift into reverse
    // motion. The steering pass must see only the normal glide velocity.
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        if(v[1]>0){v[0]-=v[1];v[2]+=v[1];}
        assert(v[1]>=-20 && v[1]<=0);
    };
    clock+=500000000;
    for(int i=0;i<8;++i){
        Glide(row,nullptr);
        assert(vel[0]==20 && vel[2]==-50 && vel[1]==780);
    }
    vel[1]=900; // replay a higher prediction and reversed heading
    vel[0]=-410;vel[2]=700;
    Glide(row,nullptr);
    assert(vel[0]==20 && vel[2]==-50 && vel[1]==780);
    vel[1]=63; // clipped ascent
    Glide(row,nullptr);
    assert(vel[0]==20 && vel[2]==-50);
    FlightSnapshot snapshot{};
    retained=&snapshot;
    SaveFlight();
    gestures={};flights={};
    RestoreFlight();
    retained=nullptr;
    assert(Lift(m,clock)==784);
    bool rising=false;
    assert(Lift(m,clock,&rising,0)==784 && rising);
    assert(Lift(m,clock,&rising,1)==0 && !rising);
    assert(Lift(m,clock+10000000,&rising,0)==0 && !rising);
    {
        struct Impulse {float x,y,z;uint32_t type;int64_t start,end;uint64_t mask;};
        static_assert(sizeof(Impulse)==40);
        struct {uint8_t header[16];Impulse slots[4];} payload{};
        struct {uint32_t id,pad;int64_t trigger;uint8_t other[0x178];int64_t duration;} actor{updraftSequence,0,clock,{},2250000045LL};
        static_assert(offsetof(decltype(actor),duration)==0x188);
        payload.slots[0]={0,9.16f,0,0,clock-16666667,clock+1891836881,1ull<<37};
        payload.slots[1]={0,9.38f,0,0,clock,clock+2005101919,1ull<<37};
        payload.slots[2]=payload.slots[1];payload.slots[2].mask=0;
        payload.slots[3]=payload.slots[1];payload.slots[3].start-=500000000;
        void* r[16]{};r[1]=&actor;r[3]=m;r[10]=&payload;
        ownerOf=[](void*,uint32_t* id){*id=1;return id;};
        impulseFirst=[](void*,void**,size_t){return true;};
        localEntity=2;
        assert(ApplyImpulse<&impulseFirst>(r,r,sizeof r) && payload.slots[0].y>0);
        localEntity=1;actor.id=0;
        assert(ApplyImpulse<&impulseFirst>(r,r,sizeof r) && payload.slots[1].y>0);
        actor.id=updraftSequence;
        assert(ApplyImpulse<&impulseFirst>(r,r,sizeof r));
        assert(!payload.slots[0].start && !payload.slots[1].start);
        assert(payload.slots[2].y>0 && payload.slots[3].y>0);
        // The second push on a real dive was queued eight ticks late,
        // after the first push was already cancelled.
        auto delayed=Impulse{0,9.38f,0,0,clock+133333336,clock+2138435255LL,1ull<<37};
        payload.slots[0]=payload.slots[1]=delayed;
        payload.slots[1].x=1;
        assert(ApplyImpulse<&impulseFirst>(r,r,sizeof r));
        assert(!payload.slots[0].start && payload.slots[1].x==1);
        delayed.start=clock+actor.duration;delayed.end=delayed.start+1000000000LL;
        assert(!UpdraftImpulse(reinterpret_cast<Bytes>(&delayed),clock,actor.duration));
        localEntity=0;ownerOf=nullptr;
    }
    retained=&snapshot;RestoreFlight();retained=nullptr;
    assert(Lift(m,clock-500000000,&rising,1)==0 && rising);
    assert(Lift(m,clock,&rising,1)==784 && rising);
    assert(Lift(m,clock+500000000,&rising,1)==0 && rising);
    ownerOf=[](void*,uint32_t* id){*id=1;return id;};
    localEntity=1;m[0xe0]=1;
    assert(AirTimeDiveInput(row,37,row,row+0xf8/8) && !m[0xe0]);
    assert(!DiveRequested(m));
    uint8_t wingControl[0x200]{};
    assert(AirTimeDiveInput(row,37,&clock,row+0xf8/8,wingControl,inputs));
    assert(readAt<float>(wingControl,0x194)==-1.f);
    assert(AirTimeSteering(1,nullptr,row,inputs,wingControl)->pitch>=175);
    assert(AirTimeSteering(1,nullptr,row,inputs)->pitch==35);
    assert(Lift(m,clock+2300000000LL,&rising,1)==0 && !rising);
    assert(AirTimeDiveInput(row,37,row,row+0xf8/8) && !m[0xe0]);
    Lift(m,clock+2316666667LL,&rising,0);
    assert(AirTimeDiveInput(row,37,row,row+0xf8/8) && m[0xe0]);
    Lift(m,clock+2333333334LL,&rising,1);
    assert(DiveRequested(m));
    memset(wingControl,0,sizeof wingControl);
    assert(AirTimeDiveInput(row,37,&clock,row+0xf8/8,wingControl,inputs));
    assert(readAt<float>(wingControl,0x194)==0);
    localEntity=0;ownerOf=nullptr;
    retained=&snapshot;RestoreFlight();retained=nullptr;
    Glide(row,nullptr);
    assert(vel[0]==20 && vel[2]==-50 && vel[1]==780);
    // Right-click switches directly to the airborne mover and skips Glide.
    finishMovement=[](void**,void*){};
    FinishMovement(row,nullptr);
    assert(vel[1]==780);
    m[89]=2;
    FinishMovement(row,nullptr);
    assert(vel[1]==0 && vel[0]==20 && vel[2]==-50);
    vel[1]=35;
    FinishMovement(row,nullptr);
    assert(vel[1]==35); // the cancellation was consumed once
    for(float y:{-9.f,0.f,10.f,48.f,796.f}){
        retained=&snapshot;RestoreFlight();retained=nullptr;
        vel[1]=y;
        FinishMovement(row,nullptr);
        assert(vel[1]==(y>12?0:y));
    }
    retained=&snapshot;RestoreFlight();retained=nullptr;
    m[89]=4;
    vel[1]=796;
    auto steering=glide;
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        assert(v[1]==-8);
        v[0]=-25;v[2]=56; // sudden reversal in native steering
    };
    for(int i=1;i<=49;i++){
        clock+=10000000;
        inputs[0x3b8/8]=(i<25)?0:1ull<<54;
        Glide(row,nullptr);
        assert(vel[0]==(i<25?2:20) && vel[2]==(i<25?-5:-50));
        assert(vel[1]>0);
    }
    glide=steering;
    clock-=990000000;
    s.power=10; options=s.Pack();
    clock+=2300000000;
    Route(row);
    assert(Lift(m,clock)==0);
    Glide(row,nullptr);
    assert(vel[1]==-80 && vel[0]==20 && vel[2]==-50);
    consumer[1]=0;Route(row);
    consumer[1]=1ull<<32;Route(row);
    assert(route.repeat && Lift(m,clock+500000000)==0);
    m[89]=0;Route(row);
    assert(Lift(m,clock+500000000)==0);
    {
        // Interleave the host and a joined player with independent input,
        // ability state and wing velocity, as on a listen server.
        auto previousGestures=gestures;auto previousRoute=route;
        auto previousGlide=glide;auto previousClock=clock;
        auto previousSink=sinkPercent.load();
        auto previousOptions=options.load();
        Settings multi;multi.speed=20;multi.power=20;
        options=multi.Pack();sinkPercent=0;
        static void* hostSystem;
        int64_t hostClock=clock;hostSystem=&hostClock;
        ownerOf=[](void* sys,uint32_t* id){*id=sys==hostSystem?1:2;return id;};
        localEntity=1;menu::boostHeld=true;menu::brakeHeld=true;
        glide=[](void**,void*){};
        uint8_t guest[456]{};guest[89]=4;
        uint64_t commands[128]{},buttons[3]{};
        float velocity[]={16,-4,0};
        void* peer[200]{};peer[0]=&clock;peer[0x68/8]=guest;
        peer[0xf8/8]=peer[0x238/8]=guest;peer[0x50/8]=commands;
        peer[0x158/8]=velocity;peer[0x2f8/8]=buttons;
        uint8_t hostMotion[456]{};hostMotion[89]=4;
        uint64_t hostCommands[128]{},hostButtons[3]{};
        float hostV[]={16,-4,0};
        void* host[200]{};host[0]=hostSystem;host[0x68/8]=hostMotion;
        host[0xf8/8]=host[0x238/8]=hostMotion;host[0x50/8]=hostCommands;
        host[0x158/8]=hostV;host[0x2f8/8]=hostButtons;
        Route(host,1);Route(peer,2);
        assert(GuestWing(2,guest) && !GuestWing(1,guest));
        for(int i=0;i<120;++i){
            clock+=16666667;hostClock=clock;
            Glide(host,nullptr);Glide(peer,nullptr);
            assert(hostV[0]==32);
            assert(velocity[0]==16 && std::abs(velocity[1]-25.f/60.f)<.0001f);
        }
        menu::boostHeld=false;commands[0x3b8/8]=1ull<<54;
        Glide(host,nullptr);Glide(peer,nullptr);
        assert(velocity[0]==32 && hostV[0]==16);
        commands[0x3b8/8]=0;Glide(peer,nullptr);assert(velocity[0]==16);
        guest[248]=64;Update(peer,2);
        assert(route.accepted && !guest[248]);
        clock+=500000000;velocity[1]=-10;
        Glide(peer,nullptr);assert(velocity[1]==12);
        clock+=700000000;buttons[1]=1ull<<32;Route(peer,2);
        assert(route.repeat && CanUpdraft(nullptr,9));
        guest[89]=0;Route(peer,2);EndGlide(peer);
        assert(!GuestWing(2,guest));
        hostMotion[89]=0;Route(host,1);EndGlide(host);
        menu::brakeHeld=false;localEntity=0;ownerOf=nullptr;
        gestures=previousGestures;route=previousRoute;clock=previousClock;
        glide=previousGlide;options=previousOptions;sinkPercent=previousSink;
    }
    // Native Updraft with default power has no added lift. Hold the
    // physical boost key while the game's sprint bit is absent.
    ++m[160]; // new glide, no inherited scale
    m[89]=4;m[248]=64;consumer[1]=0;Route(row);
    inputs[0x3b8/8]=0;menu::boostHeld=true;
    vel[0]=12;vel[2]=0;vel[1]=-8;
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        v[0]*=.9f;v[2]*=.9f;
    };
    ownerOf=[](void*,uint32_t* id){*id=1;return id;};
    localEntity=1;
    // Keep the world position frozen across repeated simulation ticks.
    // Stalled travel must never command an automatic 10x to 3x reduction.
    int64_t frozenPosition[3]={};
    row[4]=frozenPosition;
    for(int i=0;i<1000;i++){
        clock+=16000000;
        Glide(row,nullptr);
        assert(std::abs(vel[0]-120)<.01f);
        if(i==0)assert(vel[1]==-4.f);
        if(i==200)vel[0]=12; // lost multiplier on incoming velocity

    }
    row[4]=nullptr;
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        v[0]=10.8f;v[2]=1.f;
    };
    Glide(row,nullptr);
    assert(vel[2]>0 && std::abs(std::hypot(vel[0],vel[2])-120)<.01f);
    menu::boostHeld=false;Glide(row,nullptr);
    assert(vel[0]==10.8f && vel[2]==1.f);
    menu::boostHeld=true;
    glide=[](void** r,void*){
        auto v=static_cast<float*>(r[0x158/8]);
        v[0]=v[2]=0;
    };
    Glide(row,nullptr);
    assert(vel[0]==0 && vel[2]==0);
    vel[0]=20;
    glide=[](void**,void*){};
    Glide(row,nullptr);
    assert(vel[0]==20); // a stop discarded the previous cruise speed
    menu::inp::KeyChord shift{};shift.shift=true;
    assert(menu::ChordScore(shift,3)>=0 && menu::ChordScore(shift,2)<0);
    localEntity=0;ownerOf=nullptr;
    menu::boostHeld=false;m[89]=0;Route(row);
    float damage[4]={0,0,20,1};
    row[3]=m;
    row[10]=damage;
    fallFirst=[](void*,void**,size_t){return true;};
    Landing<&fallFirst>(nullptr,row,0xc8);
    assert(damage[3]==1);
    s[4]=true;options=s.Pack();
    Landing<&fallFirst>(nullptr,row,0xc8);
    assert(damage[3]==0 && damage[2]==20);
    int32_t bridgeData[384]{};
    kiln_controls::Link link;
    link.p=(LONG*)bridgeData;
    bridgeData[37]=91;
    int speed=10;
    assert(link.Field(5,speed,10,100) && speed==100 && bridgeData[37]==0 && bridgeData[5]==100);
    bridgeData[37]=92;
    assert(!link.Field(5,speed,10,100) && speed==100);
    {
        using namespace menu::native;
        menu::Pointer cursor{};
        cursor.have=true;
        auto saved=menu::firstRow;
        for(int first:{0,5}){
            menu::firstRow=first;
            for(int n=first;n<first+8;n++){
                float top=kTitle+menu::RowY(n,kRow+kGap);
                for(float dx:{1.f,kRowW/2,kRowW-1}){
                    cursor.x=kRowX+dx;
                    cursor.y=top+kRow+kGap-5;
                    assert(cursor.In(kRowX,top,kRowW,kRow+kGap-4));
                    assert(!cursor.In(kRowX,top+kRow+kGap,kRowW,kRow+kGap-4));
                    cursor.y=top+kRow+kGap;
                    assert(!cursor.In(kRowX,top,kRowW,kRow+kGap-4));
                }
            }
        }
        menu::firstRow=saved;
    }
    using menu::ShortcutText;
    using menu::inp::MakeBinding;
    assert(ShortcutText(MakeBinding("NoKeys, NoPad")).empty());
    assert(ShortcutText(MakeBinding("Shift, NoPad"))=="Shift");
    assert(ShortcutText(MakeBinding("Alt+F6, NoPad"))=="Alt+F6");
    assert(ShortcutText(MakeBinding("NoKeys, Pad:A"))=="Pad A");
    assert(ShortcutText(MakeBinding("Ctrl+K, Pad:A"))=="Ctrl+K / Pad A");
    auto remap=greeneye::bindings::ActionKeysFromSettings(
        R"({"input":{"keyboardMouse":{"bindings":{"gameplay":[{"id":"Jump","action":{"primary":{"operation":{"type":"Key","id":"J"}}}}]}}}})",{"Jump"},VK_SPACE);
    remap.pad.buttons=0;
    assert(ShortcutText(menu::FromGame(remap))=="J");
    auto both=MakeBinding("F6, Pad:RB+Left");
    assert(ShortcutText(menu::DeviceBinding(both,false))=="F6");
    assert(ShortcutText(menu::DeviceBinding(both,true)).find("F6")==std::string::npos);
    assert(menu::DeviceBinding(MakeBinding("F6, NoPad"),true).Unbound());
    assert(menu::ChordScore(both.keys[0],4)<0 && menu::ChordScore(both.keys[0],0)==0);
    auto openMenu=MakeBinding("Alt+F6, Pad:RB+Right");
    assert(menu::ChordScore(openMenu.keys[0],4)>0 && menu::ChordScore(openMenu.keys[0],0)<0);
    assert(menu::inp::PadHeld(both,{menu::inp::kPadRB|menu::inp::kPadLeft}));
    assert(!menu::inp::PadHeld(openMenu,{menu::inp::kPadRB|menu::inp::kPadLeft}));
    for(uint8_t mask=0;mask<8;mask++){
        assert(glide_travel::Allowed(mask,true)==(mask&5));
        assert(glide_travel::Allowed(mask,false)==mask);
    }
    glide_travel::caster=2;glide_travel::until=5000;
    assert(glide_travel::Channel(glide_travel::sequence,2,2,4000));
    assert(!glide_travel::Channel(0,2,2,4001));
    assert(!glide_travel::Channel(glide_travel::sequence,2,1,4000));
    assert(!glide_travel::Channel(glide_travel::sequence,2,2,5000));
    glide_travel::until=0;
    static_assert(menu::TipWidth(false,6,true)==23);
    static_assert(menu::TipWidth(false,5)>=55 && menu::TipGap>=9);
    static_assert(menu::TipWidth(false,1)>=28 && menu::TipWidth(true,0)>=36);
    Settings fxSettings;
    assert(!fxSettings[10] && !fxSettings[11]);
    assert(menu::SettingName(11)=="Hide hotbar while gliding");
    assert(menu::SettingName(Settings::switches)=="Sprint glide speed");
    bridgeData[41]=2;
    assert(link.Field(9,fxSettings[11]) && fxSettings[11]);
    glide_travel::Requests requestHistory{};
    assert(!requestHistory.Observe(1,7) && !requestHistory.Observe(1,7));
    assert(requestHistory.Observe(1,8) && !requestHistory.Observe(2,8));
    {
        float x=6,z=19;
        StraightFlight drift;
        for(int n=0;n<20;n++)assert(drift.Correct(true,x,z,0,1));
        assert(std::abs(x)<.001 && std::abs(z-std::hypot(6.f,19.f))<.001);
        assert(!drift.Correct(false,x,z,1,0));
        tricks::Chain normal;
        normal.Step(1,true,0,20,true,{0,-20,0},{0,0,1},true);
        flypose::V3 prior{0,-20,0};
        for(int i=0;i<120;i++){
            auto m=normal.At(1+normal.length*i/120);
            auto v=m.Path({0,-20,0},{0,0,i%2?1.f:-1.f});
            assert(std::abs(std::hypot(v.z,v.y)-20)<.001);
            assert(std::hypot(v.y-prior.y,v.z-prior.z)<1.06);
            prior=v;
        }
    }
    static_assert(menu::RowCount==21);
    {
        Settings cfg;
        assert(cfg[12] && cfg[2] && UpdraftLimit(cfg.Pack())==0);
        cfg[2]=false;assert(!(cfg.Pack()&4));
        bridgeData[102]=15;bridgeData[103]=1;
        assert(link.Field(70,cfg.updraftLimit,1,15) && cfg.updraftLimit==15);
        assert(link.Field(71,cfg[12]) && !cfg[12]);
        assert(menu::ValueText(menu::LimitRow,cfg)=="15");
        assert(menu::SettingName(12)=="Landing circle");
        assert(UpdraftLimit(cfg.Pack())==15 && (cfg.Pack()&4));
    }
    {
        int64_t box[]={0,0,0,10240,2560,10240},pos[]={100,2560,100};
        assert(AboveWorld(pos,box));
        pos[0]=10240; assert(!AboveWorld(pos,box));
        pos[0]=100;pos[1]=-1;assert(!AboveWorld(pos,box));
        Settings cfg;
        assert(cfg.heightHalfSeconds==20);
        assert(menu::ValueText(menu::HeightRow,cfg)=="10 s");
        for(int h:{5,6,20,60}){
            int64_t remaining=nativeGrace;
            int ticks=0;
            do{
                remaining=HeightTime(remaining-10000000,ticks==0,true,h);
                ++ticks;
            }while(remaining>0 && ticks<3100);
            assert(ticks==h*50);
        }
        assert(HeightTime(nativeGrace-1,true,false,60)==nativeGrace-1);
        assert(HeightTime(9000000000LL,false,false,60)==nativeGrace);
        assert(HeightTime(0,true,true,60)==0);
        bridgeData[42]=56;
        assert(link.Field(10,cfg.heightHalfSeconds,5,60) && cfg.heightHalfSeconds==60);
        assert(menu::ValueText(menu::HeightRow,cfg)=="30 s");
    }
    assert(strstr(menu::ResourceScope(fxSettings),"double jumps"));
    menu::Step(fxSettings,1,1);
    assert(!strstr(menu::ResourceScope(fxSettings),"double jumps"));
    menu::Step(fxSettings,5,1);
    assert(!fxSettings[5]);
    bridgeData[32+8]=2;
    assert(link.Field(8,fxSettings[5]) && fxSettings[5]);
    fxSettings[6]=false;
    bridgeData[32+12]=2;
    assert(link.Field(12,fxSettings[6]) && (fxSettings.Pack()&0x20000000u));
    menu::Step(fxSettings,6,1);
    assert(fxSettings[8]);
    menu::Step(fxSettings,8,1);
    assert(!fxSettings[8]);
    menu::Step(fxSettings,8,1);
    bridgeData[32+17]=1;
    assert(link.Field(17,fxSettings[8]) && !fxSettings[8]);
    bridgeData[32+17]=2;
    assert(link.Field(17,fxSettings[8]) && fxSettings[8]);
    assert(!fxSettings[6] && !fxSettings[7]);
    assert(!fxSettings[9] && menu::SettingName(9)=="Air currents");
    StraightFlight straight;
    float windX=0,windZ=19;
    assert(!straight.Correct(true,windX,windZ));
    windX=.7f;
    assert(straight.Correct(true,windX,windZ) && windX==0 && windZ>=19);
    windX=1;
    assert(!straight.Correct(false,windX,windZ) && windX==1);
    assert(!straight.Correct(true,windX,windZ) && windX==1);
    windX=windZ=0;
    assert(!straight.Correct(true,windX,windZ) && windX==0 && windZ==0);
    assert(fxSettings.holdMs==250 && menu::SettingName(menu::HoldRow)=="Hold to glide");
    for(int ms:{100,250,700,1000}){
        Gesture shared;
        assert(shared.Tick(true,true,true,0,0,ms)==Action::Wait);
        assert(shared.Tick(true,false,true,ms*1000000LL-1,0,ms)==Action::Wait);
        assert(shared.Tick(true,false,true,ms*1000000LL,0,ms)==Action::Glide);
        assert(shared.Tick(false,true,true,2000000000,0,ms)==Action::Native);
    }
    bridgeData[50]=601;
    assert(link.Field(18,fxSettings.holdMs,100,1000) && fxSettings.holdMs==700);
    assert(fxSettings.sink==100);
    bridgeData[32+16]=1;
    assert(link.Field(16,fxSettings.sink,0,200) && fxSettings.sink==0);
    bridgeData[32+16]=201;
    assert(link.Field(16,fxSettings.sink,0,200) && fxSettings.sink==200);
    menu::Step(fxSettings,menu::SinkRow,1);assert(fxSettings.sink==200);
    assert(fxSettings.knockback==5);
    menu::Step(fxSettings,menu::KnockbackRow,1);
    assert(fxSettings.knockback==5);
    menu::Step(fxSettings,menu::KnockbackRow,-1);
    assert(fxSettings.knockback==4);
    bridgeData[32+15]=1;
    assert(link.Field(15,fxSettings.knockback,0,5) && fxSettings.knockback==0);
    menu::Step(fxSettings,menu::KnockbackRow,-1);
    assert(fxSettings.knockback==0);
    bridgeData[32+15]=6;
    assert(link.Field(15,fxSettings.knockback,0,5) && fxSettings.knockback==5);
    bridgeData[32+14]=2;
    assert(link.Field(14,fxSettings[7]) && (fxSettings.Pack()&deliberateForward));
    menu::Step(fxSettings,7,1);
    assert(!(fxSettings.Pack()&deliberateForward));
    menu::Step(fxSettings,Settings::switches,1);
    assert(fxSettings.speed==11 && fxSettings.power==10);
    menu::Step(fxSettings,Settings::switches+1,1);
    assert(fxSettings.power==20);
    assert(WholePower(144)==140 && WholePower(145)==150 && WholePower(500)==500);
    menu::SprintFx fx;
    auto enabled=fxSettings.Pack();
    fx.Update(900,0,enabled);
    assert(!fx.held && !fx.tunnel && !fx.wave);
    fx.Update(1000,1000,enabled);
    fx.Update(1210,1210,enabled);
    assert(fx.held && fx.wave>0 && fx.tunnel==1);
    fx.Update(1340,1210,enabled);
    fx.Update(1390,1390,enabled);
    assert(fx.start==1000 && fx.wave>.6f);
    fx.Update(2000,2000,enabled);
    assert(!fx.wave && fx.tunnel==1);
    fx.Update(2250,2000,enabled);
    assert(!fx.held && !fx.tunnel);
    fx.Update(2300,2300,enabled);
    fx.Update(2400,2400,enabled);
    assert(fx.wave>0 && fx.tunnel>0);
    fx.Update(2500,2500,0);
    assert(!fx.held && !fx.wave && !fx.tunnel);
    // Exercise both passes on a mock HUD. Check the center and draw budget.
    static int draws=0;
    static float viewport[80]{};
    viewport[0x114/4+2]=1920;viewport[0x114/4+3]=1080;
    menu::beginLayer=[](void* p,const menu::Text*,uint8_t,uint32_t,int32_t,uint32_t){return p;};
    menu::endLayer=menu::end=[](void*){};
    menu::opaque=[](void* p){return p;};
    menu::named=[](void* p,const menu::Text*){menu::Field<void*>(p,8)=viewport;return p;};
    menu::drawImage=[](void*,const float* b,const uint32_t*,const uint64_t* col){
        assert(b[2]>0 && b[3]>0 && (*col&0xff000000));
        assert(b[0]>1020 || b[0]+b[2]<900 || b[1]>655 || b[1]+b[3]<555);
        ++draws;
    };
    GreeneyeHost audioHost{};
    static airburst::Playback buffers{};
    audioHost.keep=[](const char*,size_t size)->void*{return size==sizeof(buffers)?&buffers:nullptr;};
    using namespace airburst;
    assert(Init(&audioHost));
    auto previewModule=reinterpret_cast<HMODULE>(&__ImageBase);
    auto video=FindResourceW(previewModule,MAKEINTRESOURCEW(305),RT_RCDATA);
    assert(video && SizeofResource(previewModule,video)==8+40*320*180*4);
    for(bool hero:{false,true})for(bool stop:{false,true}){
        Settings landing;
        landing[5]=hero;landing[6]=stop;
        assert(menu::HelpIndex(5,landing)==(hero?38:stop?61:62));
        assert(menu::PreviewIndex(5,landing)==(hero?5:stop?6:19));
        assert(menu::PreviewIndex(6,landing)==(stop?6:19));
        int clip=menu::PreviewIndex(5,landing);
        auto resource=FindResourceW(previewModule,MAKEINTRESOURCEW(300+clip),RT_RCDATA);
        assert(resource && SizeofResource(previewModule,resource)>8+20*320*180*4);
    }
    for(int lang=0;lang<15;lang++){
        for(auto& label:menu::translations[lang])assert(!label.empty());
        for(int item=0;item<menu::RowCount;item++){
            int idx=menu::HelpIndex(item,fxSettings);
            assert(idx>=0 && idx<int(std::size(menu::translations[lang])));
            auto lines=menu::Wrap(menu::translations[lang][idx],420,[](int,const std::string& part){assert(!part.empty());});
            assert(lines>0 && lines<=12);
        }
        for(bool female:{false,true})for(int line=1;line<=4;line++){
            int id=ReactionId(lang,female,line);
            assert(line==4?id==105:lang?id>=120 && id<=197:id<120);
            auto take=Load(id,0,1.f);assert(take.data && take.size>10000 && take.size<=capacity);
        }
    }
    assert(menu::VisibleRows()==8);
    menu::Expand(true);assert(menu::VisibleRows()==menu::RowCount+1);
    for(int i=0;i<=menu::RowCount;i++)assert(std::count(std::begin(menu::order),std::end(menu::order),i)==1);
    assert(menu::firstRow==7 && menu::PageCount()==8);
    menu::row=0;menu::ShowSelected();assert(menu::firstRow==0);
    menu::row=14;menu::ShowSelected();assert(menu::firstRow==7);
    menu::pageRows=5;menu::ShowSelected();assert(menu::firstRow==10);
    menu::pageRows=8;menu::Expand(false);
    for(int id:{110,111,112,114,115,116,105}){
        auto voice=Load(id,0,1.f);
        if(id==105)assert(voice.size==44+133848*2);
        assert(voice.data && voice.size>10000 && voice.size<=capacity);
        assert(readAt<uint16_t>(voice.data,20)==1);
        assert(readAt<uint32_t>(voice.data,40)==voice.size-44);
        int maxSample=0;
        for(size_t j=44;j<voice.size;j+=2)
            maxSample=(std::max)(maxSample,std::abs(int(readAt<int16_t>(voice.data,j))));
        assert(maxSample>7500 && maxSample<13500);
        assert(readAt<uint16_t>(voice.data,22)==1 && readAt<uint32_t>(voice.data,24)==24000);
    }
    assert(Gain(R"({"masterVolume":"3f000000","gameVolume":"3e800000"})")==.125f);
    assert(Gain(R"({"masterVolume":"1","gameVolume":"0"})")==0);
    assert(Gain(R"({"masterVolume":0,"gameVolume":0.5})")==0);
    assert(Gain(R"({"masterVolume":0.75,"gameVolume":"1"})")==.75f);
    uint8_t collider[0x54]{};
    collider[0x40]=9;
    assert(!ContactVoxel(nullptr) && !ContactVoxel(collider));
    collider[0x49]=collider[0x50]=1;
    assert(ContactVoxel(collider)==9);
    for(int id:{1,9,56,130,205})assert(&LandingClip(false,uint8_t(id))==&moss);
    for(int id:{0,2,13,57,128,190})assert(&LandingClip(false,uint8_t(id))==&rock);
    for(int id:{1,2,13})assert(&LandingClip(true,uint8_t(id))==&soft);
    for(auto c:{sky,moss,rock,soft}){
        assert(readAt<uint16_t>(c.data,22)==2 && readAt<uint32_t>(c.data,24)==48000);
        auto peak=[&](float gain){
            Mix(buffers.wav[0],c,gain);
            int p=0;
            for(size_t j=44;j<c.size;j+=2)p=(std::max)(p,std::abs(int(readAt<int16_t>(buffers.wav[0],j))));
            return p;
        };
        int full=peak(1);
        assert(full>(c.data==soft.data?600:900) && peak(0)==0 && std::abs(peak(.5f)*2-full)<=1);
        if(c.data==soft.data)assert(peak(.4257f)>250 && peak(.4257f)<290);
    }
    for(auto lens:{q,sideQ})
    for(int elapsed=0;elapsed<1200;elapsed+=16){
        fx.Update(3000+elapsed,3000+elapsed,enabled);
        wingView.stamp=CameraMillis();
        slipDirection=SlipAxis(wingView,lens);
        draws=0;
        menu::DrawSprint(fx,3000+elapsed);
        assert(draws<2305 && (elapsed==0 || draws>0));
    }
    std::cout<<"Rules, tap/hold, movement hooks, sprint release and settings bridge passed\n";
}







