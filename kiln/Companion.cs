using System;
using System.Collections.Generic;
using System.IO.MemoryMappedFiles;
using Kiln;

namespace AirTimeControls;
#pragma warning disable KILNX033
public sealed class JumpAndUpdraftOptions
{
    [Comment("Tap Jump again in midair to keep climbing. You can use Double Jump without learning the skill or spending points.")]
    [PreviewImage("previews/double-jumps.png",384,216,24,8)]
    public bool UnlimitedDoubleJumps { get; set; } = true;
    [Comment("When Jump and Glide share a button, tap to jump or hold to glide. A shorter delay opens the glider sooner. Requires Unlimited double jumps.")]
    [Range(100,1000,10,Unit="ms")]
    public int HoldToGlide {get; set;} = 250;
    [Comment("With the skill and a glider, use Updraft every second. Turn this off to use the Updraft Limit.")]
    [PreviewImage("previews/updraft.png",384,216,24,8)]
    public bool UnlimitedUpdrafts { get; set; } = true;
    [Comment("Turn off Unlimited Updrafts to use this limit. Each glide starts with a fresh supply. Guided climbs count too.")]
    [Range(1,15,1)]
    public int UpdraftLimit { get; set; } = 1;
    [Comment("Choose how high each Updraft lifts you. Start at 1× for normal lift and increase gradually near cliffs and low ceilings.")]
    [Range(1,50,1,Unit="x")]
    public double UpdraftPower { get; set; } = 1;
}

public sealed class FlightOptions
{
    [Comment("Hold Sprint to speed up glides and dives. Release it to return to normal speed. Higher speeds may cause lag or jitter.")]
    [Range(1,10,0.1,Unit="x")]
    public double SprintGlideSpeed { get; set; } = 1;
    [Comment("Hold the tight turn control while steering to turn more sharply. At 0% you turn normally. At 100% you turn three times as fast.")]
    [Range(0,100,1,Unit="%")]
    public int TightTurns {get; set;} = 100;
    [Comment("Choose how quickly you lose height while coasting. 0% holds altitude, 100% is normal and 200% doubles the descent rate.")]
    [Range(0,200,1,Unit="%")]
    public int GlideDescent {get; set;} = 100;
    [Comment("Allow wind to push you sideways. Turn this off to fly straight when you release the steering controls.")]
    public bool AirCurrents {get; set;}
    [Comment("After a running jump, release Forward and press it again to dive. Turn this off to dive by holding Forward through takeoff.")]
    public bool RequireFreshForwardPress {get; set;}
    [Comment("Time to descend before an emergency teleport at the world ceiling. The game normally gives you 2.5 seconds. This does not raise the ceiling.")]
    [Range(2.5,30,0.5,Unit="s")]
    public double HeightWarning {get; set;} = 10;
}

public sealed class LandingsOptions
{
    [Comment("Sprint into a landing or finish a guided dive to strike a hero pose. Move to stand up. Turn this off to let Stop on landing choose between a stop and a roll.")]
    [PreviewImage("previews/hero-landing.png",320,180,24,8)]
    public bool HeroLanding {get; set;} = true;
    [Comment("Catch your balance and stop upright. Turn this off to allow a roll. To stop after sprinting or a guided dive, turn Hero landing off.")]
    [PreviewImage("previews/stop-landing.png",384,216,21,8)]
    public bool StopOnLanding {get; set;} = true;
    [Comment("When hosting, choose how far a hero landing pushes nearby enemies. 0 stuns without pushing. 5 gives the strongest push.")]
    [Range(0,5,1)]
    [PreviewImage("previews/knockback.png",384,216,24,8)]
    public int DiveKnockback {get; set;} = 5;
    [Comment("Prevent damage from hard landings, even if you close the glider before reaching the ground.")]
    public bool NoFallDamage { get; set; }
}

public sealed class DisplayAndSoundOptions
{
    [Comment("Show the blue target on the ground while gliding. You can still aim and land with it hidden.")]
    public bool LandingCircle {get; set;} = true;
    [Comment("Hide the hotbar and lower the flight prompts while gliding. The hotbar returns when you land or close the glider.")]
    public bool HideHotbarWhileGliding {get; set;}
    [Comment("Hear your character react to repeated loops and corkscrews.")]
    public bool VoiceLines { get; set; } = true;
}

public sealed class Preferences
{
    [Comment("Turn this off to pause Air Time and keep your settings. To keep it from loading next time, disable both entries in Kiln.")]
    public bool Enabled { get; set; } = true;
    [Comment("Gliding costs no stamina or mana. Repeated jumps are also free when Unlimited double jumps is on. Combat costs still apply.")]
    public bool UnlimitedStaminaAndMana { get; set; }
    [Comment("Choose a fast travel destination on the map while gliding. The map closes and you hover until the cast finishes. Host restrictions still apply.")]
    public bool FastTravelWhileGliding {get; set;}
    public JumpAndUpdraftOptions JumpAndUpdraft { get; set; } = new();
    public FlightOptions Flight { get; set; } = new();
    public LandingsOptions Landings { get; set; } = new();
    public DisplayAndSoundOptions DisplayAndSound { get; set; } = new();
}

#pragma warning restore KILNX033
public sealed partial class Companion : Mod
{

    static readonly string Id = "air-time", Title = "Air Time";
    internal record Field(int Slot, Func<Preferences,int> Read, Action<Preferences,int> Write, int Min, int Max);
    internal static readonly Field[] Fields = {
        new(1,s=>s.Enabled?1:0,(s,v)=>s.Enabled=v!=0,0,1),
        new(2,s=>s.JumpAndUpdraft.UnlimitedDoubleJumps?1:0,(s,v)=>s.JumpAndUpdraft.UnlimitedDoubleJumps=v!=0,0,1),
        new(3,s=>s.JumpAndUpdraft.UnlimitedUpdrafts?1:0,(s,v)=>s.JumpAndUpdraft.UnlimitedUpdrafts=v!=0,0,1),
        new(4,s=>s.UnlimitedStaminaAndMana?1:0,(s,v)=>s.UnlimitedStaminaAndMana=v!=0,0,1),
        new(5,s=>(int)Math.Round(s.Flight.SprintGlideSpeed*10),(s,v)=>s.Flight.SprintGlideSpeed=v/10.0,10,100),
        new(6,s=>s.Landings.NoFallDamage?1:0,(s,v)=>s.Landings.NoFallDamage=v!=0,0,1),
        new(70,s=>s.JumpAndUpdraft.UpdraftLimit,(s,v)=>s.JumpAndUpdraft.UpdraftLimit=v,1,15),
        new(71,s=>s.DisplayAndSound.LandingCircle?1:0,(s,v)=>s.DisplayAndSound.LandingCircle=v!=0,0,1),
        new(7,s=>(int)Math.Round(s.JumpAndUpdraft.UpdraftPower,MidpointRounding.AwayFromZero)*10,(s,v)=>s.JumpAndUpdraft.UpdraftPower=v/10.0,10,500),
        new(8,s=>s.Landings.HeroLanding?1:0,(s,v)=>s.Landings.HeroLanding=v!=0,0,1),
        new(12,s=>s.Landings.StopOnLanding?1:0,(s,v)=>s.Landings.StopOnLanding=v!=0,0,1),
        new(13,s=>s.Flight.TightTurns,(s,v)=>s.Flight.TightTurns=v,0,100),
        new(14,s=>s.Flight.RequireFreshForwardPress?1:0,(s,v)=>s.Flight.RequireFreshForwardPress=v!=0,0,1),
        new(15,s=>s.Landings.DiveKnockback,(s,v)=>s.Landings.DiveKnockback=v,0,5),
        new(16,s=>s.Flight.GlideDescent,(s,v)=>s.Flight.GlideDescent=v,0,200),
        new(17,s=>s.DisplayAndSound.VoiceLines?1:0,(s,v)=>s.DisplayAndSound.VoiceLines=v!=0,0,1),
        new(18,s=>s.JumpAndUpdraft.HoldToGlide,(s,v)=>s.JumpAndUpdraft.HoldToGlide=v,100,1000),
        new(19,s=>s.Flight.AirCurrents?1:0,(s,v)=>s.Flight.AirCurrents=v!=0,0,1),
        new(26,s=>s.FastTravelWhileGliding?1:0,(s,v)=>s.FastTravelWhileGliding=v!=0,0,1),
        new(9,s=>s.DisplayAndSound.HideHotbarWhileGliding?1:0,(s,v)=>s.DisplayAndSound.HideHotbarWhileGliding=v!=0,0,1),
        new(10,s=>(int)Math.Round(s.Flight.HeightWarning*2),(s,v)=>s.Flight.HeightWarning=v*.5,5,60)
    };
    internal static readonly (string id,string label)[] Actions = {
        ("Toggle","Toggle Air Time"),
        ("Menu","Open Air Time settings"),
        ("Boost","Boost or commit while holding left-click"),
        ("Brake","Hold for tight turns"),
        ("Aerobatics","Loop or corkscrew while gliding")
    };
    readonly List<KeyBinding> keys = new();
    readonly List<int> defaults = new();
    readonly int[] last = new int[Fields.Length];
    MemoryMappedFile? file;
    MemoryMappedViewAccessor view = null!;
    ModConfig<Preferences> config=null!;
    Preferences prefs=>config.Value;
    MenuEntry? button;
    bool? displayed;
    int language=-1;
    string languageTag="";
    string Word(int i)=>Words.Get(language,i);
    void RefreshLanguage(){
        string tag=KilnLanguage.Current;
        if(tag==languageTag && language>=0)return;
        languageTag=tag;
        language=Words.Index(tag);
        displayed=null;
        foreach(var key in keys)key.Dispose();
        keys.Clear();
        defaults.Clear();
    }
    int requested;
    long next;

    // Share the map companion's screen selector even across reloads. Keep
    // gameplay bindings overlapping other play actions, including minimap keys.
    internal static void SetScreen(KeyBinding key,string id)
    {
        if(id is not ("Boost" or "Brake" or "Aerobatics"))return;
        const string slot="Greeneye.Kiln.Screen.v1";
        KeyContext screen;
        lock(typeof(KeyContext)){
            var domain=AppDomain.CurrentDomain;
            if(domain.GetData(slot) is KeyContext existing)screen=existing;
            else{
                screen=new KeyContext{Active="play"};
                domain.SetData(slot,screen);
            }
        }
        key.SetContext(screen,"play");
        key.Consume=false;
    }

    public override void OnLoad()
    {
        RefreshLanguage();
        config=Config.Register<Preferences>(ConfigKind.Client);
        for(int i=0;i<Fields.Length;i++) last[i]=Fields[i].Read(prefs);
        
        file=MemoryMappedFile.CreateOrOpen(@"Local\Greeneye."+Id+".Controls.1."+Environment.ProcessId,1536);
        view=file.CreateViewAccessor(0,1536);
        // A fault-disabled instance can leave its mapping alive until GC.
        // Discard pending requests and key overrides before the new handshake.
        view.WriteArray(0,new byte[1536],0,1536);
        if(last[0]==0) view.Write(132,1);
        Context.Tick.Pre+=Tick;
    }

    void ShowSwitch(bool enabled)
    {
        if(displayed==enabled)return;
        string text=Word(enabled?22:21);
        Action click=()=>System.Threading.Interlocked.Exchange(ref requested,enabled?1:2);
        if(button==null)button=Ui.Menus.Add(MenuLocation.PauseMenu,text,click);
        else {button.Text=text;button.OnClick=click;}
        displayed=enabled;
    }

    internal static string DefaultKey(int k)
    {
        // Kiln reserves primary mouse clicks for its UI. An empty Kiln
        // binding inherits the native gesture until a replacement is chosen.
        if (k == 0 || (k & 255) is 1 or 2) return "None";
        uint vk = (uint)(k & 255);
        int mods = k >> 8;
        if (vk == 0) {
            int bit = mods & -mods;
            vk = bit == 1 ? 17u : bit == 2 ? 16u : 18u;
            mods &= ~bit;
        }
        string text=new KeyChord(vk,(KeyMods)mods).ToString();
        try { KeyChord.Parse(text); return text; }
        catch(FormatException){ return "None"; }
    }

    internal static int Keyboard(KeyChord c)
    {
        if (c.VirtualKey > 255) return 0; // wheel events belong to map zoom
        int mod = c.VirtualKey switch { 16 => 2, 17 => 1, 18 => 4, _ => 0 };
        return 1 + ((mod == 0 ? (int)c.VirtualKey : 0) | (((int)c.Mods | mod) << 8));
    }

    internal static string? PadDefault(int bits)
    {
        if(bits==0)return null;
        int main=bits;
        KeyMods mods=0;
        if((bits & ~0x30300)!=0){
            if((bits&0x100)!=0)mods|=KeyMods.PadLB;
            if((bits&0x200)!=0)mods|=KeyMods.PadRB;
            if((bits&0x10000)!=0)mods|=KeyMods.PadLT;
            if((bits&0x20000)!=0)mods|=KeyMods.PadRT;
            main&=~0x30300;
        }
        if((main&(main-1))!=0)return null;
        int n=0;
        while(main>1){main>>=1;n++;}
        string text=new KeyChord((uint)(0x200+n),mods).ToString();
        try{return Pad(KeyChord.Parse(text))==bits?text:null;}
        catch(FormatException){return null;}
    }

    internal static int Pad(KeyChord c)
    {
        if (!c.IsPad) return 0;
        int bits = 1 << ((int)c.VirtualKey-0x200);
        if ((c.Mods & KeyMods.PadLB)!=0) bits |= 0x100;
        if ((c.Mods & KeyMods.PadRB)!=0) bits |= 0x200;
        if ((c.Mods & KeyMods.PadLT)!=0) bits |= 0x10000;
        if ((c.Mods & KeyMods.PadRT)!=0) bits |= 0x20000;
        return bits;
    }

    internal static bool Sync(MemoryMappedViewAccessor view, Preferences prefs, int[] last)
    {
        bool dirty=false;
        for(int i=0;i<Fields.Length;i++){

            var f=Fields[i];
            int want=f.Read(prefs), offset=4*f.Slot;
            if(want!=last[i]){
                view.Write(128+offset,Math.Clamp(want,f.Min,f.Max)-f.Min+1);
                last[i]=want;
            } else if(view.ReadInt32(128+offset)==0){
                int got=view.ReadInt32(offset);
                if(got==want || got<f.Min || got>f.Max)continue;
                f.Write(prefs,got);
                last[i]=got;
                dirty=true;
            }
        }
        return dirty;
    }

    void Tick(in TickInfo tick)
    {
        long now=Environment.TickCount64;
        HeroTick(now);
        if(now<next)return;
        next=now+150;
        if(view.ReadInt32(0)!=1)return;
        int change=System.Threading.Interlocked.Exchange(ref requested,0);
        if(change!=0) Fields[0].Write(prefs,change-1);
        RefreshLanguage();
        // Import the native INI on connection, then mirror acknowledged edits.
        if(Sync(view,prefs,last) || change!=0)config.Save();
        if(view.ReadInt32(132)==0)ShowSwitch(view.ReadInt32(4)!=0);
        while(keys.Count<Actions.Length){
            int i=keys.Count;
            var a=Actions[i];
            int code=view.ReadInt32(256+i*4);
            var bytes=new byte[128];
            if(i<4)view.ReadArray(1024+i*128,bytes,0,128);
            string extra=System.Text.Encoding.UTF8.GetString(bytes).TrimEnd('\0');
            string primary=DefaultKey(code);
            string? padDefault=PadDefault(view.ReadInt32(236+i*4));
            int pos=extra.IndexOf("Pad:",StringComparison.Ordinal);
            if(padDefault!=null && pos>=0)extra=extra.Substring(0,pos).TrimEnd(',', ' ');
            extra=extra.Replace("Pad:","").Replace("NoPad","").TrimEnd(',', ' ');
            if(primary=="None" && code!=0){
                string native=(code==513?"Shift+Mouse1":code==4?"Mouse3":DefaultKey(code));
                extra=native+(extra.Length>0?", "+extra:"");
            }
            string label=Word(23+i)+(extra.Length>0?" ("+extra+")":"");
            var key=padDefault==null
                ? KeyBindings.Register(Id+"."+a.id,primary,null,label,Title)
                : KeyBindings.RegisterSlots(Id+"."+a.id,primary,new Dictionary<string,string>{{"controller",padDefault}},null,label,Title);

            SetScreen(key,a.id);
            keys.Add(key);
            defaults.Add(primary=="None"?0:code);
        }
        for(int i=0;i<keys.Count;i++){
            var key=keys[i];
            int k=Keyboard(key.KeyboardKey);
            view.Write(512+i*4,k==defaults[i]+1?0:k);
            view.Write(768+i*4,Pad(key.PadKey));
        }
    }

    public override void OnUnload()
    {
        Context.Tick.Pre-=Tick;
        button?.Dispose();
        foreach(var key in keys)key.Dispose();
        keys.Clear();
        defaults.Clear();
        view?.Dispose();
        file?.Dispose();
        button=null;
        displayed=null;
        requested=0;
    }
}



