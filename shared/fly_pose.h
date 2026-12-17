#pragma once
// Flight poses for the player skeleton, without the game (tests: ArchitectPlacer\tools\pose_tests.cpp).
// The game has no player flight animations; this reshapes the final pose the animation graph
// produced (102 local joints, keen::AnimationJoint) before it goes to the renderer:
//   hover    (still, rising, landing): upright, thighs a little forward, knees bent, feet relaxed,
//            a 3 cm bob;
//   superman (moving): body pitched forward about the hips (80 degrees, less when climbing, more
//            when diving), arms straight over the head, legs straight, feet pointed, head up to
//            look ahead, banking from the turn rate.
// The two are blended per joint by flight weight w (0 hover .. 1 superman).
// Model space: Y up, the character faces +Z, metres; quaternions x, y, z, w (Hamilton).
// Skeleton: ModelHierarchyResource f69db287... (enshrouded.kfc, build 1273043), parents read from
// the file (NativeBuilder/research/player-skeleton.json); every parent index is below its child.
// Research: NativeBuilder/research/flight-skeleton-pose-findings.txt.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace flypose {

struct Joint { // keen::AnimationJoint, 0x30 bytes, local to the parent joint
    float q[4];
    float p[3], pad0;
    float s[3], pad1;
};
static_assert(sizeof(Joint) == 0x30);

inline constexpr int kJoints = 102;
inline constexpr int16_t kParents[kJoints] = {
    -1, 0,  1,  2,  3,  4,  1,  6,  7,  8,  1,  10, 11, 12, 13, 14, 15, 16, 17, 18, 17, 20, 20, 20, 17, 24,
    24, 24, 17, 17, 17, 17, 17, 17, 17, 17, 35, 35, 37, 15, 39, 40, 41, 42, 43, 44, 45, 46, 44, 48, 49, 50,
    44, 52, 53, 54, 44, 56, 57, 58, 44, 60, 61, 62, 44, 64, 44, 43, 40, 15, 69, 70, 71, 72, 73, 74, 75, 76,
    74, 78, 79, 80, 74, 82, 83, 84, 74, 86, 87, 88, 74, 90, 91, 92, 74, 94, 70, 70, 15, 15, 1,  1};
// The joints the poses move (side -X: 2-5 leg, 40-43 arm; side +X: 6-9 leg, 70-73 arm).
enum : int { kRoot = 0, kPelvis = 1, kThighA = 2, kCalfA = 3, kFootA = 4, kThighB = 6, kCalfB = 7, kFootB = 8,
             kHead = 17, kUpperArmA = 40, kTwistA1 = 41, kForearmA = 42, kTwistA2 = 43,
             kUpperArmB = 70, kTwistB1 = 71, kForearmB = 72, kTwistB2 = 73 };

struct Quat { float x = 0, y = 0, z = 0, w = 1; };
struct V3 { float x = 0, y = 0, z = 0; };

inline Quat Mul(Quat a, Quat b)
{
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Conj(Quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat Normalize(Quat q)
{
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-12f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{};
}
inline V3 Rotate(Quat q, V3 v)
{
    const Quat r = Mul(Mul(q, Quat{v.x, v.y, v.z, 0}), Conj(q));
    return {r.x, r.y, r.z};
}
inline Quat Axis(V3 axis, float radians)
{
    const float h = radians * 0.5f, s = std::sin(h);
    return {axis.x * s, axis.y * s, axis.z * s, std::cos(h)};
}
inline Quat Rx(float radians) { return Axis({1, 0, 0}, radians); }
inline Quat Rz(float radians) { return Axis({0, 0, 1}, radians); }
// The shortest rotation taking unit vector a to unit vector b.
inline Quat FromTo(V3 a, V3 b)
{
    const float d = a.x * b.x + a.y * b.y + a.z * b.z;
    if (d < -0.9999f) // opposite: any perpendicular axis
        return std::fabs(a.x) < 0.9f ? Axis(V3{0, -a.z, a.y}, 3.14159265f) : Axis(V3{a.z, 0, -a.x}, 3.14159265f);
    const V3 c{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    return Normalize(Quat{c.x, c.y, c.z, 1 + d});
}
inline V3 Unit(V3 v)
{
    const float n = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return n > 1e-12f ? V3{v.x / n, v.y / n, v.z / n} : V3{};
}
inline Quat Slerp(Quat a, Quat b, float t)
{
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; }
    if (d > 0.9995f)
        return Normalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
    const float th = std::acos(d), s = std::sin(th), wa = std::sin((1 - t) * th) / s, wb = std::sin(t * th) / s;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}
inline Quat Q(const Joint& j) { return {j.q[0], j.q[1], j.q[2], j.q[3]}; }
inline void SetQ(Joint& j, Quat q) { j.q[0] = q.x; j.q[1] = q.y; j.q[2] = q.z; j.q[3] = q.w; }

// What the flyer is doing, from the movement hook.
struct Motion {
    float horizontal = 0; // m/s
    float vertical = 0;   // m/s, + up
    float yawRate = 0;    // rad/s, + turning left
    float time = 0;       // s, for the bob
};
inline constexpr float kPi = 3.14159265f;
inline constexpr float Deg(float d) { return d * kPi / 180.0f; }
// The superman weight a speed asks for (smoothstep 2..8 m/s); the hook smooths it over time.
inline float TargetWeight(float horizontal)
{
    const float t = std::fmin(1.0f, std::fmax(0.0f, (horizontal - 2.0f) / 6.0f));
    return t * t * (3 - 2 * t);
}
inline float Clamp(float v, float lo, float hi) { return std::fmin(hi, std::fmax(lo, v)); }

namespace detail {
// Model rotation of every joint (parents before children).
inline void Model(const Joint* local, Quat* model)
{
    for (int j = 0; j < kJoints; ++j)
        model[j] = kParents[j] < 0 ? Q(local[j]) : Mul(model[kParents[j]], Q(local[j]));
}
// Turns joint j by `delta` in model space and keeps its children's local rotations (so they move
// with it). model[] is updated for j; children are recomputed by the caller's next Model pass.
inline void TurnModel(Joint* local, Quat* model, int j, Quat delta)
{
    const Quat target = Normalize(Mul(delta, model[j]));
    const int parent = kParents[j];
    SetQ(local[j], parent < 0 ? target : Normalize(Mul(Conj(model[parent]), target)));
    model[j] = target;
}
// Points joint j's bone (its local +X) along `direction` (model space).
inline void Aim(Joint* local, Quat* model, int j, V3 direction)
{
    const V3 along = Unit(Rotate(model[j], V3{1, 0, 0}));
    TurnModel(local, model, j, FromTo(along, Unit(direction)));
}
} // namespace detail

// The hover pose (w = 0 end): upright, legs relaxed, a gentle bob.
inline void Hover(const Joint* in, Joint* out, const Motion& m)
{
    std::memcpy(out, in, sizeof(Joint) * kJoints);
    Quat model[kJoints];
    detail::Model(out, model);
    // Thighs swing 8 degrees forward (their -Y toward +Z), knees bend 20 back, feet point 15 down.
    for (int thigh : {kThighA, kThighB})
        detail::TurnModel(out, model, thigh, Rx(Deg(-8)));
    detail::Model(out, model);
    for (int calf : {kCalfA, kCalfB})
        detail::TurnModel(out, model, calf, Rx(Deg(20)));
    detail::Model(out, model);
    for (int foot : {kFootA, kFootB})
        detail::TurnModel(out, model, foot, Rx(Deg(15)));
    out[kRoot].p[1] += 0.03f * std::sin(2 * kPi * 0.4f * m.time);
}

// The flight pose (w = 1 end): pitched forward about the hips, arms over the head, legs straight.
inline void Superman(const Joint* in, Joint* out, const Motion& m, const Joint* bind)
{
    std::memcpy(out, in, sizeof(Joint) * kJoints);
    Quat model[kJoints];
    detail::Model(out, model);
    // Arms: straight (forearm and twist joints at their bind rotation), upper arms over the head,
    // a little forward and apart. Side A is -X, side B +X.
    for (int j : {kTwistA1, kForearmA, kTwistA2, kTwistB1, kForearmB, kTwistB2})
        std::memcpy(out[j].q, bind[j].q, sizeof(out[j].q));
    detail::Model(out, model);
    detail::Aim(out, model, kUpperArmA, V3{-0.15f, 1, 0.25f});
    detail::Aim(out, model, kUpperArmB, V3{0.15f, 1, 0.25f});
    // Legs straight down and together, feet pointed (toes toward -Y).
    for (int j : {kCalfA, kCalfB})
        std::memcpy(out[j].q, bind[j].q, sizeof(out[j].q));
    detail::Model(out, model);
    detail::Aim(out, model, kThighA, V3{-0.05f, -1, 0});
    detail::Aim(out, model, kThighB, V3{0.05f, -1, 0});
    detail::Model(out, model);
    for (int foot : {kFootA, kFootB})
        detail::TurnModel(out, model, foot, Rx(Deg(40)));
    // Head up 35 degrees, so it looks ahead once the body lies flat.
    detail::Model(out, model);
    detail::TurnModel(out, model, kHead, Rx(Deg(-35)));
    // The whole body about the hips: 80 degrees forward, less when climbing, more when diving
    // (up to 30 either way), banking up to 30 degrees into the turn.
    const float climb = Clamp(std::atan2(m.vertical, std::fmax(m.horizontal, 0.01f)), Deg(-30), Deg(30));
    const float pitch = Deg(80) - climb;
    const float roll = Clamp(0.35f * m.yawRate, Deg(-30), Deg(30));
    const Quat turn = Mul(Rz(roll), Rx(pitch));
    const V3 pivot{0, 1.0f, 0}; // pelvis height
    const V3 offset{out[kRoot].p[0] - pivot.x, out[kRoot].p[1] - pivot.y, out[kRoot].p[2] - pivot.z};
    const V3 moved = Rotate(turn, offset);
    SetQ(out[kRoot], Normalize(Mul(turn, Q(out[kRoot]))));
    out[kRoot].p[0] = pivot.x + moved.x;
    out[kRoot].p[1] = pivot.y + moved.y;
    out[kRoot].p[2] = pivot.z + moved.z;
}

// The final flight pose: hover and superman blended per joint by w (0..1).
inline void Apply(const Joint* in, Joint* out, const Motion& m, float w, const Joint* bind)
{
    static thread_local Joint hover[kJoints], fly[kJoints];
    Hover(in, hover, m);
    Superman(in, fly, m, bind);
    w = Clamp(w, 0, 1);
    for (int j = 0; j < kJoints; ++j) {
        out[j] = hover[j];
        SetQ(out[j], Slerp(Q(hover[j]), Q(fly[j]), w));
        for (int a = 0; a < 3; ++a)
            out[j].p[a] = hover[j].p[a] + (fly[j].p[a] - hover[j].p[a]) * w;
    }
}

} // namespace flypose
