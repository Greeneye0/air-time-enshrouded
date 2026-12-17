// Display effective bindings, never INI sentinels for an empty device.
std::string ShortcutText(const inp::Binding& b){
    if(b.Unbound())return {};
    auto raw=inp::BindingToText(b);
    std::string out;
    for(size_t pos=0;pos<raw.size();){
        size_t sep=raw.find(", ",pos);
        auto part=raw.substr(pos,sep-pos);
        if(part!="NoKeys" && part!="NoPad" && part!="None"){
            if(part.starts_with("Pad:"))part.replace(0,4,"Pad ");
            if(!out.empty())out+=" / ";
            out+=part;
        }
        if(sep==std::string::npos)break;
        pos=sep+2;
    }
    return out;
}
inp::Binding FromGame(const greeneye::bindings::Keys& k){
    inp::Binding b{};
    for(int n=0;n<k.count;n++)if(k.vk[n])b.keys[b.keyCount++].vk=uint8_t(k.vk[n]);
    b.pads[0]={k.pad.buttons,k.pad.leftTrigger,k.pad.rightTrigger};
    b.padCount=!b.pads[0].Empty();
    return b;
}
enum Shortcut {ToggleKey,MenuKey,BoostKey,TurnKey,TrickKey,JumpKey,GliderKey,ForwardKey,KeyCount};
inp::Binding ShortcutBinding(int key){
    const inp::Binding* custom[]={&keys.toggle,&keys.open,&boost,&brake,&trick};
    if(key<JumpKey)return *custom[key];
    using namespace greeneye::bindings;
    static ActionKeysCache jump,glideCache,forward;
    auto read=[](ActionKeysCache& cache,const char* name,int vk){
        return FromGame(GameActionKeys(cache,{name},vk,0));
    };
    if(key==JumpKey)return read(jump,"Jump",VK_SPACE);
    if(key==ForwardKey)return read(forward,"MovementUp",'W');
    return read(glideCache,"Glider",VK_SPACE);
}
inp::Binding DeviceBinding(inp::Binding b,bool pad){
    if(pad)b.keyCount=0;
    else b.padCount=0;
    return b;
}
// Spare area after the five entries in each of the bridge's three key
// tables. Leave the existing table offsets and 1536-byte size unchanged.
void PublishShortcuts(volatile LONG* p,ULONGLONG now){
    if(!p)return;
    static ULONGLONG next=0;
    if(p[0] && now<next)return;
    next=now+250;
    bool pad=greeneye::hints::PadInUse();
    for(int i=0;i<KeyCount;i++){
        auto value=ShortcutText(DeviceBinding(ShortcutBinding(i),pad));
        auto dst=reinterpret_cast<char*>(const_cast<LONG*>(p))+288+256*(i/3)+72*(i%3);
        strncpy_s(dst,72,value.c_str(),_TRUNCATE);
    }
}
