#pragma once
#include <mmsystem.h>
#include "shared/voicepack.h"
#pragma push_macro("min")
#undef min
#include "shared/adpcm.h"
#pragma pop_macro("min")
#include <cstdlib>
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"advapi32.lib")
extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace airburst {
// Steam stores fractional sliders as the hexadecimal bits of a float.
inline float Slider(const std::string& text,const char* key){
    auto at=text.find(key);
    if(at==std::string::npos)return 1;
    auto colon=text.find(':',at);
    if(colon==std::string::npos)return -1;
    auto start=text.find_first_not_of(" \t\r\n\"",colon+1);
    if(start==std::string::npos)return -1;
    auto token=text.substr(start,text.find_first_of("\" ,}\t\r\n",start)-start);
    float v;
    if(token.size()==8 && token.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos){
        uint32_t bits=uint32_t(std::strtoul(token.c_str(),nullptr,16));
        memcpy(&v,&bits,4);
    }else{
        char* end=nullptr;
        v=std::strtof(token.c_str(),&end);
        if(end==token.c_str() || *end)return -1;
    }
    return std::isfinite(v) && v>=0 && v<=1?v:-1;
}
inline float Gain(const std::string& text){
    auto master=Slider(text,"\"masterVolume\""),game=Slider(text,"\"gameVolume\"");
    if(master==0 || game==0)return 0;
    return master<0 || game<0?-1:master*game;
}
inline std::wstring SettingsFile(){
    wchar_t steam[1024]{};
    DWORD size=sizeof(steam),account=0;
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",RRF_RT_REG_SZ,nullptr,steam,&size))return {};
    size=sizeof(account);
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam\\ActiveProcess",L"ActiveUser",RRF_RT_REG_DWORD,nullptr,&account,&size) || !account)return {};
    return std::wstring(steam)+L"\\userdata\\"+std::to_wstring(account)+L"\\1203620\\remote\\user_settings.json";
}
inline float GameGain(bool speech=false){
    static std::wstring path;
    static float effects=1,voice=1;
    float& last=speech?voice:effects;
    if(path.empty())path=SettingsFile();
    if(path.empty())return last;
    HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return last;
    DWORD size=GetFileSize(f,nullptr),got=0;
    std::string text(size<=1024*1024?size:0,' ');
    bool ok=!text.empty() && ReadFile(f,text.data(),size,&got,nullptr) && got==size;
    CloseHandle(f);
    if(ok && text.find_last_not_of(" \r\n\t")!=std::string::npos && text[text.find_last_not_of(" \r\n\t")]=='}'){
        float v=speech?Slider(text,"\"masterVolume\"")*Slider(text,"\"voiceVolume\""):Gain(text);
        if(v>=0)last=v;
    }
    return last;
}
struct Clip {const uint8_t* data=nullptr;DWORD size=0;float volume=0;};
inline Clip sky,moss,rock,soft;
constexpr DWORD capacity=401324;
// The currently playing buffer survives a DLL reload. Only write the idle
// one, and swap after Windows accepts the new sound.
struct Playback {unsigned active;alignas(4) uint8_t wav[2][capacity];};
inline Playback* playback=nullptr;
inline Clip Load(int id,DWORD expected,float volume){
    auto module=reinterpret_cast<HMODULE>(&__ImageBase);
    auto res=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(res && !expected)expected=SizeofResource(module,res);
    if(!res || expected<44 || expected>capacity || SizeofResource(module,res)!=expected)return {};
    auto src=static_cast<const uint8_t*>(LockResource(LoadResource(module,res)));
    if(!src || memcmp(src,"RIFF",4))return {};
    if(id>=110 && id<=197){
        // Town Portal mono IMA takes are already normalized to a 0.30 peak.
        static std::vector<uint8_t> decoded[88];
        auto& wav=decoded[id-110];
        if(wav.empty())wav=adpcm::ToPcm(src,expected);
        if(wav.size()<44 || wav.size()>capacity)return {};
        return {wav.data(),DWORD(wav.size()),volume};
    }
    if(memcmp(src+36,"data",4))return {};
    return {src,expected,volume};
}
inline bool Init(const GreeneyeHost* host){
    if(!host->keep)return false;
    playback=static_cast<Playback*>(host->keep("air-time.playback.1",sizeof(Playback)));
    sky=Load(101,218924,.45f);
    moss=Load(102,324524,.45f);
    soft=Load(103,153644,.08f);
    rock=Load(104,401324,.45f);
    return playback && sky.data && moss.data && rock.data && soft.data;
}
inline void Mix(uint8_t* dest,const Clip& c,float gain){
    memcpy(dest,c.data,c.size);
    auto samples=reinterpret_cast<int16_t*>(dest+44);
    for(size_t i=0;i<(c.size-44)/2;i++)samples[i]=int16_t(samples[i]*(c.volume*gain));
}
inline bool Start(const Clip& c,bool interrupt,bool speech=false){
    if(!playback || !c.data)return false;
    auto gain=GameGain(speech);
    if(gain<=0)return false;
    unsigned slot=(playback->active^1u)&1u;
    auto dst=playback->wav[slot];
    Mix(dst,c,gain);
    if(PlaySoundW(reinterpret_cast<LPCWSTR>(dst),nullptr,SND_ASYNC|SND_MEMORY|SND_NODEFAULT|(interrupt?0:SND_NOSTOP)))
        {playback->active=slot;return true;}
    return false;
}
// December 15 terrainMaterials hardness=soft and soft building cells
// (building id + 128). Unknown or non-voxel collisions use the hard sound.
inline bool SoftVoxel(uint8_t id){
    switch(id){
        case 1:case 9:case 10:case 11:case 12:case 25:case 39:case 41:case 45:
        case 46:case 56:case 58:case 70:case 75:case 77:case 79:case 80:case 88:
        case 95:case 101:case 103:case 104:case 105:case 108:case 110:case 111:
        case 114:case 130:case 205:return true;
        default:return false;
    }
}
inline const Clip& LandingClip(bool ordinary,uint8_t voxel){
    return ordinary?soft:SoftVoxel(voxel)?moss:rock;
}
inline bool Female(){
    auto path=SettingsFile();
    if(path.empty())return true;
    path.resize(path.find_last_of(L"/\\")+1);
    WIN32_FIND_DATAW info{};
    auto h=FindFirstFileW((path+L"character*.ksd").c_str(),&info);
    if(h==INVALID_HANDLE_VALUE)return true;
    FILETIME latest{};std::wstring file;
    do{
        if(CompareFileTime(&info.ftLastWriteTime,&latest)>0){
            latest=info.ftLastWriteTime;file=info.cFileName;
        }
    }while(FindNextFileW(h,&info));
    FindClose(h);
    FILE* f=nullptr;
    if(_wfopen_s(&f,(path+file).c_str(),L"rb"))return true;
    std::vector<uint8_t> bytes(65536);
    auto n=fread(bytes.data(),1,bytes.size(),f);fclose(f);
    int index=voicepack::VoiceIndex(voicepack::FromSave(bytes.data(),n));
    return index<0 || voicepack::Female(index);
}
inline int ReactionId(int lang,bool female,int line){
    if(line==4)return 105;
    if(lang<=0 || lang>=15)return (female?110:114)+line-1;
    // Simplified and Traditional Chinese share one Mandarin performance.
    int pack=lang-(lang>=11);
    return 120+(pack-1)*6+(female?0:3)+line-1;
}
inline bool Speak(int line,int lang){
    if(line==4)return Start(Load(105,0,1.f),true,true);
    return line>=1 && line<=3 && Start(Load(ReactionId(lang,Female(),line),0,1.f),true,true);
}
inline void Play(){Start(sky,false);}
}
