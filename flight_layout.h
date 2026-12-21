#pragma once
#include "shared/layout.h"
#include "flight_signatures.h"

namespace air_layout {
struct Addresses {
#define AIR_MEMBER(name, pattern, delta, follow, ref) uint8_t* name{};
    AIR_SITES(AIR_MEMBER)
#undef AIR_MEMBER
    uint8_t* ray{};
    uint8_t* objectRay{};
    size_t clientHandle{};
    size_t digitalInput{};
    uint64_t sprintMask{};
};
inline Addresses R;

inline void Resolve(layout::Table& t){
    R={};
    t.Declare("airJump","Double jump without purchased skill");
    t.Requires("airJump","core");
    t.Declare("bar","bar");
    t.Declare("camera","camera");
    t.Declare("core","core");
    t.Declare("nativeSprint","Replicated Sprint");
    t.Requires("nativeSprint","core");
    const auto bit=t.Enum("Sprint","nativeSprint","keen::ecs::PlayerInputType","Sprint");
    R.digitalInput=t.Field("heldInput","nativeSprint","keen::ecs::PlayerInput","fromClient.digitalInput");
    if(bit>0 && bit<64 && R.digitalInput && R.digitalInput<=0x5c8-8)
        R.sprintMask=1ull<<bit;
    t.Declare("dive","dive");
    t.Declare("gear","gear");
    t.Declare("height","height");
    t.Declare("impulse","impulse");
    t.Declare("pose","pose");
    t.Declare("resources","resources");
    t.Declare("target","target");
    t.Declare("tips","tips");
    t.Declare("travel","travel");
    t.Declare("tricks","tricks");
    t.Declare("turn","turn");
    t.Requires("bar","core");
    t.Requires("camera","core");
    t.Requires("dive","core");
    t.Requires("gear","pose");
    t.Requires("height","core");
    t.Requires("impulse","core");
    t.Requires("pose","core");
    t.Requires("resources","core");
    t.Requires("target","dive");
    t.Requires("tips","core");
    t.Requires("travel","core");
    t.Requires("tricks","pose");
    t.Requires("turn","core");
#ifndef AIR_DEDICATED
    R.clientHandle=t.Code("clientHandle","core",
        "44 39 BF ?? ?? ?? ?? 75 0C 4C 39 7C 24 58 75 05 C6 06 01",3,
        "48 8B 44 24 50 8B 48 04 89 8F ?? ?? ?? ?? 48 8B 8F A8 00 00 00",10,0x200,0x1000000);
#endif
    // Reject changed component layouts before installing any writers.
    t.Check("DynamicLocomotion.size",t.Size("DynamicLocomotion.size","core","keen::ecs::DynamicLocomotion")==0x1c8,"component size changed");
    t.Check("Velocity.size",t.Size("Velocity.size","core","keen::ecs::Velocity")==0xc,"component size changed");
    t.Check("PlayerInput.size",t.Size("PlayerInput.size","core","keen::ecs::PlayerInput")==0x5c8,"component size changed");
    t.Check("Actor.size",t.Size("Actor.size","core","keen::ecs::Actor")==0xef8,"component size changed");
    t.Check("MovementCollider.size",t.Size("MovementCollider.size","core","keen::ecs::MovementCollider")==0x54,"component size changed");
    t.Check("PlayerState.size",t.Size("PlayerState.size","core","keen::ecs::PlayerState")==0x68,"component size changed");
    t.Check("flags",t.Field("flags","core","keen::ecs::DynamicLocomotion","flags")==0xf8,"component changed");
    t.Check("gliderUpstreamFactor",t.Field("gliderUpstreamFactor","core","keen::ecs::DynamicLocomotion","gliderUpstreamFactor")==0x188,"component changed");
    t.Check("gliderUpstreamUpwardsFactor",t.Field("gliderUpstreamUpwardsFactor","core","keen::ecs::DynamicLocomotion","gliderUpstreamUpwardsFactor")==0x18c,"component changed");
    t.Check("state",t.Field("state","core","keen::ecs::DynamicLocomotion","state")==0x59,"component changed");
    t.Check("lastStateSwitchTime",t.Field("lastStateSwitchTime","core","keen::ecs::DynamicLocomotion","lastStateSwitchTime")==0xa0,"component changed");
    t.Check("takeOffTime",t.Field("takeOffTime","core","keen::ecs::DynamicLocomotion","takeOffTime")==0xb0,"component changed");
    t.Check("lastJumpTime",t.Field("lastJumpTime","core","keen::ecs::DynamicLocomotion","lastJumpTime")==0xb8,"component changed");
    t.Check("isGliderForwardInputDeliberate",t.Field("isGliderForwardInputDeliberate","core","keen::ecs::DynamicLocomotion","isGliderForwardInputDeliberate")==0xe0,"component changed");
    t.Check("jumpCount",t.Field("jumpCount","core","keen::ecs::DynamicLocomotion","jumpCount")==0x155,"component changed");
    t.Check("gliderTurbulence",t.Field("gliderTurbulence","core","keen::ecs::DynamicLocomotion","gliderTurbulence")==0x190,"component changed");
    t.Check("outsideSafeZoneCountdown",t.Field("outsideSafeZoneCountdown","height","keen::ecs::PlayerState","outsideSafeZoneCountdown")==0x20,"component changed");
    t.Check("playerStateMask",t.Field("playerStateMask","height","keen::ecs::PlayerState","playerStateMask")==0x34,"component changed");

    // The reference RVA in the generated table is for offline comparison only.
    constexpr auto group_view="camera";
    constexpr auto group_orbitView="camera";
    constexpr auto group_viewFn="camera";
    constexpr auto group_terminal="core";
    constexpr auto group_first="core";
    constexpr auto group_more="core";
    constexpr auto group_glide="core";
    constexpr auto group_finishMovement="core";
    constexpr auto group_ownerOf="core";
    constexpr auto group_motionWrite="core";
    constexpr auto group_velocityWrite="core";
    constexpr auto group_simulationTime="core";
    constexpr auto group_actorState="core";
    constexpr auto group_impulseFirstFn="core";
    constexpr auto group_terminalFn="core";
    constexpr auto group_glideFn="core";
    constexpr auto group_finishMovementFn="core";
    constexpr auto group_diveState="dive";
    constexpr auto group_fallFirst="core";
    constexpr auto group_fallMore="core";
    constexpr auto group_equipmentVisibility="gear";
    constexpr auto group_equipmentVisibilityFn="gear";
    constexpr auto group_zoneTick="height";
    constexpr auto group_zoneTickFn="height";
    constexpr auto group_impulseFirst="impulse";
    constexpr auto group_impulseMore="impulse";
    constexpr auto group_startSkill="core";
    constexpr auto group_canJump="core";
    constexpr auto group_jumpPressed="core";
    constexpr auto group_glidePressed="core";
    constexpr auto group_jump="core";
    constexpr auto group_startSkillFn="core";
    constexpr auto group_canJumpFn="core";
    constexpr auto group_jumpPressedFn="core";
    constexpr auto group_jumpFn="core";
    constexpr auto group_rollA="core";
    constexpr auto group_rollB="core";
    constexpr auto group_rollAFn="core";
    constexpr auto group_submitPose="pose";
    constexpr auto group_submitPoseFn="pose";
    constexpr auto group_lookup="resources";
    constexpr auto group_change="resources";
    constexpr auto group_attributeWrite="resources";
    constexpr auto group_updateFx="target";
    constexpr auto group_playFx="target";
    constexpr auto group_moveFx="target";
    constexpr auto group_stopFx="target";
    constexpr auto group_findFx="target";
    constexpr auto group_updateFxFn="target";
    constexpr auto group_cancelTip="tips";
    constexpr auto group_divider="tips";
    constexpr auto group_cancelTipFn="tips";
    constexpr auto group_gate0="travel";
    constexpr auto group_gate1="travel";
    constexpr auto group_gate2="travel";
    constexpr auto group_jumpSkill="airJump";
    constexpr auto group_skillFn="airJump";
    constexpr auto group_gate3="travel";
    constexpr auto group_gate4="travel";
    constexpr auto group_gate5="travel";
    constexpr auto group_gate6="travel";
    constexpr auto group_gate0Fn="travel";
    constexpr auto group_drawWing="tricks";
    constexpr auto group_drawWingFn="tricks";
    constexpr auto group_steeringLookup="turn";
    constexpr auto group_steeringLookupFn="turn";
#define AIR_FIND(name, pattern, delta, follow, ref) \
    { auto at=t.Function(follow ? #name ".caller" : #name,group_##name,pattern,delta); \
      R.name=follow ? t.CallTarget(at) : at; \
      if(follow){ \
          t.Derived(#name,group_##name,R.name ? R.name-t.Src().base : -1,"invalid call target"); \
          if(at)t.Sites(#name,{uint32_t(at+1-t.Src().base)},4); \
      } }
    AIR_SITES(AIR_FIND)
#undef AIR_FIND

    // A matching instruction sequence must call the independently resolved callee.
    t.Check("jumpSkill",R.skillFn && R.jumpSkill && t.FunctionOf(R.jumpSkill)==R.jumpFn &&
        t.CallTarget(R.jumpSkill)==R.skillFn,"jump skill check changed");
    t.Check("view",R.viewFn && t.CallTarget(R.view)==R.viewFn,"unexpected callee");
    t.Check("orbitView",R.viewFn && t.CallTarget(R.orbitView)==R.viewFn,"unexpected callee");
    t.Check("drawWing",R.drawWingFn && t.CallTarget(R.drawWing)==R.drawWingFn,"unexpected callee");
    t.Check("submitPose",R.submitPoseFn && t.CallTarget(R.submitPose)==R.submitPoseFn,"unexpected callee");
    t.Check("steeringLookup",R.steeringLookupFn && t.CallTarget(R.steeringLookup)==R.steeringLookupFn,"unexpected callee");
    t.Check("diveState",R.actorState && t.CallTarget(R.diveState)==R.actorState,"unexpected callee");
    t.Check("updateFx",R.updateFxFn && t.CallTarget(R.updateFx)==R.updateFxFn,"unexpected callee");
    t.Check("impulseFirst",R.impulseFirstFn && t.CallTarget(R.impulseFirst)==R.impulseFirstFn,"unexpected callee");
    t.Check("impulseMore",R.impulseFirstFn && t.CallTarget(R.impulseMore)==R.impulseFirstFn,"unexpected callee");
    t.Check("equipmentVisibility",R.equipmentVisibilityFn && t.CallTarget(R.equipmentVisibility)==R.equipmentVisibilityFn,"unexpected callee");
    t.Check("startSkill",R.startSkillFn && t.CallTarget(R.startSkill)==R.startSkillFn,"unexpected callee");
    t.Check("rollA",R.rollAFn && t.CallTarget(R.rollA)==R.rollAFn,"unexpected callee");
    t.Check("rollB",R.rollAFn && t.CallTarget(R.rollB)==R.rollAFn,"unexpected callee");
    t.Check("canJump",R.canJumpFn && t.CallTarget(R.canJump)==R.canJumpFn,"unexpected callee");
    t.Check("jumpPressed",R.jumpPressedFn && t.CallTarget(R.jumpPressed)==R.jumpPressedFn,"unexpected callee");
    t.Check("glidePressed",R.jumpPressedFn && t.CallTarget(R.glidePressed)==R.jumpPressedFn,"unexpected callee");
    t.Check("terminal",R.terminalFn && t.CallTarget(R.terminal)==R.terminalFn,"unexpected callee");
    t.Check("fallFirst",R.impulseFirstFn && t.CallTarget(R.fallFirst)==R.impulseFirstFn,"unexpected callee");
    t.Check("fallMore",R.impulseFirstFn && t.CallTarget(R.fallMore)==R.impulseFirstFn,"unexpected callee");
    t.Check("first",R.impulseFirstFn && t.CallTarget(R.first)==R.impulseFirstFn,"unexpected callee");
    t.Check("more",R.impulseFirstFn && t.CallTarget(R.more)==R.impulseFirstFn,"unexpected callee");
    t.Check("jump",R.jumpFn && t.CallTarget(R.jump)==R.jumpFn,"unexpected callee");
    t.Check("glide",R.glideFn && t.CallTarget(R.glide)==R.glideFn,"unexpected callee");
    t.Check("finishMovement",R.finishMovementFn && t.CallTarget(R.finishMovement)==R.finishMovementFn,"unexpected callee");
    t.Check("cancelTip",R.cancelTipFn && t.CallTarget(R.cancelTip)==R.cancelTipFn,"unexpected callee");
    t.Check("zoneTick",R.zoneTickFn && t.CallTarget(R.zoneTick)==R.zoneTickFn,"unexpected callee");
    t.Check("gate0",R.gate0Fn && t.CallTarget(R.gate0)==R.gate0Fn,"unexpected callee");
    t.Check("gate1",R.gate0Fn && t.CallTarget(R.gate1)==R.gate0Fn,"unexpected callee");
    t.Check("gate2",R.gate0Fn && t.CallTarget(R.gate2)==R.gate0Fn,"unexpected callee");
    t.Check("gate3",R.gate0Fn && t.CallTarget(R.gate3)==R.gate0Fn,"unexpected callee");
    t.Check("gate4",R.gate0Fn && t.CallTarget(R.gate4)==R.gate0Fn,"unexpected callee");
    t.Check("gate5",R.gate0Fn && t.CallTarget(R.gate5)==R.gate0Fn,"unexpected callee");
    t.Check("gate6",R.actorState && t.CallTarget(R.gate6)==R.actorState,"unexpected callee");

    auto guard=[&](const char* name,uint8_t* site,int delta,std::initializer_list<uint8_t> expected){
        if(!site)return;
        uint8_t bytes[32]{};
        const auto off=site-t.Src().base+delta;
        bool ok=off>=0 && size_t(off)+expected.size()<=t.Src().size && expected.size()<=sizeof(bytes);
        if(ok)t.Src().read(t.Src().base+off,bytes,expected.size());
        t.Check(name,ok && !memcmp(bytes,expected.begin(),expected.size()),"instruction layout changed");
    };
    // All three component writers must still share the same registry operation.
    auto writer=[&](uint8_t* entry){return entry ? t.CallTarget(entry+47) : nullptr;};
    auto common=writer(R.motionWrite);
    t.Check("motionWrite",common && writer(R.velocityWrite)==common,"movement writers disagree");
    t.Check("attributeWrite",common && writer(R.attributeWrite)==common,"attribute writer changed");
    guard("first",R.first,-13,{0x41,0xb8,0xc8,5,0,0});
    guard("more",R.more,-6,{0x41,0xb8,0xc8,5,0,0});
    guard("motionWrite",R.motionWrite,0x0,{0x40,0x53,0x48,0x83,0xec,0x30});
    guard("attributeWrite",R.attributeWrite,0x0,{0x40,0x53,0x48,0x83,0xec,0x30});
    guard("velocityWrite",R.velocityWrite,0x0,{0x40,0x53,0x48,0x83,0xec,0x30});
    guard("simulationTime",R.simulationTime,0x0,{0x48,0x8b,0x01,0x44,0x8b,0x40,0x6c});
    guard("lookup",R.lookup,0x0,{0x89,0x54,0x24,0x10,0x53});
    guard("change",R.change,0x0,{0x48,0x89,0x5c,0x24,0x10});
    guard("view",R.view,-0xb,{0xc7,0x84,0x24,0x90,0,0,0,0,0,0x80,0x3f,0xe8});
    guard("orbitView",R.orbitView,-0x5,{0x66,0x44,0x0f,0x5a,0xc0,0xe8});
    guard("drawWingFn",R.drawWingFn,0x0,{0x48,0x8b,0x89,0xa0,0,0,0});
    guard("ownerOf",R.ownerOf,0x0,{0x8b,0x41,8,0x4c,0x8b,0xc2});
    guard("submitPose",R.submitPose,-0xa,{0x48,0x8b,0x4d,0xd7,0x4c,0x8d,0x45,7,0x8b,0xd3,0xe8});
    guard("steeringLookup",R.steeringLookup,-0x3,{0x8b,0x4b,0x38,0xe8});
    guard("steeringLookup",R.steeringLookup,-0x514,{0x48,0x8b,0x8d,0x70,0x16,0,0});
    guard("steeringLookup",R.steeringLookup,0x382,{0x48,0x8b,0x45,0xd8});
    guard("steeringLookup",R.steeringLookup,0x3a4,{0x48,0x8b,0x45,0x10});
    guard("steeringLookup",R.steeringLookup,0x3bc,{0xf3,0x0f,0x10,0x87,0xd4,4,0,0});
    guard("steeringLookup",R.steeringLookup,0x602,{0xf3,0x0f,0x10,0x97,0xd4,4,0,0});
    guard("steeringLookup",R.steeringLookup,0x67a,{0xf3,0x0f,0x10,0x97,0xd8,4,0,0});
    guard("diveState",R.diveState,-0x1ff,{0x48,0x8d,0x55,0x80,0x4c,0x8b,0xe9});
    guard("diveState",R.diveState,-0x41,{0xf2,0x0f,0x11,0x87,0x8c,1,0,0,0xf3,0x0f,0x11,0x97,0x94,1,0,0});
    guard("diveState",R.diveState,-0x6,{0x48,0x8b,0x4d,0xc8,0xb2,0x25,0xe8});
    guard("diveState",R.diveState,0x42,{0x48,0x8b,0x45,0x58,0x80,0xb8,0xe0,0,0,0,0});
    guard("diveState",R.diveState,0xe0,{0x48,0x8b,0x45,0x58,0xc6,0x80,0xe0,0,0,0,1});
    guard("playFx",R.playFx,0x0,{0x48,0x83,0xec,0x48,0x48,0x8d,0x44,0x24,0x30});
    guard("moveFx",R.moveFx,0x0,{0x85,0xd2,0x74,0x6b});
    guard("stopFx",R.stopFx,0x0,{0x48,0x89,0x5c,0x24,8,0x57});
    guard("findFx",R.findFx,0x0,{0x4c,0x8b,0xc9,0x85,0xd2});
    guard("equipmentVisibility",R.equipmentVisibility,-0xe,{0x48,0x8b,0x4c,0x24,0x70,0x8b,0xd8,0x0f,0xb6,0x91,0x60,0x14,0,0,0xe8});
    guard("equipmentVisibility",R.equipmentVisibility,0x5,{0x41,0xb8,0x50,0,0,0,0x48,0x8d,0x54,0x24,0x30});
    guard("equipmentVisibilityFn",R.equipmentVisibilityFn,0x0,{0x4c,0x8b,0x49,0x30,0x4c,0x8d,0x81,0xc8,0x20,0,0});
    guard("cancelTip",R.cancelTip,-0x55,{0xb1,0x17});
    guard("zoneTick",R.zoneTick,0x5,{0x84,0xc0,0x0f,0x85,0,9,0,0});
    guard("zoneTickFn",R.zoneTickFn,0xf,{0x48,0x8b,0x51,0x10,0x48,0x8d,0x59,0x60,0x48,0x8b,0xf1,0x48,0x8b,0x89,0x20,1,0,0});
    guard("zoneTickFn",R.zoneTickFn,0x103,{0x81,0x48,0x34,0,0,2,0});
    guard("zoneTickFn",R.zoneTickFn,0x1ad,{0x48,0x83,0x78,0x20,0,0x7f,8});
    t.Check("cancelTip",R.cancelTip && t.CallTarget(R.cancelTip-0xf7)==R.divider,"divider changed");
    R.ray=t.Function("ray","target",
        "48 8B C4 48 89 50 10 55 53 57 41 54 48 8D A8 58 FF FF FF 48 81 EC 88 01 00 00 41 0F 28 08 "
        "48 8B F9 F2 0F 10 05 ?? ?? ?? ?? 49 8B D9 0F 29 70 A8 4D 8B E0 41 0F 28 31 0F 29 78 98 "
        "0F 28 FE 44 0F 29 40 88");
    R.objectRay=t.Function("objectRay","target",
        "40 53 48 81 EC B0 00 00 00 48 8B D9 48 8B 8A A0 01 00 00 48 85 C9 74 6C");
    guard("objectRay",R.first,0x114,{0x48,0x8b,0xb5,0xf0,0x03,0,0,0x4c,0x8b,0x75,0x18});
    t.Function("hotbar","bar","4C 39 B0 E8 40 03 00 48 8D 88 C2 3F 03 00 49 0F 46 C8 80 39 02");
}
}
