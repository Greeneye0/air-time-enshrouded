#pragma once
// Simulation and UI run at different rates. Only the UI owns the envelope.
// Tolerate missing samples between prediction ticks without repeating the burst.
struct SprintFx {
    ULONGLONG start=0;
    bool held=false;
    float wave=0, tunnel=0;
    void Update(ULONGLONG now,ULONGLONG sample,unsigned opts){
        if(!(opts&1)){*this={};return;}
        auto age=sample ? now-(std::min)(sample,now) : 10000ULL;
        if(age<90 && !held)start=now;
        held=age<155;
        float t=start?float(now-start):10000.f;
        wave=t<560 ? t/560.f : 0;
        tunnel=start ? Clamp(t/205.f,0,1)*Clamp((245.f-float(age))/155.f,0,1) : 0;
    }
};

// A single non-interactive layer. The light falls off both sides of the
// pressure front. Draw directly into the parent without creating controls.
void DrawSprint(const SprintFx& fx,ULONGLONG now){
    static const Text name=MakeText("airTimeSlipstream");
    Layer layer(&name);
    Widget widget;
    named(widget.raw,&name);
    opaque(widget.raw);
    struct CloseWidget {Widget& w; ~CloseWidget(){end(w.raw);}} close{widget};
    if(!widget.handle())return;
    const auto* screen=reinterpret_cast<const float*>(static_cast<uint8_t*>(widget.handle())+0x114);
    float w=screen[2],h=screen[3],cx=w*.5f,cy=h*.56f;
    if(!(w>100 && h>100 && w<20000 && h<20000))return;
    float unit=h/1080.f;
    uint32_t white=0;
    auto quad=[&](float x,float y,float width,float height,float opacity,uint32_t rgb=0xffefd4){
        if(opacity<.002f || x>=w || y>=h || x+width<=0 || y+height<=0)return;
        float gapX=(std::max)(0.f,std::abs(x+width*.5f-cx)-width*.5f);
        float gapY=(std::max)(0.f,std::abs(y+height*.5f-cy)-height*.5f);
        opacity*=Clamp((std::hypot(gapX,gapY)/h-.077f)*28,0,1);
        if(opacity<.002f)return;
        float box[]={x+screen[0],y+screen[1],width,height};
        uint64_t color=0x3f80000000000000ULL|rgb|(uint64_t(opacity*255+.5f)<<24);
        drawImage(widget.raw,box,&white,&color);
    };
    const auto dir=CurrentSlip();
    if(!dir.stamp || CameraMillis()-dir.stamp>350)return;
    float side=std::hypot(dir.x,dir.y);
    float sx=side>.0001f ? dir.x/side : 1.f, sy=side>.0001f ? dir.y/side : 0.f;
    float rear=dir.Behind();
    // Orient the condensation disc perpendicular to travel. Its first
    // tangent lies in the screen plane, the second turns with the wing.
    constexpr float tau=6.2831853f;
    if(fx.wave>0){
        float t=fx.wave;
        float fade=Clamp(t*10,0,1)*(1-t);
        float radius=.105f+.95f*t;
        float behind=.035f+.38f*t;
        float strength=.42f+.58f*std::abs(dir.z);
        for(int i=0;i<384;++i){
            float a=tau*i/384,cosA=std::cos(a),sinA=std::sin(a);
            float mist=.5f+.28f*std::sin(a*13+3*t)+.22f*std::sin(a*27-6*t);
            float r=radius*(1+.023f*mist);
            float depth=1-dir.z*behind-side*r*sinA;
            if(depth<.24f)continue;
            float f=h*.84f/depth;
            float radial=r*cosA,along=r*sinA*dir.z-behind*side;
            float dx=-sy*radial+sx*along,dy=sx*radial+sy*along;
            float x=cx+dx*f,y=cy+dy*f;
            float d=unit*4+f*r*.017f;
            float opacity=fade*strength*(.5f+.5f*mist)*Clamp((depth-.24f)*4,0,1);
            // Fade where the near half of a side-on ring crosses the player.
            opacity*=Clamp((std::hypot(x-cx,y-cy)/h-.05f)*19,0,1);
            quad(x-d*.5f,y-d*.5f,d,d,.32f*opacity);
            float cloud=d*(2+2*mist);
            quad(x-dir.x*d-cloud*.5f,y-dir.y*d-cloud*.5f,cloud,cloud,.043f*opacity,0xffdfae);
            if(i%2==0)quad(x-dir.x*3*d-d*.5f-dx*f*.085f,y-dir.y*3*d-d*.5f-dy*f*.085f,d,d,.1f*opacity);
        }
    }
    if(fx.tunnel<=0)return;
    float time=float(now%100000)*.001f;
    float strength=fx.tunnel*(1+.6f*fx.wave)*(.22f+.78f*rear);
    for(int i=0;i<48;i++){
        float a=i*2.399963f;
        float x=std::cos(a),y=std::sin(a);
        float edge=(std::min)(cx/(std::abs(x)+.0001f),(y>0?h-cy:cy)/(std::abs(y)+.0001f));
        float phase=std::fmod(i*.618f+time*(1.5f+.1f*(i%8)),1.f);
        float f=strength*phase*(1-phase)*4;
        float length=.11f+.022f*(i%6);
        float lead=.73f+phase*.48f;
        // Optical flow at this point on the lens. Viewed broadside,
        // the wind sweeps parallel to the wing instead of radiating out.
        float vx=x*edge*dir.z-dir.x*h*.84f,vy=y*edge*dir.z-dir.y*h*.84f;
        float mag=std::hypot(vx,vy);
        if(mag<.01f)continue;
        vx/=mag;vy/=mag;
        float px0=cx+x*edge*.82f,py0=cy+y*edge*.82f;
        for(int j=0;j<14;j++){
            float u=j/14.f,dist=edge*(lead-.82f-u*length);
            float size=unit*(6+2*(i%5))+edge*length*.07f;
            float px=px0+vx*dist,py=py0+vy*dist;
            if(std::hypot((px-cx)/cx,(py-cy)/cy)<.50f)continue;
            size*=.55f+.45f*rear;
            quad(px-size*.5f,py-size*.5f,size,size,.033f*f*(1-u));
            float thin=unit*2+edge*length*.072f;
            quad(px-thin*.5f,py-thin*.5f,thin,thin,.055f*f*(1-u),0xfff6ea);
        }
    }
}
#include "splatter.h"
void SprintFrame(ULONGLONG now,bool visible,bool voices){
    static SprintFx fx;
    auto previous=fx.start;
    unsigned opts=options.load();
    fx.Update(now,sprintSample.load(),opts);
    if(visible && fx.start && fx.start!=previous && inp::GameHasFocus())
        airburst::Play();
    static bool unavailable=false;
    const bool reactionsOn=voices && (opts&1);
    if(!reactionsOn)tricks::splash=0;
    if(tricks::cue.load()){
        bool enabled=tricks::reactions->Ready(now,reactionsOn);
        if(!enabled || (visible && inp::GameHasFocus())){
            int line=tricks::cue.exchange(0);
            bool played=enabled && airburst::Speak(line,language);
            if(tricks::reactions->Finish(now,line,played))tricks::splash=now;
            if(line==4){
                Log("Trick finale %s",played?"played":!reactionsOn?"disabled":!enabled?"cooldown":"inaudible");
                tricks::Acknowledge();
            }
        }
    }
    auto splash=tricks::splash.load();
    bool wet=splash && now-splash<8700 && (opts&1);
    if(!visible || unavailable || !(wet || fx.wave>0 || fx.tunnel>0))return;
    __try {
        if(fx.wave>0 || fx.tunnel>0)DrawSprint(fx,now);
        if(wet)DrawSplash(now-splash);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){
        unavailable=true;
        Log("Sprint overlay stopped after a drawing fault");
    }
}


