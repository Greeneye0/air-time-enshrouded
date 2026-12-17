// Render an ordinary game binding row within the open settings layer.
bool KeyTip(float x,float y,const inp::Binding& binding,int slot){
    auto& n=greeneye::hints::Game();
    if(!n.row || !n.styleInit)return false;
    alignas(16) uint8_t style[0x78]{},record[greeneye::hints::kRecordSize]{};
    auto name=MakeText(slot?"airTimeSecondTip":"airTimeTip");
    Widget tip;
    named(tip.raw,&name);
    if(auto node=tip.handle()){
        Field<uint16_t>(node,0x6e)=0x0101;
        Field<uint64_t>(node,0x70)=Pack(x,y);
    }
    n.styleInit(style,true);
    style[0x2f]=0;style[0x4c]=1;
    Field<float>(style,0x3c)=1;
    Field<float>(style,0x54)=25.f;
    Field<Text>(style,0x58)=MakeText("");
    greeneye::hints::WriteRecord(record,binding);
    n.row(record,style);
    end(tip.raw);
    return true;
}
float InlineWidth(unsigned char ch){
    if(ch>=224)return 25;
    if(ch>=128)return 15;
    if(std::strchr(" ilI.,'ft",ch))return 7;
    if(std::strchr("MWwm",ch))return 20;
    return 13;
}
// Native SPACE occupies about 55 layout units. Reserve both margins
// explicitly because label rendering can trim a leading space.
constexpr float TipGap=10.f;
constexpr float TipWidth(bool pad,size_t count,bool mouse=false){
    if(mouse)return 23.f;
    return pad?36.f:(std::max)(28.f,10.f*float(count)+6.f);
}
void InlineHelp(float x,float& y,float w,uint8_t* bundle,const std::string& text){
    bool pad=greeneye::hints::PadInUse();
    float pen=0,run=0;
    std::string line;
    auto flush=[&]{
        if(!line.empty())LineAt(x+run,y,w-run,34,line,bundle,0xffe1d8cf);
        line.clear();run=pen;
    };
    auto newline=[&]{flush();pen=run=0;y+=36;};
    struct Tip {inp::Binding binding{};std::string label;float width=0,tail=0;};
    auto tipAt=[&](size_t pos,Tip& tip){
        if(pos+2>=text.size() || text[pos]!='{' || text[pos+2]!='}' ||
           text[pos+1]<'0' || text[pos+1]>='0'+KeyCount)return false;
        auto& b=tip.binding;
        b=DeviceBinding(ShortcutBinding(text[pos+1]-'0'),pad);
        if(b.Unbound())return true;
        b.keyCount=(std::min)(1,b.keyCount);
        b.padCount=(std::min)(1,b.padCount);
        tip.label=ShortcutText(b);
        const auto& k=b.keys[0];
        bool mouse=b.keyCount && k.vk>=VK_LBUTTON && k.vk<=VK_XBUTTON2 &&
                   k.vk!=VK_CANCEL && !k.ctrl && !k.shift && !k.alt;
        auto& nativeHints=greeneye::hints::Game();
        tip.width=nativeHints.row && nativeHints.styleInit ? TipWidth(pad,tip.label.size(),mouse)
                                                         : 14.f*float(tip.label.size());
        if(pos+3<text.size() && std::strchr(".,!?;:)",text[pos+3]))tip.tail=InlineWidth(text[pos+3]);
        return true;
    };
    int slot=0;
    for(size_t p=0;p<text.size();){
        Tip tip;
        if(tipAt(p,tip)){
            p+=3;
            if(!tip.width)continue;
            float cap=tip.width;
            if(pen && pen+TipGap+cap+tip.tail>w)newline();
            flush();
            const float left=pen+(pen?TipGap:0.f);
            if(!KeyTip(x+left,y,tip.binding,slot++))LineAt(x+left,y,cap,34,tip.label,bundle,kAccent);
            pen=left+cap;
            if(p<text.size() && text[p]==' '){++p;pen+=TipGap;}
            else if(p<text.size() && !std::strchr(".,!?;:)",text[p]))pen+=TipGap;
            run=pen;
            continue;
        }
        size_t q=p;
        float size=0;
        do{
            size+=InlineWidth(text[q]);
            do{++q;}while(q<text.size() && (text[q]&192)==128);
        }while(q<text.size() && text[q]!=' ' && text[q]!='{' && size<w-25 && (unsigned char)text[p]<224);
        // Wrap an action and its following glyph together.
        Tip next;
        float reserve=tipAt(q,next) && next.width ? TipGap+next.width+next.tail : 0;
        if(pen && pen+size+reserve>w)newline();
        if(!pen && text[p]==' '){++p;size-=7;}
        line.append(text,p,q-p);pen+=size;p=q;
    }
    newline();
}
