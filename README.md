# Air Time 1.0.3

Unlimited gliding and double jumps, tighter turns, aerial tricks and a choice of landings for Enshrouded. [Download Air Time](https://github.com/Greeneye0/air-time-enshrouded/releases/latest).

**Advanced → Height warning** gives the local player 10 seconds to descend after crossing the upper world limit. Choose 2.5 seconds (vanilla) through 30 seconds in half-second steps. Changes apply on the next crossing. The world size, build limits and other boundaries are unchanged. Remote servers can still enforce their own countdown.

Kiln can distinguish flight shortcuts from map-only actions when both companions support the shared screen context. Older map companions can still flag shared bindings. Native flight controls work independently of Kiln.

**Controls** — F6 or RB + D-pad Left pauses or resumes Air Time. Alt+F6 or RB + D-pad Right opens settings. While gliding, click the left stick for Sprint, hold LB for tighter turns or click the right stick for a trick. Hold LT to pin a target and press the left stick to commit. Higher sprint speeds may cause lag or jittering.

**Hide hotbar while gliding** — Off by default. In Advanced, turn this on to make room for the centered flight controls at the bottom of the screen. The hotbar returns automatically after flight. The Aerial maneuver prompt shows your current binding.

**Fast travel while gliding** — Off by default under Advanced. Choose a normal fast travel destination on the map. The map closes and your character hovers during the spell. Other travel restrictions and host rules still apply.

**Updraft limit** — Turn off Unlimited updrafts and choose 1–15 uses per glide under Advanced. One keeps the normal limit. Guided climbs draw from the same supply. You still need the Updraft skill.

**Landing circle** — Turn this off under Advanced to hide the blue ground marker. You can still pin a spot and start a guided dive. In Kiln, look under Display and Sound.

**Guided dive (experimental)** — Look down while gliding. The native pickaxe highlight follows eligible voxel surfaces up to 500 m away. Hold left-click to pin the spot and keep flying manually. Release to aim again. To commit, press GlideBoost (Shift by default) while still holding left-click. If already sprinting, release Shift and press it again. Once committed, release both buttons. A HUD notice appears during the run. Press any key or steer with the stick to take control immediately. A direction held at commitment is ignored until you release and press it again or change direction. You can also click again to cancel, use Updraft to climb out, or close the glider normally.

Guidance banks with the equipped glider and your Tight Turns setting, accounts for sideways drift, and waits until the wing is nearly vertical before sprinting. With repeat updrafts available it can use the native skill automatically to clear a low turn or set up a second approach. It estimates the lift from Updraft Power and checks actual height before diving. For a close target inside the turn radius, the glider can fly past the mark and circle back. Close targets and targets behind the wing stay selectable down to 1.5 m below you. Very low approaches may still run out of room. It keeps the pinned spot through automatic climbs. A manual Updraft cancels guidance. Normal skill and resource requirements apply. Each approach allows up to six automatic attempts.

The guided dive uses the existing hero landing setting. The native highlight uses an 8 m radius to match the hero landing area. Terrain must be loaded before a spot can be marked. The terrain query ignores props, creatures and buildings. Normal collisions and your existing hero landing and fall damage settings still apply. Hotbar selection stays available. Left-click item use is blocked while gliding with targeting active. The modifier follows GlideBoost in standalone and Kiln. If the native cursor is unavailable, targeting stays off.

## Installation

**Solo and player-hosted co-op** — Download **Air-Time-1.0.3.zip** for every player, including the host. Close the game before updating. Keep your INI and custom bindings.

**Dedicated multiplayer** — Players use the same client ZIP. The administrator also needs **Air-Time-Server-1.0.3.zip** on the server for repeat Updrafts, level flight and boost.

* Standalone — copy dbgcore.dll and the greeneye folder from the ZIP into the game folder so greeneye/air-time/mod.json sits beside air-time.dll.
* Kiln — install the Greeneye runtime in Kiln, import the same ZIP intact and enable both Air Time entries in your client profile. Settings and Keys connect during play. The companion is optional and provides Hero landing visuals and enemy reactions. With it off, the native menu and INI still work.

* Linux and Steam Deck (Proton) — Follow LINUX.txt in the client ZIP for the loader and Steam launch options.

Restart the game after installation. Air Time checks the game’s code and component layouts at startup. If a patch changes a required movement hook, Air Time skips activation. Optional features with failed checks stay off. The Greeneye Loader log lists the failed checks. Keep your settings and check for an updated build.

## Settings and languages

Alt+F6 opens seven common controls. Hover a setting or select it with the controller to see its explanation and assigned controls in the right panel. Unbound actions are hidden. The landing previews switch between the hero pose, upright stop and normal roll as you change the two options. Expand **Advanced** for descent, air currents, tight turns, the Forward input check, hold timing, landing styles, knockback and voice lines. Existing values and bindings are preserved. The menu, approach notices and speech follow the game text language. An optional Language key under [Menu] in the INI accepts auto, en, fr, it, de, es, ja, ko, pl, pt, ru, zh-hans, zh-hant, tr, uk or th.

Kiln groups the same 21 settings under General, Jump and updraft, Flight, Landings, and Display and sound. Select a row to read its English description and compare your value with the default. Use Keys to rebind actions. Both menus save to the same Air Time INI. The in-game menu works independently of Kiln.

Guided approaches forecast 1.5 seconds of travel in 50 ms steps, including pitch, turn rate and dive speed. They check the expected route and alternate turns against terrain and solid objects visible to the game’s physics query. If all three routes are obstructed, steering returns to you. Thin objects and structures missing from collision queries can still interrupt flight.

## Glider tricks

Click the **middle mouse button** during a glide for one loop. Steer left or right as you click for a corkscrew in that direction. Release and click again after the maneuver finishes. The camera stays upright. Leave clearance around the wing because the flight path moves through the world. A guided run or an active Updraft takes priority.

Sprint loops carry your entry speed through a wider arc. Diving loops start on the downward trajectory and pull through in 1.33 seconds. Allow room below and ahead of the glider before starting one. The trick count survives brief interruptions in flight updates and resets after a confirmed landing.

Rebind **Loop or corkscrew while gliding** in Kiln or set `Aerobatics=Mouse3, Pad:RS` under `[Keys]`. With the Air Time compatibility update for The Worst Map Mod, Shift + middle mouse is reserved during glides. You can still use a different Aim Ping binding in flight. Ground and world map pings are unchanged. Both versions include the same tricks. Try mixing them in one uninterrupted glide. Turn off **Voice lines** in Alt+F6 or Kiln to disable the entire joke, including its visuals. Muting Master or Player Voice also suppresses it. After the twentieth trick triggers the finale, all reactions take a 30-minute break for this game session. Both voice packs share the Two Waves finale. The first three reactions use localized f1 and m4 performances selected from the most recently saved character’s voice pack. Simplified and Traditional Chinese share Mandarin audio.

## Tight turns

Hold **Back** (S by default) and steer left or right to turn faster while gliding. Back still pulls up at the normal rate, including during a turn. Release Back for normal steering. You can keep Shift held and use Updraft. Air Time adds no braking or speed penalty during the turn.

Adjust **Tight turns** in Alt+F6 or Kiln. The slider scales the glider’s normal yaw rate from 1× at 0% to 3× at 100%. The default is 100% (3×). At 0%, steering uses the normal rate. Actual turn speed also depends on steering input. Existing AirBrakes settings and GlideBrake bindings carry over. The extra shortcut is called Hold for tighter turns in Kiln. Kiln passes both the turn and boost keys through to the game.

## Sprint effects

Starting a glide sprint sends a pressure ring out perpendicular to your flight path. It lasts just over half a second and fires once per sprint. The wind streaks follow your direction of travel. The tunnel is strongest from behind and fades when you look down or around. The effect uses soft streaks and leaves the scene itself sharp.

Sprint effects are built in with or without Kiln. The three retired INI switches are ignored.

Air burst sound plays Sky Pulse when sprint starts. Custom sprint and landing clips play through Windows audio while the game has focus. Each clip uses the saved Master and Game volume levels at playback start. Changes apply to the next sound. Updraft uses the game’s own sound and visuals.

## Glide landings

Enable **Stop on landing** to catch a step and wave your arms for balance on any glide landing that does not trigger the hero pose. A quiet landing clip plays once. Your held item disappears locally during recovery. Movement releases the pose and restores the item. Your selected slot stays the same. This option starts on and ignores the retired BalanceArms key. With Hero landing off, this also applies to sprint landings and guided dives. Turn both settings off to allow the normal roll.

## Glide descent

The explainer accepts images, GIFs and video excerpts at build time. For example, run `python compile_preview.py 5 media/Air-Time-Hero-Pose.mp4 --hero-landing` before building to rebuild the Hero landing preview. The converter uses FFmpeg to embed a silent 320 × 180 loop of up to five seconds. For other footage, use `--zoom` for a centered crop or omit both framing options. Kiln shows text descriptions in the details panel.

**Air currents** defaults to Off. Air Time keeps the wing on course while the turn controls are neutral and aligns steady glide movement with the wing. You can still pitch up or dive. Steering and guided approaches take control immediately. Turn it on for normal drift. This setting does not disable environmental wind or change the visual trails.

Set **Glide descent** in Alt+F6 or Kiln, or use `GlideDescent` under `[AirTime]`. At 0% a settled glide holds altitude even when holding Back or turning with Back. At 100% (default) the usual descent is unchanged. At 200% the wing loses altitude twice as fast. This applies while cruising, turning and sprinting. Manual pitch, Updraft and guided approaches take priority. To land at 0%, dive or close the glider.

## Hero landing

Hero landing starts enabled. Toggle it in Alt+F6 or Kiln. Sprint into any glide landing to trigger the pose and shockwave, even on a level approach or at 1x speed. A guided final dive also qualifies at 16 m/s downward within 8 m of the target. Release movement as you touch down for a 2.5-second kneel in place. Movement after the initial impact releases the pose. Separate sprint landings can trigger again within 1.3 seconds.

* Hero landing plays Mossy Ledge on soft voxels and Bedrock on harder surfaces. Unknown surfaces default to Bedrock. Normal jumps stay unchanged.
* Greeneye alone provides the local pose and stops forward roll travel. No skill purchase or equipped item is required. The normal fall damage setting still applies.
* With Kiln, a dive kicks up stones and leaves a short-lived dark impact mark with a brief blue flash. The game renders the effect in the world. Air Time samples the voxel surface and slope without changing terrain. If the surface or effect service is unavailable, it skips the visual.
* **Dive knockback** in Alt+F6 or Kiln sets the native push strength for manual and guided hero landings. Level 5 is the new default and strongest push. Level 4 restores the previous strength. Level 0 keeps the stun alone. These are game presets, so distance varies by enemy. Standalone saves `DiveKnockback` for later use with the Kiln companion.
* In a locally hosted world the companion requests a zero-damage 8 m push and long stun against enemies using the host's faction rules. No terrain edit is requested. The radius can reach through walls. Reactions depend on the target. A prone animation and exact stun duration are not guaranteed. Joining another server does not grant authority to apply this effect.

## Controls

* Unlimited double jumps works even without the Double Jump skill. Turning it off restores the normal skill requirement. Your skill tree and points stay unchanged. With unlimited jumps enabled, an air jump during a fall cancels the descent and launches you upward at 10 m/s. When Jump and Glider share Space, tap again to keep jumping or hold for 0.25 seconds to glide. Adjust **Advanced → Hold to glide** from 100 to 1000 ms (GlideHoldMs in the INI). After cancelling a glide, tap Space to reopen it immediately while falling. Landing restores normal jump controls. Extra jumps fire on release with a minimum 0.2 seconds between jumps. Separate actions keep their normal bindings.
* **Require fresh Forward press** starts off. Forward (W by default) starts pitching down as soon as the glider accepts input, even when held through takeoff. Turn the switch on for the vanilla running takeoff behavior. Release Forward and press again to dive. The INI key is RequireDeliberateForward. With Unlimited updrafts enabled, press Forward during Updraft to end the remaining upward impulses and start diving without closing the wing. A manual Updraft cancels guidance and applies full pull-up for the one-second boost. The wing rotates faster through its normal pitch range. If you were already holding Forward, release it and press again to start a new dive. The game still controls the native animation and pitch rate.
* Use the usual Updraft control repeatedly while gliding. Release and press again after at least a second. Each press requests the game’s own Updraft action with its usual equipment, skill and resource checks. Cancelling the glider during Updraft clears excess upward velocity. Gliding drains stamina by default.
* Updraft power scales vertical lift from 1x to 50x in whole steps. Each successful use adds power to the native boost. High settings can launch you hundreds of metres in one second. Added lift tapers off near 2,500 m world altitude to stay below the observed 2,560 m upper boundary. This does not limit ordinary jumps or prevent terrain collisions. The multiplier controls lift, so height varies with momentum and terrain.
* Hold Shift (GlideBoost) or Sprint during a glide for faster horizontal flight and dives. The camera follows sprint turns and dives while you look around freely. Holding Shift maintains horizontal speed during ordinary gliding and through Updraft. Pitch into a steep dive to ease off forward movement. At full dive you descend vertically with or without Shift. Ease out of the dive to resume forward travel. The multiplier stays fixed during world-loading pauses. At high speeds, the game can pause movement while new terrain loads. Try 5x if this happens at 10x. Updraft power controls lift independently. Release to slow down. The multiplier starts at 1x and goes up to 10x. Release Shift before landing. A boosted dive can reach the ground very quickly even with fall damage disabled.
* Alt+F6 opens settings during normal gameplay. Click the switches and drag a slider. Esc closes. **Unlimited stamina & mana** refills both while gliding. It also covers jumps when Unlimited double jumps is enabled. Combat costs still apply. The existing UnlimitedStamina setting carries over. Ground movement is unaffected. No fall damage independently prevents damage on landing. Both options start off.
* Switch Air Time off to pause its effects. Disable both entries in the launcher to skip loading next time. For standalone, move the mod folder outside greeneye with the game closed.

Settings persist in greeneye/air-time/air-time.ini. With the game closed, edit OpenMenu, GlideBoost, GlideBrake, Aerobatics or Toggle under [Keys] to rebind. F6 toggles Air Time. Alt+F6 opens settings. GlideSpeedTenths under [AirTime] uses 10 for normal and 100 for 10x. UpdraftPowerTenths keeps its original units for compatibility. Values from 10 to 500 round to the nearest multiple of 10. Kiln key overrides apply while the companion is connected. Sprint, Jump and Glider follow the game's bindings.

## Dedicated servers (experimental)

1. Stop the Windows server and back up the world and existing INI. Every player installs the matching client ZIP on their PC. A player hosting from the game uses only the client ZIP.
2. Extract the server ZIP beside `enshrouded_server.exe`. Check for `dbgcore.dll` and `greeneye/air-time/` containing `mod.json` and `air-time.dll`. Keep a newer compatible Greeneye loader if installed. The server runs standalone without Kiln controls.
3. Start the server once. Check `greeneye/loader.log` for “Dedicated server ready”. Stop it before editing `greeneye/air-time/air-time.ini`. Restart after changes.
4. Match the flight settings on each PC. The server applies one set of rules to everyone. Settings do not sync automatically. Use the game's Sprint binding.

For level flight, 3.2× boost, 10× lift and unlimited Updrafts, set these example values under `[AirTime]` on both sides.

```ini
GlideDescent=0
GlideSpeedTenths=32
UpdraftPowerTenths=100
Updrafts=1
AirCurrents=0
UnlimitedStamina=1
```

For three Updrafts per glide use `Updrafts=0` and `UpdraftLimit=3`. Match DoubleJumps, NoFallDamage and GlideHoldMs too. Updraft still requires the skill. Test near the ground first. A stock server can override flight and fall protection even when your client shows them as enabled.

Tested on a local Windows dedicated server with one guest. Simultaneous players, mixed installations and Linux servers remain unverified. To uninstall, stop the server and move the air-time folder outside greeneye. Keep the loader if other mods use it.

## Building from source

Run `test.bat` and `build.bat` with Visual Studio 2022 Build Tools, the x64 C++ tools and Windows SDK installed. The standalone DLL and manifest appear in `bin/loader`. Use them with Greeneye Loader. No Kiln SDK is needed for this build.

Run `build-server.bat` for the standalone server DLL in `build/dedicated`. For the optional companion, run `./kiln/build.ps1 -Kiln <path-to-installed-kiln>` with the .NET 10 SDK installed. Run `python package.py <previous-universal-zip>` using a trusted Greeneye release such as Radiance 1.2.3 for the loader and its two support files. Run `./verify.ps1 -ctl <path-to-kilnctl.exe>` to test a separate profile. The optional cross-mod test takes the map mod's MapControls.cs path via `./kiln/TestScreen.ps1 -MapControls <path>`.
