// Splash fans outward from below the wing, sticks to the lens, then runs
// down under gravity. Use the same non-interactive layer as the sprint wind.
void DrawSplash(ULONGLONG elapsed){
    static const Text name=MakeText("airTimeSplash");
    Layer layer(&name);
    Parent parent(&name);
    if(!parent.widget.handle())return;
    auto screen=reinterpret_cast<float*>(static_cast<uint8_t*>(parent.widget.handle())+0x114);
    float w=screen[2],h=screen[3],t=elapsed*.001f;
    if(w<100 || h<100)return;
    uint32_t white=0;
    auto paint=[&](float x,float y,float width,float height,unsigned rgb,float a){
        if(a<.01f || x>w || y>h || x+width<0 || y+height<0)return;
        float box[]={screen[0]+x,screen[1]+y,width,height};
        uint64_t c=0x3f80000000000000ULL|rgb|(uint64_t(a*255)<<24);
        drawImage(parent.widget.raw,box,&white,&c);
    };
    auto bead=[&](float x,float y,float r,float length,float a){
        int slices=r>h*.009f?12:6;
        float dy=2*r/slices;
        for(int k=0;k<slices;k++){
            float v=2*(k+.5f)/slices-1;
            float half=r*std::sqrt(1-v*v);
            paint(x-half,y+v*r,2*half,dy+.35f,0x195532,a);
            paint(x-half*.86f,y+v*r,1.72f*half,dy+.25f,0x39ac91,a*.85f);
        }
        paint(x-.48f*r,y-.47f*r,.48f*r,.24f*r,0x9deaeb,a*.83f);
        if(length>0)for(int j=0;j<8;j++){
            float s=j/8.f,half=r*(.16f+.19f*s+.06f*std::sin(15*s));
            float bend=.29f*r*std::sin(6.283f*s);
            paint(x+bend-half,y-length*(1-s),2*half,length/8+.4f,0x389579,a*(.32f+.43f*s));
        }
    };
    unsigned seed=551;
    auto random=[&](){seed=1664525*seed+1013904223;return float(seed>>8)/16777216.f;};
    for(int i=0;i<32;i++){
        bool second=i>=11;
        float age=t-(second?3.03f:.66f)-(second?1.04f:.36f)*random();
        float edge=.009f+.121f*random(),y=.05f+.83f*random();
        float r=h*(.005f+.025f*random())*(second?1.f:.78f),drip=.11f+.24f*random(),life=3.4f+1.2f*random();
        float a=.78f*Clamp((life-age)/1.2f,0,1);
        float splinter=random()*2-1,spread=.7f+1.7f*random();
        if(age<0 || a<.01f)continue;
        float f=Clamp(age/.23f,0,1),run=Clamp((age-.4f-.12f*splinter)/3.2f,0,1);
        float x=w*(.5f+(i%2?1:-1)*(.5f-edge)*f*f);
        float top=h*(.60f+(y-.60f)*f*f+.075f*std::sin(f*3.14159f));
        float trail=h*drip*run*run*(2-run);
        float bloom=std::sin(3.14159f*Clamp((age-.23f)/.21f,0,1));
        spread*=1+.55f*bloom;
        r*=1+.32f*bloom;
        r*=.12f+.88f*f*f;
        bead(x,top+trail,r*(1-.38f*run),trail,a);
        if(f==1){
            bead(x,top,r*(.62f+splinter*.3f),0,a*.7f);
            bead(x+spread*r,top-r*1.8f*splinter,r*.29f,0,a);
            bead(x+splinter*r,top+.64f*r,r*.68f,0,a);
            bead(x-spread*r,top+2.7f*r*splinter,r*.17f,0,a);
            if(i%3==0)bead(x+splinter*1.1f*r,top+.4f*trail,r*.45f,trail*.4f,a*.7f);
        }
    }
}
