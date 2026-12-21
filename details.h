// Shared with the Kiln translation table. Keys index settings, not screen rows.
const std::string& SettingName(int i){return names[i==LimitRow?63:i==12?65:i==HeightRow?59:i==9?44:i==10?53:i==11?57:i==HoldRow?42:i>12?i-4:i];}
int HelpIndex(int i,const Settings& s){
    constexpr int ids[]={29,30,31,14,32,38,39,37,41,45,54,58,66,33,34,36,40,35,43,60,64};
    static_assert(std::size(ids)==RowCount);
    if(i==5 && !s.flags[5])return s.flags[6]?61:62;
    return i==ResourceRow && !s.flags[1]?15:ids[i];
}
std::string ValueText(int i,Settings& s){
    if(i<Settings::switches)return words[s[i]?text::On:text::Off];
    char label[16];SliderLabel(label,i,Slider(s,i));return label;
}
// Keep whole words when possible, and break CJK only at UTF-8 boundaries.
template<class Emit>
int Wrap(const std::string& text,float width,Emit emit){
    size_t start=0;
    int n=0;
    while(start<text.size()){
        size_t p=start,space=start;
        float used=0;
        while(p<text.size()){
            unsigned char ch=text[p];
            float size=ch>=224?25.f:ch>=128?16.f:std::strchr(" ilI.,'ft",ch)?8.f:std::strchr("MWwm",ch)?21.f:14.f;
            if(p>start && used+size>width)break;
            if(ch==' ')space=p;
            used+=size;
            do{++p;}while(p<text.size() && (text[p]&192)==128);
        }
        if(p<text.size() && space>start && text[p]!=' ')p=space;
        emit(n++,text.substr(start,p-start));
        start=p;
        while(start<text.size() && text[start]==' ')++start;
    }
    return n;
}
namespace native {
// Town Portal dynamic UI texture descriptor. Pixels remain resident in
// RCDATA. Refresh the active frame every draw so eviction is harmless.
struct Texture {
    uint64_t flags;
    const void* pixels;
    uint64_t bytes,lo,hi,frame;
    uint32_t width,height;
    uint64_t format;
};
static_assert(sizeof(Texture)==64);
using Upload=uint32_t(*)(void*,const Texture*);
Upload upload{};
uint32_t PreviewTexture(int i,ULONGLONG elapsed){
    if(!upload || !R.uiCtx)return 0;
    auto module=reinterpret_cast<HMODULE>(&__ImageBase);
    auto res=FindResourceW(module,MAKEINTRESOURCEW(300+i),RT_RCDATA);
    if(!res)return 0;
    constexpr unsigned bytes=320*180*4;
    auto size=SizeofResource(module,res);
    if(size<8+bytes || (size-8)%bytes || size>8+60*bytes)return 0;
    auto data=static_cast<const uint8_t*>(LockResource(LoadResource(module,res)));
    if(!data)return 0;
    auto index=elapsed*12/1000%((size-8)/bytes);
    Texture desc{0,data+8+index*bytes,bytes,0x41495254494d4531ULL,readAt<uint64_t>(data,0),index+1,320,180,0x25};
    __try{
        auto ctx=reinterpret_cast<void*(*)()>(R.uiCtx)();
        auto a=ctx?readAt<void*>(ctx,0x10):nullptr;
        auto b=a?readAt<void*>(a,0x58):nullptr;
        auto repo=b?readAt<void*>(b,0xe98):nullptr;
        if(!repo)return 0;
        // A newly submitted texture can return zero until its GPU upload
        // completes. Refresh the last visible frame and prefetch one ahead.
        static uint64_t previous=0,asset=0;
        auto id=upload(repo,&desc);
        if(id){
            previous=index;asset=desc.hi;
            auto next=(index+1)%((size-8)/bytes);
            if(next!=index){
                desc.frame=next+1;desc.pixels=data+8+next*bytes;
                upload(repo,&desc);
            }
        }else if(asset==desc.hi && previous!=index){
            desc.frame=previous+1;desc.pixels=data+8+previous*bytes;
            id=upload(repo,&desc);
        }
        return id;
    }__except(EXCEPTION_EXECUTE_HANDLER){upload=nullptr;Log("Settings preview unavailable");return 0;}
}
}
#include "inline_help.h"
// Preview 19 is the vanilla roll, separate from the settings rows.
int PreviewIndex(int i,const Settings& s){
    if(i==5 && s.flags[5])return 5;
    if(i==5 || i==6)return s.flags[6]?6:19;
    return i==12 || i==LimitRow?0:i>12?i-1:i;
}
void Details(float left,float top,float width,float height,uint8_t* bundle,Settings& s){
    int i=inspecting;
    static int last=-1;
    static ULONGLONG start=0;
    int preview=PreviewIndex(i,s);
    if(last!=preview){start=GetTickCount64();last=preview;}
    float x=left+70,y=top+68,w=width-140;
    auto paragraph=[&](const std::string& value,uint32_t colour){
        y+=34*Wrap(value,w,[&](int n,const std::string& line){
            LineAt(x,y+34*n,w,34,line,bundle,colour);
        });
    };
    paragraph(SettingName(i),kAccent);
    y+=12;
    Rect(x,y,w,1,0x907ab4d4);
    y+=22;
    InlineHelp(x,y,w,bundle,names[HelpIndex(i,s)]);
    y+=24;
    float by=top+height-148;
    auto id=native::PreviewTexture(preview,GetTickCount64()-start);
    if(id && height+top-y>265){
        float mw=(std::min)(w,(height+top-y-188)*16/9);
        float mx=x+(w-mw)*.5f;
        Rect(mx-1,y-1,mw+2,mw*9/16+2,0xff80afce);
        Box box(mx,y,mw,mw*9/16);
        uint64_t colour=Pack(0,1);Field<uint32_t>(&colour,0)=0xffffffff;
        drawImage(box.widget.raw,static_cast<float*>(static_cast<void*>(static_cast<uint8_t*>(box.widget.handle())+0x114)),&id,&colour);
    }
    if(i==Settings::switches){
        int lines=Wrap(names[55],w,[](int,const auto&){});
        y=(std::max)(y,by-34.f*lines-34);
        paragraph(names[55],kAccent);
    }
    if(y+16<by){
        Settings defaults;
        Rect(x,by-16,w,1,0x907ab4d4);
        for(int n=0;n<2;++n){
            LineAt(x,by+42*n,w-110,36,names[46+n],bundle,0xffe1d8cf);
            LineAt(x+w-100,by+42*n,110,36,ValueText(i,n?defaults:s),bundle,kWhite);
        }
    }
}
