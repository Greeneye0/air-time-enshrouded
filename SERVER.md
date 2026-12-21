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
