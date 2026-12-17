using System;
using System.Threading.Tasks;
using System.Numerics;
using Kiln;
namespace AirTimeControls;

public sealed partial class Companion
{
    internal static PushBack Strength(int level) => Math.Clamp(level,0,5) switch {
        0 => PushBack.None,
        1 => PushBack.VerySmall,
        2 => PushBack.Small,
        3 => PushBack.Normal,
        4 => PushBack.Big,
        _ => PushBack.VeryBig
    };
    Task<ExplosionResult>? wave;
    int lastLanding,lastTime;
    void HeroTick(long now)
    {
        if(wave is { IsCompleted:true } result){
            wave=null;
            if(!result.IsCompletedSuccessfully) Log.Warn("Landing reaction failed "+result.Exception?.GetBaseException().Message);
            else Log.Info("Landing reaction started="+result.Result.Exploded+" "+result.Result.Reason);
        }
        int serial=view.ReadInt32(80);
        int stamp=view.ReadInt32(84);
        if(serial==0 || (serial==lastLanding && stamp==lastTime) || view.ReadInt32(0)!=1)return;
        int age=unchecked((int)now-stamp);
        uint owner=view.ReadUInt32(88);
        var pos=new WorldPosition(view.ReadInt32(92)*.001,view.ReadInt32(96)*.001,view.ReadInt32(100)*.001);
        if(serial!=view.ReadInt32(80))return;
        lastLanding=serial;lastTime=stamp;
        if(age<0 || age>450 || owner==0 || owner>64 || !prefs.Enabled || !prefs.Landings.HeroLanding)return;
        try { GroundImpact(pos); }
        catch(Exception ex){Log.Warn("Ground effect unavailable "+ex.Message);}
        if(!Game.IsHost || wave!=null)return;
        try{
            wave=Explosions.Explode(pos,new ExplosionSpec {
                Owner=new EntityId(owner),Radius=8,Damage=new DamageSetup(),Terrain=null,
                Look=ExplosionLook.None,ExactRadius=true,NoiseRange=0,
                Targets=ExplosionTargets.NotFriends,HitsOwner=false,
                PushBack=Strength(prefs.Landings.DiveKnockback),Reaction=HitReaction.LongStun
            });
        }catch(Exception ex){ Log.Warn("Landing reaction unavailable "+ex.Message); }
    }
    // Read terrain and building faces only. Keep the impact separate from
    // the host reaction so playing a visual cannot excavate or hit anything.
    static WorldPosition? Surface(WorldPosition p,double dx,double dz)
    {
        var ray=Queries.GroundBelow(new WorldPosition(p.X+dx,p.Y+1.05,p.Z+dz),2.1);
        return ray.Ok && ray.Hit is {} hit ? hit.Position : null;
    }
    static void GroundImpact(WorldPosition p)
    {
        if(!Vfx.Available || Surface(p,0,0) is not {} center)return;
        // Ignore missing samples and large steps at ledges and walls.
        const double r=.42;
        float Gradient(double x,double z){
            var a=Surface(center,-x,-z);
            var b=Surface(center,x,z);
            if(a==null || b==null || Math.Abs(a.Value.Y-center.Y)>.38 || Math.Abs(b.Value.Y-center.Y)>.38)return 0;
            return (float)((b.Value.Y-a.Value.Y)/(2*r));
        }
        var up=Vector3.Normalize(new Vector3(-Gradient(r,0),1,-Gradient(0,r)));
        var tilt=Quaternion.Normalize(new Quaternion(Vector3.Cross(Vector3.UnitY,up),1+up.Y));
        var effect=VfxId.Game("vfx_shockwave_enemy_fogger_heavy");
        if(Vfx.IsKnown(effect))
            Vfx.PlayAt(effect,center,rotation:tilt,scale:.68f,lifetime:TimeSpan.FromSeconds(3.2));
    }
}
