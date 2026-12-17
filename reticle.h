void DrawRunNotice(bool blocked){
    auto* bundle=Field<uint8_t*>(*root,kBundle);
    if(!bundle)return;
    static const Text name=MakeText("airTimeRun");
    Layer layer(&name);
    Parent top(&name);
    if(!top.widget.handle())return;
    const auto* screen=reinterpret_cast<const float*>(static_cast<uint8_t*>(top.widget.handle())+0x114);
    float x=screen[0]+screen[2]*.5f-272,y=screen[1]+screen[3]*.095f;
    Rect(x,y,544,74,0xb51c120d);
    LineAt(x+18,y+5,510,32,names[blocked?19:17],bundle,kAccent);
    LineAt(x+18,y+36,510,32,names[blocked?20:18],bundle,kWhite);
}
void GuideFrame(bool allow){
    auto now=CameraMillis();
    if(!allow || now>guide::wingUntil || !guide::ray || !guide::nativeReady){
        if(guide::activeUntil.exchange(0))guide::Cancel();
        return;
    }
    if(!filteredWindow && !HookWindow())return;
    guide::activeUntil=now+240;
    if(guide::Confirm(boostHeld,now))Log("Guided dive committed");
    static bool noticeFault=false;
    if((guide::locked || now<guide::blockedUntil) && !noticeFault){
        __try {DrawRunNotice(!guide::locked);}
        __except(EXCEPTION_EXECUTE_HANDLER){
            noticeFault=true;
            Log("Guided dive notice stopped after a drawing fault");
        }
    }
}
