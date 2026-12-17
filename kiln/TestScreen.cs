using System;
using Kiln;
using WorstMap;
using AirTimeControls;
class Check {
 static object? Scope(KeyBinding row)=>typeof(KeyBinding).GetField("Scope",System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic)!.GetValue(row);
 static bool Excluded(KeyBinding a,KeyBinding b){
    var scope=Scope(a)!;
    return (bool)scope.GetType().GetMethod("Excludes")!.Invoke(scope,new[]{Scope(b)})!;
 }
 static void Main(string[] args){
    var mapFirst=args.Length>0?new MapControls.ShortcutContexts():null;
    var loop=KeyBindings.Register("air-time.Aerobatics","MouseMiddle",null,"Loop","Air Time");
    var boost=KeyBindings.Register("air-time.Boost","Shift",null,"Boost","Air Time");
    Companion.SetScreen(loop,"Aerobatics"); Companion.SetScreen(boost,"Boost");
    var map=mapFirst??new MapControls.ShortcutContexts();
    var copy=map.Register("CopyPosition","MouseMiddle","Copy")!;
    var center=map.Register("HallRecenter","Home","Center")!;
    var play=map.Register("Glow","MouseMiddle","Glow")!;
    if(!Excluded(loop,copy)||!Excluded(boost,center)||Excluded(loop,play)||Excluded(loop,boost))throw new Exception();
    Console.WriteLine("PASS map exclusions and same-screen conflicts, map first="+(mapFirst!=null));
 }
}

