// The mouse and Esc: while the panel is open, a window procedure in front of the game's takes the raw mouse (so the
// camera gets none of it) and moves the panel's own cursor with it; the mouse buttons and Esc are kept from the game
// (a click is no attack, Esc closes the panel and does not open the game's menu). The game stays on its play screen
// and the keyboard still moves the character. (Auto Loot's way, an empty HUD screen, turns the camera to face the
// character and lets the mouse orbit it in the 2026-11-04 build.)
//
// Found by signature (the same ones Auto Loot, the map mod and Embervale Teleport use); the UI bundle's fields (text
// style, the game's words) and the play screen's number by name through the game's reflection tables (reflect.h). If any
// of it is missing, the menu stays off and the on/off key still works.
namespace menu {

namespace inp = greeneye::input;
namespace text = radiance::text;

struct Text {
    const char* bytes;
    size_t length;
    uint64_t hash;
};
inline Text MakeText(const char* s) {
    Text t{s, strlen(s), 0xcbf29ce484222325ull};
    for (size_t i = 0; i < t.length; ++i) t.hash = (t.hash ^ uint8_t(s[i])) * 0x100000001b3ull;
    return t;
}

using BeginFn = void (*)(void*, uint64_t);
using EndFn = void (*)(void*);
using SizeFn = void (*)(void*, uint64_t);
using LayerFn = void* (*)(void*, const Text*, uint8_t, uint32_t, int32_t, uint32_t);
using NamedFn = void* (*)(void*, const Text*);
using OpaqueFn = void* (*)(void*);
using LabelFn = void (*)(uint8_t*, const Text*, const uint8_t*, uint8_t);
using DrawFn = void (*)(void*, const float*, const uint32_t*, const uint64_t*);
using LocaFn = Text* (*)(Text*, uint32_t);
using PlayFn = void (*)(void*);

BeginFn begin{};
EndFn end{}, endLayer{}, endLabel{};
SizeFn setSize{};
LayerFn beginLayer{};
NamedFn named{};
OpaqueFn opaque{};
LabelFn beginLabel{};
DrawFn drawImage{};
LocaFn loca{};
PlayFn nextPlay{};
void** root = nullptr; // the UI root (G); its + kBundle is the UI bundle (keen::FbUiBundle)
size_t kBundle = 0;    // from the layout table
bool ready = false;                       // the panel can be drawn and can have the mouse
std::atomic<bool> faulted{false};         // a fault while drawing: the panel stays closed
int64_t styleAt = -1, legendaryAt = -1;   // fields of the bundle, by name
int64_t gameTextAt[text::IdCount];        // the game's own word for an id (a loca key in the bundle), or -1
int screenPlaying = -1; // keen::HudScreenType InGame, by name

// The UI root's client (as the mods' ui::Client): *(**(G + 0xd0) + 0x38), null outside a world (layout table values).
uint8_t* UiClient() {
    uint8_t* client = nullptr;
    if (root && *root) {
        uint8_t** ui = nullptr;
        uint8_t* inner = nullptr;
        if (Peek(*root, R.rootOwner, ui) && ui && Peek(ui, 0, inner) && inner) Peek(inner, R.ownerClient, client);
    }
    return client;
}
// The HUD screen shown (keen::HudScreenType), -1 when unreadable. The byte's place in the UI client is the one Auto
// Loot and Quick Deposit read. It only decides when the panel may open and when it closes by itself; a value that
// makes no sense is taken as "playing".
size_t kUiScreen = 0; // read from the game's code by the layout table (the pair Find reads)
int Screen() {
    uint8_t* client = UiClient();
    uint8_t screen = 0;
    return client && kUiScreen && Peek(client, kUiScreen, screen) ? screen : -1;
}
bool Playing() {
    const int shown = Screen();
    return shown == screenPlaying || shown <= 0 || shown > 64 || screenPlaying <= 0;
}

// One of the game's own text fields is being typed in (the chat, a name): its text editor sets a byte of the UI owner,
// *(G + 0xd0), while it has the keyboard (the byte the map mod reads, PlayKeysFree; 0x2fe70 up to 11-04, 0x303c8 since
// 12-01, read from the game's code by the layout table; 0 when not found: then only a mod's box counts). Or a mod's
// text box has the keyboard (inp::SomeoneTyping). The hotkeys are off meanwhile: F6 typed in the chat is no toggle.
size_t kTextInputFlag = 0;
bool GameTextInput() {
    void* owner = nullptr;
    void* vtable = nullptr;
    uint8_t flag = 0;
    return kTextInputFlag && root && *root && Peek(*root, R.rootOwner, owner) && owner && Peek(owner, 0, vtable) && vtable &&
           Peek(owner, kTextInputFlag, flag) && flag;
}
bool Typing() { return GameTextInput() || inp::SomeoneTyping(); }

// ---- keys ------------------------------------------------------------------------------------------------------
// The owner's rule (2026-11-29): a key of the mod acts only where it belongs, and is kept from the game only where it
// acts. Toggle acts while playing (the panel open or not), OpenMenu while playing with the menu available, the
// Menu* keys in the panel; none while something is typed. Frame says where the keys act, the pad filter and the window
// procedure (other threads) keep a key from the game only then: LB + D-pad Left is the game's in the backpack, on the
// map, in crafting and the pause menu.
struct Keys {
    inp::Binding toggle, open, up, down, left, right, close;
} keys;
inp::SharedBinding openPad, togglePad;
inp::SharedBinding panelKeys[5];          // the Menu* bindings, for the window procedure
std::atomic<ULONGLONG> padPanelUntil{0};  // the panel has the pad: the game sees it idle
std::atomic<ULONGLONG> toggleKeysUntil{0}; // Toggle acts (playing, nothing typed)
std::atomic<ULONGLONG> openKeysUntil{0};   // OpenMenu acts (that, and the menu can be drawn)
std::atomic<ULONGLONG> panelKeysUntil{0};  // the Menu* keys act (the panel is open, nothing typed)


constexpr char kOpenMenuDefault[] = "Alt+F6, Pad:RB+Right";
inp::Binding fileToggle, fileOpen, fileBoost, boost, fileBrake, brake, fileTrick, trick;
std::atomic<bool> boostHeld{false},middleBound{false},middleTap{false};
std::atomic<bool> brakeHeld{false};
void LoadKeys() {
    if (g_ini.empty()) return;
    char ini[MAX_PATH * 3]{};
    WideCharToMultiByte(CP_ACP, 0, g_ini.c_str(), -1, ini, sizeof(ini), nullptr, nullptr);
    static void (*const log)(const char*) = [](const char* line) { Log("%s", line); };

    fileTrick=trick=inp::ReadIniBinding(ini,"Keys","Aerobatics","Mouse3, Pad:RS",log);
    fileBrake=brake=inp::ReadIniBinding(ini,"Keys","GlideBrake","S, Pad:LB",log);
    fileBoost=boost=inp::ReadIniBinding(ini,"Keys","GlideBoost","Shift, Pad:LS",log);
    keys.toggle = inp::ReadIniBinding(ini, "Keys", "Toggle", "F6, Pad:RB+Left", log);
    keys.open = inp::ReadIniBinding(ini, "Keys", "OpenMenu", kOpenMenuDefault, log);
    keys.up = inp::ReadIniBinding(ini, "Keys", "MenuUp", "NoKeys, Pad:Up", log);
    keys.down = inp::ReadIniBinding(ini, "Keys", "MenuDown", "NoKeys, Pad:Down", log);
    keys.left = inp::ReadIniBinding(ini, "Keys", "MenuLeft", "NoKeys, Pad:Left", log);
    keys.right = inp::ReadIniBinding(ini, "Keys", "MenuRight", "NoKeys, Pad:Right", log);
    keys.close = inp::ReadIniBinding(ini, "Keys", "MenuClose", "NoKeys, Pad:B", log); // (Esc always closes too)
    fileToggle=keys.toggle;
    fileOpen=keys.open;
    kiln_controls::link.next=0;
    openPad.Set(keys.open);
    togglePad.Set(keys.toggle);
    const inp::Binding* panel[] = {&keys.up, &keys.down, &keys.left, &keys.right, &keys.close};
    for (int i = 0; i < 5; ++i) panelKeys[i].Set(*panel[i]);
}

// What the game reads from a pad: nothing while the panel has it; else a chord's own buttons are kept from it while
// the chord acts (playing, nothing typed), and only then.
void PadFilter(XINPUT_GAMEPAD& pad, DWORD user) {
    static inp::PadHide hide;
    const ULONGLONG now = GetTickCount64();
    if (now < padPanelUntil.load()) {
        pad.wButtons = hide.Apply(pad.wButtons, user, 0xFFFF);
        pad.bLeftTrigger = pad.bRightTrigger = 0;
        pad.sThumbLX = pad.sThumbLY = pad.sThumbRX = pad.sThumbRY = 0;
        return;
    }
    const inp::PadState state{pad.wButtons, pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD,
                              pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD};
    uint16_t mask = 0;
    if (now < openKeysUntil.load()) mask |= inp::PadHideMask(openPad.Get(), state);
    if (now < toggleKeysUntil.load()) mask |= inp::PadHideMask(togglePad.Get(), state);
    pad.wButtons = hide.Apply(pad.wButtons, user, mask); // (a button already kept stays kept until it is let go)
}

// How a key chord matches what is held. The game holds Shift to sprint and Ctrl to dodge, so a chord still matches
// with those held besides it (F6 while sprinting is F6); the game does not use Alt, so a chord without Alt does not
// match with Alt held. The score is the number of modifiers the chord names (-1: no match): when chords of two actions
// match one press, the one naming more of what is held wins (Alt+F6 opens the menu and does not toggle Air Time).
int ChordScore(const inp::KeyChord& c, bool shift, bool ctrl, bool alt) {
    if (c.Empty() || (c.shift && !shift) || (c.ctrl && !ctrl) || c.alt != alt) return -1;
    return int(c.shift) + int(c.ctrl) + int(c.alt);
}
int Mods() { return (inp::KeyDown(VK_SHIFT) ? 1 : 0) | (inp::KeyDown(VK_CONTROL) ? 2 : 0) | (inp::KeyDown(VK_MENU) ? 4 : 0); }
int ChordScore(const inp::KeyChord& c, int mods) { return ChordScore(c, (mods & 1) != 0, (mods & 2) != 0, (mods & 4) != 0); }
// A key chord of b held now, by the rule above.
bool KeysHeldLoose(const inp::Binding& b) {
    const int mods = Mods();
    for (int i = 0; i < b.keyCount; ++i) {
        const inp::KeyChord& c = b.keys[i];
        // A modifier-only boost stays held when Ctrl is pressed too.
        if ((!c.vk || inp::KeyDown(c.vk)) && ChordScore(c, mods) >= 0)
            return true;
    }
    return false;
}

// Key presses for the hotkeys, read once a frame. A chord fires when its key goes down with its modifiers held, never
// when a modifier changes under a held key: Shift+F6, then Shift let go with F6 still down, is one press, not a menu
// and a toggle. (A chord of modifiers alone fires when they come to be held exactly.)
struct KeyPresses {
    bool was[256]{}, now[256]{};
    int mods = 0, modsWas = 0;
    void Update(const inp::Binding* const* list, int count, bool focused) {
        memcpy(was, now, sizeof(now));
        modsWas = mods;
        memset(now, 0, sizeof(now));
        mods = focused ? Mods() : 0;
        if (!focused) return;
        for (int a = 0; a < count; ++a)
            for (int i = 0; i < list[a]->keyCount; ++i)
                if (const int vk = list[a]->keys[i].vk) now[vk] = inp::KeyDown(vk);
    }
    // The action of list pressed this frame (its index), or -1.
    int Pressed(const inp::Binding* const* list, int count) const {
        int best = -1, bestScore = -1;
        for (int a = 0; a < count; ++a)
            for (int i = 0; i < list[a]->keyCount; ++i) {
                const inp::KeyChord& c = list[a]->keys[i];
                int score = -1;
                if (c.vk) {
                    if (now[c.vk] && !was[c.vk]) score = ChordScore(c, mods);
                } else if (mods != modsWas && mods == ((c.shift ? 1 : 0) | (c.ctrl ? 2 : 0) | (c.alt ? 4 : 0))) {
                    score = ChordScore(c, mods);
                }
                if (score > bestScore) best = a, bestScore = score;
            }
        return best;
    }
} presses;

// The window procedure's question: a Menu* key rebound to the keyboard (MenuUp=W) going down now, in the panel. Its
// press is the panel's, not the game's (W would walk the character too).
bool PanelKeyGoingDown(int vk) {
    if (vk <= 0 || vk > 255 || GetTickCount64() >= panelKeysUntil.load()) return false;
    const int mods = Mods();
    for (inp::SharedBinding& shared : panelKeys) {
        const inp::Binding b = shared.Get();
        for (int i = 0; i < b.keyCount; ++i)
            if (b.keys[i].vk == vk && ChordScore(b.keys[i], mods) >= 0) return true;
    }
    return false;
}

// A press, repeating while held (for moving through the rows and changing a value).
struct Repeat {
    bool was = false;
    ULONGLONG at = 0;
    bool Update(bool down, ULONGLONG now) {
        bool fire = false;
        if (down && !was) fire = true, at = now + 380;
        else if (down && now >= at) fire = true, at = now + 90;
        was = down;
        return fire;
    }
};

// ---- the mouse and Esc -----------------------------------------------------------------------------------------
// While the panel is open a window procedure in front of the game's takes the mouse: raw mouse input (what turns the
// camera) never reaches the game and moves the panel's own cursor instead, and the mouse buttons and the wheel are
// dropped, so a click on the panel is no attack. Esc is taken too and closes the panel (it reaches the game as raw
// input as well as key messages; a press taken here is held to its release, so the game never sees half of one). The
// rest of the keyboard goes on to the game: the player can keep walking. Nothing of the game's is changed, so there
// is nothing to put back but the window procedure.
HWND filteredWindow = nullptr;
WNDPROC previousWindowProc = nullptr;
std::atomic<bool> capture{false};       // the panel is open: the mouse and Esc are ours
std::atomic<bool> escapeHeld{false};    // an Esc press we took is still down
std::atomic<bool> escapePressed{false}; // Esc went down while the panel was open
std::atomic<ULONGLONG> escapeHeldSince{0};
std::atomic<int> wheelRaw{},wheelMessage{};
std::atomic<long> mouseDx{0}, mouseDy{0}; // raw movement since the last frame
std::atomic<bool> mouseDown{false};       // the left button, from raw input
// Mouse buttons that were down when the panel opened: the game saw them go down, so it gets their release (else it
// would hold a bow drawn or a swing until the next click). Bits: left, right, middle, X1, X2; one set for raw input,
// one for the window messages, as the game hears both.
std::atomic<uint32_t> rawUpOwed{0}, messageUpOwed{0};

// When the in-game UI pass last ran. If it stops (the game left play: a disconnect, the main menu) while the panel is
// open, nothing would close the panel, so the window procedure lets everything through again after a second.
std::atomic<ULONGLONG> lastFrame{0};

LRESULT CALLBACK PanelWindowProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    const bool panel = capture.load(std::memory_order_relaxed) && GetTickCount64() - lastFrame.load(std::memory_order_relaxed) < 1000;
    if(!panel && guide::activeUntil && CameraMillis()<=guide::activeUntil && GetForegroundWindow()==hwnd){
        if(message==WM_KEYDOWN || message==WM_SYSKEYDOWN)
            guide::Keyboard(GetMessageTime(),lp); // Continue to the game with this same press.
        bool middle=message==WM_MBUTTONDOWN || message==WM_MBUTTONDBLCLK;
        bool left=message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK;
        bool up=message==WM_LBUTTONUP;
        if(message==WM_INPUT){
            RAWINPUT event{};UINT bytes=sizeof event;
            if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&event,&bytes,sizeof(RAWINPUTHEADER))!=UINT(-1)
                && event.header.dwType==RIM_TYPEMOUSE){
                middle=(event.data.mouse.usButtonFlags&RI_MOUSE_MIDDLE_BUTTON_DOWN)!=0;
                left=(event.data.mouse.usButtonFlags&RI_MOUSE_LEFT_BUTTON_DOWN)!=0;
                up=(event.data.mouse.usButtonFlags&RI_MOUSE_LEFT_BUTTON_UP)!=0;
            }
        }
        if(middle && middleBound && !guide::locked && !guide::pinned){
            middleTap=true;
            return message==WM_INPUT?DefWindowProcW(hwnd,message,wp,lp):0;
        }
        if(left || up){
            guide::Button(left && !up,boostHeld || inp::KeyDown(VK_SHIFT),CameraMillis());
            if(left)return message==WM_INPUT?DefWindowProcW(hwnd,message,wp,lp):0;
        }
    }
    if (panel || escapeHeld.load(std::memory_order_relaxed)) {
        if (message == WM_INPUT) {
            RAWINPUT input{};
            UINT bytes = sizeof(input);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &input, &bytes, sizeof(RAWINPUTHEADER)) != UINT(-1)) {
                if (panel && input.header.dwType == RIM_TYPEMOUSE) {
                    const RAWMOUSE& mouse = input.data.mouse;
                    if (!(mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) mouseDx += mouse.lLastX, mouseDy += mouse.lLastY;
                    if(mouse.usButtonFlags & RI_MOUSE_WHEEL)wheelRaw+=short(mouse.usButtonData);
                    if (mouse.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN) mouseDown = true;
                    if (mouse.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP) mouseDown = false;
                    static constexpr USHORT kUp[] = {RI_MOUSE_LEFT_BUTTON_UP, RI_MOUSE_RIGHT_BUTTON_UP, RI_MOUSE_MIDDLE_BUTTON_UP,
                                                     RI_MOUSE_BUTTON_4_UP, RI_MOUSE_BUTTON_5_UP};
                    uint32_t give = 0;
                    for (uint32_t i = 0; i < 5; ++i)
                        if ((mouse.usButtonFlags & kUp[i]) && (rawUpOwed.load() & (1u << i))) give |= 1u << i;
                    if (give) {
                        rawUpOwed &= ~give;
                        return CallWindowProcW(previousWindowProc, hwnd, message, wp, lp); // a release the game is owed
                    }
                    return DefWindowProcW(hwnd, message, wp, lp); // (raw input must still be cleaned up)
                }
                // a Menu* key on the keyboard: its press is the panel's (the release goes on, so no key stays down)
                if (panel && input.header.dwType == RIM_TYPEKEYBOARD && !(input.data.keyboard.Flags & RI_KEY_BREAK) &&
                    input.data.keyboard.VKey != VK_ESCAPE && PanelKeyGoingDown(input.data.keyboard.VKey))
                    return DefWindowProcW(hwnd, message, wp, lp);
                if (input.header.dwType == RIM_TYPEKEYBOARD && input.data.keyboard.VKey == VK_ESCAPE) {
                    const bool down = (input.data.keyboard.Flags & RI_KEY_BREAK) == 0;
                    if (down && !panel) return CallWindowProcW(previousWindowProc, hwnd, message, wp, lp); // a new press after closing
                    if (down) escapePressed = true, escapeHeldSince = GetTickCount64();
                    escapeHeld = down;
                    return DefWindowProcW(hwnd, message, wp, lp);
                }
            }
        }
        if ((message == WM_KEYDOWN || message == WM_KEYUP || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) && wp == VK_ESCAPE) {
            const bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
            if (down && !panel) return CallWindowProcW(previousWindowProc, hwnd, message, wp, lp);
            if (down) escapePressed = true, escapeHeldSince = GetTickCount64();
            escapeHeld = down;
            return 0;
        }
    }
    if (panel) {
        if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && PanelKeyGoingDown(int(wp))) return 0;
        uint32_t owed = 0;
        if (message == WM_LBUTTONUP) owed = 1;
        else if (message == WM_RBUTTONUP) owed = 2;
        else if (message == WM_MBUTTONUP) owed = 4;
        else if (message == WM_XBUTTONUP) owed = GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? 8 : 16;
        if (message == WM_LBUTTONUP) mouseDown = false;
        if (owed && (messageUpOwed.load() & owed)) {
            messageUpOwed &= ~owed;
            return CallWindowProcW(previousWindowProc, hwnd, message, wp, lp);
        }
        switch (message) {
        case WM_LBUTTONDOWN: mouseDown = true; return 0;
        case WM_LBUTTONUP: mouseDown = false; return 0;
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP: case WM_XBUTTONDBLCLK:
            return 0;
        case WM_MOUSEWHEEL:wheelMessage+=GET_WHEEL_DELTA_WPARAM(wp);return 0;
        case WM_MOUSEHWHEEL:
            return 0;
        }
    }
    return CallWindowProcW(previousWindowProc, hwnd, message, wp, lp);
}

HWND GameWindow() {
    struct Find {
        DWORD pid;
        HWND best;
        LONG area;
    } f{GetCurrentProcessId(), nullptr, 0};
    EnumWindows(
        [](HWND w, LPARAM p) -> BOOL {
            auto* f = reinterpret_cast<Find*>(p);
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            RECT r;
            if (pid == f->pid && IsWindowVisible(w) && GetClientRect(w, &r) && (r.right - r.left) * (r.bottom - r.top) > f->area) {
                f->area = (r.right - r.left) * (r.bottom - r.top);
                f->best = w;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&f));
    return f.best;
}

void RestoreWindowProc() {
    if (filteredWindow && reinterpret_cast<WNDPROC>(GetWindowLongPtrW(filteredWindow, GWLP_WNDPROC)) == &PanelWindowProc)
        SetWindowLongPtrW(filteredWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previousWindowProc));
    filteredWindow = nullptr;
    escapeHeld = false;
}

bool HookWindow() {
        HWND hwnd = GameWindow();
        if (!hwnd) return false;
        const auto previous = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(hwnd, GWLP_WNDPROC));
        if (!previous) return false;
        if (previous != &PanelWindowProc) {
            previousWindowProc = previous;
            SetLastError(0);
            if (!SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&PanelWindowProc)) && GetLastError()) return false;
        }
        filteredWindow = hwnd;
        return true;
}
// True when the mouse is the panel's.
bool TakeMouse(bool take) {
    if(take){
        if(capture.load())return true;
        if(!HookWindow())return false;
        mouseDx = 0, mouseDy = 0;
        mouseDown = false;
        uint32_t held = 0;
        const int buttons[] = {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2};
        for (uint32_t i = 0; i < 5; ++i)
            if (GetAsyncKeyState(buttons[i]) & 0x8000) held |= 1u << i;
        rawUpOwed = held, messageUpOwed = held;
        escapePressed = false;
        capture = true;
        return true;
    }
    capture = false;
    if (!escapeHeld.load()) RestoreWindowProc(); // (else once the key is up: Frame)
    return false;
}



// ---- words -----------------------------------------------------------------------------------------------------
std::atomic<int> forcedLanguage{-1}, detectedLanguage{-1};
ULONGLONG nextWords = 0;
std::string words[text::IdCount];

uint32_t Fnv1a32(const uint8_t* p, size_t n) {
    uint32_t h = 0x811c9dc5u;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x1000193u;
    return h;
}

// The game's text for a loca key in the bundle ("" when it has none).
std::string GameText(const uint8_t* bundle, int64_t at) {
    if (!loca || at < 0) return {};
    Text result = MakeText("");
    loca(&result, Fnv1a32(bundle + at, 16));
    if (!result.bytes || !result.length || result.length > 96) return {};
    return std::string(result.bytes, result.length);
}

// Once a second: the game's language (it can change while the game runs) and the words in it.
#include "languages.h"
static_assert(std::size(translations)==size_t(text::Lang::count));
int language=0;
auto names=translations[0];
void RefreshWords(const uint8_t* bundle) {
    const ULONGLONG now = GetTickCount64();
    if (now < nextWords) return;
    nextWords = now + 1000;
    text::Lang lang;
    if (text::Detect(GameText(bundle, legendaryAt), lang)) detectedLanguage = int(lang);
    const int forced = forcedLanguage.load();
    const int use = forced >= 0 ? forced : detectedLanguage.load() >= 0 ? detectedLanguage.load() : 0;
    if(language!=use)Log("Interface and voice language %s",text::kCodes[use]);
    language=use;
    names=translations[language];
    for (int id = 0; id < text::IdCount; ++id) {
        std::string word;
        // the game's own word, unless the ini asks for another language than the game's
        if (forced < 0 || forced == detectedLanguage.load()) word = GameText(bundle, gameTextAt[id]);
        words[id] = word.empty() ? text::Get(text::Lang(use), text::Id(id)) : word;
    }
}

// ---- drawing ---------------------------------------------------------------------------------------------------
template <class T> T& Field(void* p, size_t n) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + n); }
uint64_t Pack(float x, float y) {
    float xy[] = {x, y};
    uint64_t value;
    memcpy(&value, xy, 8);
    return value;
}
struct Widget {
    alignas(16) uint8_t raw[0x80]{};
    void* handle() { return Field<void*>(raw, 8); }
};
// A positioned child of the current widget.
struct Box {
    Widget widget;
    Box(float x, float y, float w, float h) {
        begin(widget.raw, 0);
        setSize(widget.handle(), Pack(w, h));
        Field<uint64_t>(widget.handle(), 0x70) = Pack(x, y);
    }
    ~Box() { end(widget.raw); }
};
// colour: 0xAABBGGRR
void Fill(Box& box, uint32_t colour) {
    uint32_t image = 0;
    struct Colour {
        uint32_t rgba;
        float brightness;
    } c{colour, 1};
    uint64_t packed;
    memcpy(&packed, &c, 8);
    drawImage(box.widget.raw, static_cast<float*>(static_cast<void*>(static_cast<uint8_t*>(box.widget.handle()) + 0x114)), &image, &packed);
}
void Rect(float x, float y, float w, float h, uint32_t colour) {
    Box box(x, y, w, h);
    Fill(box, colour);
}
// (the label reads "<" as markup: text between < > draws nothing)
void Line(const std::string& value, uint8_t* bundle, uint32_t colour) {
    const Text t = MakeText(value.c_str());
    alignas(16) uint8_t buffer[0x400]{};
    beginLabel(buffer, &t, bundle + styleAt, 0); // the style is only pointed at, never copied
    buffer[0x3d] = 1;
    Field<uint32_t>(buffer, 0xb0) = colour;
    Field<float>(buffer, 0xb4) = 1;
    endLabel(buffer);
}
void LineAt(float x, float y, float w, float h, const std::string& value, uint8_t* bundle, uint32_t colour) {
    Box box(x, y, w, h);
    Line(value, bundle, colour);
}

// ---- the rows --------------------------------------------------------------------------------------------------

bool open=false;
float cursorX = 0, cursorY = 0; // the panel's own cursor, UI units
Repeat repeatUp, repeatDown, repeatLeft, repeatRight;
bool toggleWas = false, openWas = false, closeWas = false, acceptWas = false;
int row=0,dragging=-1;
bool padShown=false,mouseWas=false;
constexpr int BrakeRow=Settings::switches+2, KnockbackRow=BrakeRow+1, SinkRow=KnockbackRow+1, HoldRow=SinkRow+1, HeightRow=HoldRow+1, LimitRow=HeightRow+1, RowCount=LimitRow+1;
constexpr int ResourceRow=3,Advanced=RowCount,Divider=7;
constexpr int order[]={0,1,2,3,4,Settings::switches,Settings::switches+1,Advanced,LimitRow,SinkRow,9,10,HeightRow,11,12,BrakeRow,7,HoldRow,5,6,KnockbackRow,8};
static_assert(std::size(order)==RowCount+1);
bool expanded=false;
int VisibleRows(){return expanded?RowCount+1:Divider+1;}
int firstRow=0,pageRows=8,wheelRest=0;
bool scrolling=false;
float scrollGrab=0;
void ShowSelected(){
    firstRow=std::clamp(firstRow,row-pageRows+1,row);
    firstRow=std::clamp(firstRow,0,(std::max)(0,VisibleRows()-pageRows));
}
void Expand(bool value){
    expanded=value;row=Divider;dragging=-1;scrolling=false;
    firstRow=value?Divider:0;ShowSelected();
}
std::string AdvancedLabel(){return std::string(expanded?"-  ":"+  ")+names[16];}
int inspecting=0;
const char* ResourceScope(const Settings& s){return names[s.flags[1]?14:15].c_str();}
bool Same(const Settings& a,const Settings& b){return a==b;}
int& Slider(Settings& s,int i){return i==LimitRow?s.updraftLimit:i==HeightRow?s.heightHalfSeconds:i==HoldRow?s.holdMs:i==SinkRow?s.sink:i==KnockbackRow?s.knockback:i==BrakeRow?s.brake:i==Settings::switches?s.speed:s.power;}
int Minimum(int i){return i==LimitRow?1:i==HeightRow?5:i==HoldRow?100:i>=BrakeRow?0:10;}
int Maximum(int i){return i==LimitRow?15:i==HeightRow?60:i==HoldRow?1000:i==SinkRow?200:i==KnockbackRow?5:i==Settings::switches+1?500:100;}
void SliderLabel(char (&label)[16],int i,int value){
    if(i==LimitRow)sprintf_s(label,"%d",value);
    else if(i==HeightRow)sprintf_s(label,"%g s",value*.5);
    else if(i==HoldRow)sprintf_s(label,"%d ms",value);
    else if(i==KnockbackRow)sprintf_s(label,"%d/5",value);
    else if(i==BrakeRow || i==SinkRow)sprintf_s(label,"%d%%",value);
    else {
        sprintf_s(label,i==Settings::switches?"%.1fx":"%.0fx",value/10.);
        if((language>=1 && language<=4) || (language>=7 && language<=9) || language==12 || language==13)
            if(auto dot=std::strchr(label,'.'))*dot=',';
    }
}
void Step(Settings& s,int i,int direction){
    if(i<Settings::switches){s[i]=!s[i];return;}
    auto& v=Slider(s,i);
    v=std::clamp(v+direction*(i==HoldRow || i==Settings::switches+1?10:1),Minimum(i),Maximum(i));
}
float Clamp(float v, float low, float high) { return v < low ? low : v > high ? high : v; }
constexpr uint32_t kBackground = 0xf0201711u, kAccent = 0xff68cce8u, kWhite = 0xffffffffu, kMuted = 0xffb0b0b0u, kTrack = 0xff40342cu,
                   kMark = 0x38ffffffu, kHover = 0x20ffffffu, kButton = 0xff40342cu, kButtonHover = 0xff5a4a3eu;

struct Pointer {
    float cx=960,cy=600,width=1920;
    bool have = false, down = false, pressed = false;
    float x = -1, y = -1;
    bool In(float left, float top, float w, float h) const { return have && x >= left && x < left + w && y >= top && y < top + h; }
};

int PageCount(){return (std::min)(pageRows,VisibleRows());}
void ScrollPanel(const Pointer& p,float x,float y,float height){
    int raw=wheelRaw.exchange(0),legacy=wheelMessage.exchange(0);
    int range=VisibleRows()-PageCount();
    if(!p.down)scrolling=false;
    if(!range){firstRow=0;wheelRest=0;return;}
    firstRow=std::clamp(firstRow,0,range);
    float handle=height*PageCount()/VisibleRows(),travel=height-handle;
    float top=y+travel*firstRow/range;
    bool over=p.In(x-8,y,26,height);
    if(over && p.pressed){
        scrolling=true;dragging=-1;
        scrollGrab=(p.y>=top && p.y<top+handle)?p.y-top:handle*.5f;
    }
    if(scrolling)firstRow=std::clamp(int(std::round((p.y-y-scrollGrab)*range/travel)),0,range);
    else if(dragging<0){
        wheelRest+=raw?raw:legacy;
        firstRow=std::clamp(firstRow-wheelRest/WHEEL_DELTA,0,range);
        wheelRest%=WHEEL_DELTA;
    }
    if(scrolling || raw || legacy)padShown=false;
    Rect(x,y,8,height,kTrack);
    Rect(x-1,y+travel*firstRow/range,10,handle,over||scrolling?kWhite:kAccent);
}
float RowY(int n,float step){
    return (n-firstRow)*step;
}
#include "shortcuts.h"
#include "details.h"
// Draws the panel and takes the mouse's part in it. Sets close when Close was clicked.
void DrawPanel(uint8_t* bundle, Settings& s, const Pointer& pointer, bool& close) {
    constexpr float kWidth = 830, kRowHeight = 68, kPad = 24, kValueX = 485, kBar = 170;
    const float height = 66 + float(PageCount()) * kRowHeight + 70;
    float side=std::clamp(pointer.width-kWidth-60.f,0.f,540.f);
    if(side<388)side=0;
    const float x=pointer.cx-(kWidth+side)/2,y=pointer.cy-height/2;
    if(side){
        Rect(x+kWidth+12,y,side-12,height,kBackground);
        Details(x+kWidth+12,y,side-12,height,bundle,s);
    }
    Rect(x, y, kWidth, height, kBackground);
    Rect(x, y, kWidth, 3, kAccent);
    LineAt(x + kPad, y + 18, kWidth - 2 * kPad, 34, "AIR TIME", bundle, kAccent);
    if (!pointer.down) dragging = -1;
    ScrollPanel(pointer,x+kWidth-19,y+62,height-136);
    for(int n=firstRow,count=firstRow+PageCount();n<count;++n){
        int i=order[n];
        const float top=y+62+RowY(n,kRowHeight);

        const bool hover = pointer.In(x + 8, top, kWidth - 16, kRowHeight - 4);
        if(i<RowCount && (dragging==i || (dragging<0 && (padShown?n==row:hover))))inspecting=i;
        if (padShown && n == row) Rect(x + 8, top, kWidth - 16, kRowHeight - 4, kMark);
        else if (hover || dragging == i) Rect(x + 8, top, kWidth - 16, kRowHeight - 4, kHover);
        const bool lit = hover || dragging == i || (padShown && n == row);
        if(i==Advanced){
            LineAt(x+kPad,top+10,kWidth-2*kPad,34,AdvancedLabel(),bundle,kAccent);
            if(hover && pointer.pressed && !scrolling){Expand(!expanded);break;}
            continue;
        }
        LineAt(x + kPad, top + 10, kValueX - kPad - 8, kRowHeight - 14, SettingName(i), bundle, lit ? kWhite : kMuted);
        const float valueX = x + kValueX;

        if(i>=Settings::switches){
            auto& value=Slider(s,i);
            float span=float(Maximum(i)-Minimum(i));
            if(hover && pointer.pressed && !scrolling)dragging=i;
            if(dragging==i && pointer.have)
                value=Minimum(i)+int(span*Clamp((pointer.x-valueX)/kBar,0,1)+0.5f);
            if(i==Settings::switches+1)value=WholePower(value);
            if(i==HoldRow && dragging==i)value=(value+5)/10*10;
            Rect(valueX,top+20,kBar,6,kTrack);
            Rect(valueX,top+20,kBar*(value-Minimum(i))/span,6,kAccent);
            char label[16];
            SliderLabel(label,i,value);
            LineAt(valueX+kBar+12,top+10,100,36,label,bundle,kWhite);
        }else{
            bool& on = s[i];
            const float w = 64, h = 26, sy = top + 10;
            Rect(valueX, sy, w, h, on ? kAccent : kTrack);
            Rect(on ? valueX + w - h + 3 : valueX + 3, sy + 3, h - 6, h - 6, kWhite);
            LineAt(valueX + w + 16, top + 10, 200, kRowHeight - 14, words[on ? text::On : text::Off], bundle, lit ? kWhite : kMuted);
            if (hover && pointer.pressed && !scrolling) on = !on;
        }
    }
    {
        // Close, with the key that also closes
        const float bw = 190, bh = 40, bx = x + kWidth - kPad - bw, by = y + height - 56;
        const bool over = pointer.In(bx, by, bw, bh);
        Rect(bx, by, bw, bh, over ? kButtonHover : kButton);
        LineAt(bx + 18, by + 7, bw - 24, bh - 10, words[text::Close], bundle, over ? kWhite : kMuted);
        LineAt(x + kPad, by + 7, kWidth - bw - 3 * kPad, bh - 10, "Esc", bundle, kMuted);
        if (over && pointer.pressed) close = true;
    }
}

#include "native_panel.h"

// The layer and the parent widget close in their destructors, so a fault while drawing (caught by SafeDraw) never
// leaves them open: an open layer stops the game a few frames later.
struct Layer {
    alignas(16) uint8_t frame[0x400]{};
    explicit Layer(const Text* name) { beginLayer(frame, name, 1, 0x16, -1, 0); }
    ~Layer() { endLayer(frame); }
};
struct Parent {
    Widget widget;
    explicit Parent(const Text* name) {
        named(widget.raw, name);
        opaque(widget.raw);
    }
    ~Parent() { end(widget.raw); }
};

std::atomic<bool> flightHud{false};
using ActionTip=void(*)(uint8_t,void*);
using DividerFn=void(*)(float,float,float);
ActionTip cancelTip{};
DividerFn divider{};
size_t barOffset=0;
std::atomic<bool> hideBar{};
bool InFlight(){
    auto stamp=tricks::lastGlide.load();
    return stamp && GetTickCount64()<stamp+120 && (options.load()&1);
}
// Append inside the native gliding hint container so its own layout
// includes the new binding when measuring and centering the group.
void GlideTip(uint8_t action,void* style){
    greeneye::Lease lease;
    cancelTip(action,style);
    if(!lease || action!=23 || !InFlight() || !tricks::drawWing || guide::locked || guide::pinned)return;
    auto& n=greeneye::hints::Game();
    if(!n.row || !n.styleInit || !greeneye::hints::ShowsOn(trick,greeneye::hints::PadInUse()))return;
    alignas(16) uint8_t tip[0x78]{},record[greeneye::hints::kRecordSize]{};
    n.styleInit(tip,true);
    tip[0x2f]=0;tip[0x4c]=1;
    Field<float>(tip,0x3c)=1;
    Field<float>(tip,0x54)=24.f;
    Field<Text>(tip,0x58)=MakeText(names[56].c_str());
    greeneye::hints::WriteRecord(record,trick);
    divider(0,0,.5f);
    n.row(record,tip);
}
#include "sonic.h"
#include "reticle.h"
void Draw(Settings& s, bool& close) {
    auto* bundle = Field<uint8_t*>(*root, kBundle);
    if (!bundle) return;
    RefreshWords(bundle);
    static const Text name = MakeText("airTimeMenu");
    Layer layer(&name);
    {
        Parent top(&name);
        Widget& parent = top.widget;
        if (parent.handle()) {
            const auto* screen = static_cast<const float*>(static_cast<void*>(static_cast<uint8_t*>(parent.handle()) + 0x114));
            // the panel's own cursor: the raw mouse moves it (one count = one pixel of the game's window)
            Pointer pointer;
            pointer.width=screen[2];
            pointer.cx=screen[0]+screen[2]*.5f;
            pointer.cy=screen[1]+screen[3]*.5f+24;
            pageRows=std::clamp(int((screen[3]-520)/72),3,8);
            if(padShown)ShowSelected();
            RECT client{};
            const float scale = filteredWindow && GetClientRect(filteredWindow, &client) && client.right > 0 ? screen[2] / float(client.right) : 1.0f;
            if(cursorX<0){cursorX=pointer.cx;cursorY=pointer.cy;}
            int dx=mouseDx.exchange(0),dy=mouseDy.exchange(0);
            bool mouseMoved=dx || dy;
            cursorX = Clamp(cursorX + float(dx) * scale, screen[0], screen[0] + screen[2] - 4);
            cursorY = Clamp(cursorY + float(dy) * scale, screen[1], screen[1] + screen[3] - 4);
            pointer.have = true;
            pointer.x = cursorX, pointer.y = cursorY;
            pointer.down = mouseDown.load();

            pointer.pressed = pointer.down && !mouseWas;
            mouseWas = pointer.down;
            if (pointer.pressed || mouseMoved) padShown = false;
            if (native::ready && pointer.width>=1424) native::DrawPanel(bundle, s, pointer, close);
            else DrawPanel(bundle, s, pointer, close);
            // the cursor, on top: a white arrow head with a dark edge
            for (int i = 0; i < 9; ++i) Rect(cursorX - 1, cursorY + i * 2.0f - 1, 4 + i * 1.6f + 2, 3, 0xff000000u);
            for (int i = 0; i < 9; ++i) Rect(cursorX, cursorY + i * 2.0f, 4 + i * 1.6f, 2, kWhite);
        }
    }
}

bool SafeDraw(Settings& s, bool& close) {
    __try {
        Draw(s, close);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void Close() {
    open = false;
    dragging = -1;
    padPanelUntil = 0;
    panelKeysUntil = 0;
    TakeMouse(false);
}

void Open() {
    if (!Playing()) return; // only from normal play: any other screen has the mouse and the keys itself
    if (!TakeMouse(true)) {
        Log("the menu could not take the mouse (the game's window was not found)");
        return;
    }
    expanded=false;row=firstRow=wheelRest=0;scrolling=false;
    wheelRaw=0;wheelMessage=0;
    open = true;
    mouseWas = true; // a button held now is not a click on the panel
    padShown = false;
    cursorX = cursorY = -1; // on the panel
    // the keys and buttons held right now are not presses for the panel
    repeatUp.was = repeatDown.was = repeatLeft.was = repeatRight.was = closeWas = acceptWas = true;
}

// Once a frame in the in-game UI pass: the hotkeys, then the panel.
// Optional map integration. Expire even if UI updates stop unexpectedly.
HWND glideWindow{};
void PublishGlide(HWND window,ULONGLONG now){
    constexpr auto key=L"Greeneye.AirTime.Gliding.1";
    if(glideWindow && window!=glideWindow)RemovePropW(glideWindow,key);
    glideWindow=window;
    if(window)SetPropW(window,key,reinterpret_cast<HANDLE>(now+300));
}
void Frame() {
    const ULONGLONG now = GetTickCount64();
    if (open && now - lastFrame.load() > 1000) Close(); // the UI pass was away (the game left play): not open any more
    lastFrame = now;
    if (g_keysChanged.exchange(false)) LoadKeys();
    auto& controls=kiln_controls::link;
    bool sync=controls.Poll("air-time");
    HeroFrame(UiClient(),controls.p);
    tricks::CheckMount(now);
    if(sync) {
        AcquireSRWLockShared(&g_settingsLock);
        Settings current=g_settings;
        ReleaseSRWLockShared(&g_settingsLock);
        bool dirty=false;

        for(int i=0;i<4;++i) dirty |= controls.Field(i+1,current[i]);
        // Slots 27..31 overlap the controller defaults on the request side.
        dirty |= controls.Field(70,current.updraftLimit,1,15);
        dirty |= controls.Field(71,current[12]);
        dirty |= controls.Field(7,current.power,10,500);
        current.power=WholePower(current.power);
        dirty |= controls.Field(8,current[5]);
        dirty |= controls.Field(12,current[6]);
        dirty |= controls.Field(13,current.brake,0,100);
        dirty |= controls.Field(14,current[7]);
        dirty |= controls.Field(17,current[8]);
        dirty |= controls.Field(15,current.knockback,0,5);
        dirty |= controls.Field(26,current[10]);
        dirty |= controls.Field(9,current[11]);
        dirty |= controls.Field(10,current.heightHalfSeconds,5,60);
        dirty |= controls.Field(19,current[9]);
        dirty |= controls.Field(18,current.holdMs,100,1000);
        dirty |= controls.Field(16,current.sink,0,200);
        dirty |= controls.Field(6,current[4]);
        dirty |= controls.Field(5,current.speed,10,100);
        if(dirty) SaveSettings(current);
        controls.Key(0,fileToggle,keys.toggle);
        controls.Key(1,fileOpen,keys.open);
        controls.Key(2,fileBoost,boost);
        controls.Key(3,fileBrake,brake);
        // The original bridge has room for four text labels. The fifth key
        // uses only the numeric tables so existing companion mappings fit.
        trick=fileTrick;
        if(auto p=controls.p){
            // File defaults precede the keyboard table at index 64.
            const inp::Binding* files[]={&fileToggle,&fileOpen,&fileBoost,&fileBrake,&fileTrick};
            for(int j=0;j<5;j++){
                auto b=files[j]->pads[0];
                int bits=files[j]->padCount?(int(b.buttons)|(b.lt?65536:0)|(b.rt?131072:0)):0;
                InterlockedExchange(p+59+j,bits);
            }
            auto c=fileTrick.keys[0];
            int code=fileTrick.keyCount?(c.vk|(c.ctrl?256:0)|(c.shift?512:0)|(c.alt?1024:0)):0;
            InterlockedExchange(p+68,code);
            int k=p[132]-1,b=p[196];
            if(k>=0 && k<2048 && k!=code){
                trick.keyCount=k?1:0;
                trick.keys[0]={static_cast<unsigned char>(k),bool(k&512),bool(k&256),bool(k&1024)};
            }
            if(b>0 && b<(1<<18)){
                trick.padCount=1;
                trick.pads[0]={static_cast<unsigned short>(b),bool(b&65536),bool(b&131072)};
            }
        }
        openPad.Set(keys.open);
        togglePad.Set(keys.toggle);
        PublishShortcuts(controls.p,now);
        controls.Done();
    }

    const bool focused = inp::GameHasFocus();
    const bool typing = Typing(); // the game's chat or a text field, or a mod's text box
    const inp::PadState pad = focused ? inp::ReadPad() : inp::PadState{};
    // (nothing while typing: F6 or a rebound Menu* letter typed in the chat is a letter)
    auto held = [&](const inp::Binding& b) { return focused && !typing && (KeysHeldLoose(b) || inp::PadHeld(b, pad)); };
    AcquireSRWLockShared(&g_settingsLock);
    Settings s = g_settings;
    ReleaseSRWLockShared(&g_settingsLock);
    const Settings before = s;

    // an Esc press taken for the panel is given back to the game's window once it is up (or stuck: a missed release)
    if (!open && !guide::activeUntil && filteredWindow && (!escapeHeld.load() || now - escapeHeldSince.load() > 3000)) RestoreWindowProc();

    const bool playing = Playing();
    flightHud=playing && !open;
    const bool canDraw = ready && !faulted.load() && root && *root;
    // Where the keys act: Toggle while playing (the panel is only ever open while playing), OpenMenu while playing
    // with the menu available, the Menu* keys in the panel; never while typing. The pad filter and the window procedure
    // keep a key from the game only there (the 250 ms lapse: the UI pass stopped, the game left play).
    brakeHeld=playing && !open && s[0] && held(brake);
    boostHeld=playing && !open && held(boost);
    static tricks::Button trigger;
    bool middle=false;
    for(int i=0;i<trick.keyCount;i++)if(trick.keys[i].vk==VK_MBUTTON && ChordScore(trick.keys[i],Mods())>=0)middle=true;
    middleBound=middle && tricks::drawWing && playing && !open && s[0] && focused && !typing;
    bool tapped=middleTap.exchange(false);
    bool trickPressed=held(trick) || (middleBound && tapped);
    bool available=tricks::drawWing && playing && !open && s[0] && tricks::lastGlide &&
                   now<tricks::lastGlide+120 && !guide::locked && !guide::pinned;
    if(trigger.Press(trickPressed,available))tricks::request=now;
    if(playing && canDraw && now>=nextWords){
        if(auto bundle=Field<uint8_t*>(*root,kBundle))RefreshWords(bundle);
    }
    hideBar=s[11];
    static bool pinDown=false;
    bool pin=playing && !open && focused && !typing && s[0] && pad.lt && CameraMillis()<guide::activeUntil;
    if(pin!=pinDown)guide::Button(pin,boostHeld,CameraMillis());
    pinDown=pin;
    GuideFrame(playing && canDraw && focused && s[0] && !open && !typing && !inp::KeyDown(VK_ESCAPE));
    PublishGlide(playing && focused && s[0] && !open && !typing && tricks::lastGlide &&
                 now<tricks::lastGlide+300 ? GetForegroundWindow() : nullptr,now);
    SprintFrame(now,playing && canDraw && !open && !typing,s[8]);
    const bool toggleHere = playing && !typing, openHere = toggleHere && canDraw;
    toggleKeysUntil = toggleHere ? now + 250 : 0;
    openKeysUntil = openHere ? now + 250 : 0;
    // the keyboard: one action per key press, the most exact chord's (Alt+F6 opens)
    const inp::Binding* actions[] = {&keys.toggle, &keys.open};
    presses.Update(actions, 2, focused);
    const int keyAction = typing ? -1 : presses.Pressed(actions, 2);
    // the controller: a chord's edge
    const bool togglePadDown = focused && inp::PadHeld(keys.toggle, pad), openPadDown = focused && inp::PadHeld(keys.open, pad);
    const bool togglePressed = keyAction == 0 || (togglePadDown && !toggleWas);
    const bool openPressed = keyAction == 1 || (openPadDown && !openWas);
    toggleWas = togglePadDown;
    openWas = openPadDown;
    const bool openDown = held(keys.open); // (below: while the opening chord is held, its buttons are not the panel's)
    if (togglePressed && toggleHere) s[0] = !s[0];
    if (openPressed && openHere) {
        if (open) Close();
        else Open();
    }

    // the game opened a screen of its own (the backpack, the map, a dialog), or lost focus: the panel gives way
    if (open && (!canDraw || !playing || !focused)) Close();

    panelKeysUntil = open && !typing ? now + 250 : 0; // (the window procedure keeps a Menu* key from the game only then)
    if (open) {
        padPanelUntil = now + 250;
        const bool chord = openDown; // while the opening chord is still held, its buttons are not the panel's
        const bool closeDown = held(keys.close);
        bool close = (closeDown && !closeWas) || escapePressed.exchange(false);
        closeWas = closeDown;
        const bool up = repeatUp.Update(!chord && held(keys.up), now), down = repeatDown.Update(!chord && held(keys.down), now);
        const bool left = repeatLeft.Update(!chord && held(keys.left), now), right = repeatRight.Update(!chord && held(keys.right), now);
        const bool acceptDown = focused && (pad.buttons & inp::kPadA) != 0; // A flips the switch
        const bool accept = acceptDown && !acceptWas;
        acceptWas = acceptDown;

        if (up || down || left || right || accept) {
            if (!padShown) padShown = true; // the first press only shows where the mark is
            else {
                if(up)row=(row+VisibleRows()-1)%VisibleRows();
                if(down)row=(row+1)%VisibleRows();
                ShowSelected();
                int setting=order[row];
                if(setting==Advanced){
                    if(accept||left||right)Expand(accept?!expanded:right);
                }else if(left || right || (accept && setting<Settings::switches)){
                    Step(s,setting,left?-1:1);
                }
            }
        }
        if (!SafeDraw(s, close)) {
            faulted = true;
            close = true;
            Log("the menu stopped after a fault while drawing; Air Time and its on/off key go on");
        }
        if (close) Close();
    }
    if (!Same(before, s)) SaveSettings(s);
}

std::atomic<bool> frameFaulted{false};
bool SafeFrame() {
    __try {
        Frame();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void PlayHook(void* self) {
    greeneye::Lease lease;
    uint8_t* state=nullptr;
    uint64_t valid=0;
    uint8_t saved=2;
    // Only the actual render pass sees Never. Leave the preference alone
    // for settings, saving, map transitions and every frame on foot.
    if(lease && barOffset && hideBar && InFlight() && Playing() && root && *root &&
       Peek(*root,R.rootOwner,state) && state && Peek(state,0x340e8,valid) && valid &&
       Peek(state,barOffset,saved) && saved<2){
        state[barOffset]=2;
        struct Restore {
            uint8_t* bar;
            uint8_t saved;
            ~Restore(){if(*bar==2)*bar=saved;}
        } restore{state+barOffset,saved};
        nextPlay(self);
    }else nextPlay(self);
    // An older generation after a hot reload only calls on.
    if (lease && !g_off.load(std::memory_order_relaxed) && !frameFaulted.load(std::memory_order_relaxed) && !SafeFrame()) {
        frameFaulted = true;
        TakeMouse(false);
        Log("the hotkeys and the menu stopped after a fault; Air Time goes on as the ini says");
    }
}

// Hot reload: the window procedure is this generation's code, so the game's window gets its own back now.
void Shutdown() {
    PublishGlide(nullptr,0);
    guide::activeUntil=0;guide::Cancel();
    Close();
    capture = false;
    RestoreWindowProc();
}

template <class T> void Take(T& out, uint8_t* at) { out = reinterpret_cast<T>(at); }

// The hotkeys always; the panel when everything it draws with is found (all from the layout table).
bool Init(const GreeneyeHost* host) {
    uint8_t* play = R.hotkeys ? R.play : nullptr; // doPlayStateUi
    if (!play) {
        Log("the in-game UI pass, the UI root or the HUD screen was not found in this game version; no hotkeys and no menu (the ini still works)");
        return false;
    }
    kUiScreen = R.uiScreen;
    kTextInputFlag = R.typing ? R.textInput : 0;
    kBundle = R.rootBundle;
    const bool ok = R.menu;
    Take(begin, R.uiBegin), Take(end, R.uiEnd), Take(setSize, R.uiSetSize), Take(beginLayer, R.uiBeginLayer), Take(endLayer, R.uiEndLayer);
    native::upload=reinterpret_cast<native::Upload>(host->find(
        "40 53 56 57 41 56 41 57 48 81 EC F0 00 00 00 48 83 7A 18 00 48 8B F2 48 8B F9",nullptr));
    Take(named, R.uiNamed), Take(opaque, R.uiOpaque), Take(beginLabel, R.uiBeginLabel), Take(endLabel, R.uiEndLabel), Take(drawImage, R.uiDraw);
    root = R.root;
    styleAt = ok ? int64_t(R.styleDefault) : -1;
    screenPlaying = R.screenPlaying;
    // Optional: the game's own words. Without them the menu uses its own table (English until the ini says otherwise).
    for (int64_t& at : gameTextAt) at = -1;
    if (R.words) {
        Take(loca, R.uiLoca);
        legendaryAt = int64_t(R.wordLegendary);
        gameTextAt[text::On] = int64_t(R.wordOn);
        gameTextAt[text::Off] = int64_t(R.wordOff);
        gameTextAt[text::Brightness] = int64_t(R.wordBrightness);
        gameTextAt[text::Close] = int64_t(R.wordClose);
    }
    if (!g_ini.empty()) {
        wchar_t value[32]{};
        GetPrivateProfileStringW(L"Menu", L"Language", L"auto", value, 32, g_ini.c_str());
        std::string code8;
        for (const wchar_t* c = value; *c; ++c) code8 += *c < 128 ? char(*c) : '?';
        forcedLanguage = text::ParseCode(code8);
    }
    for (int id = 0; id < text::IdCount; ++id) words[id] = text::Get(text::Lang::en, text::Id(id));
    LoadKeys();
    if (ok) native::Init(); // optional: without it the panel draws itself
    ready = ok;
    if (!ok)
        Log("the menu's parts were not all found in this game build (root %p, style %lld); the on/off key still works", root, styleAt);
    nextPlay = reinterpret_cast<PlayFn>(host->hook(play, reinterpret_cast<void*>(&PlayHook), 18, nullptr, 0));
    if (!nextPlay) {
        Log("could not hook the in-game UI pass; no hotkeys and no menu (the ini still works)");
        return false;
    }
    if (!inp::InstallPadFilter(host, &PadFilter)) Log("XInput is not as expected; the game also sees the controller's Air Time buttons");
    Log("%s turns Air Time on or off, %s opens the menu%s (style +0x%llx, play screen %d, game words %s)", inp::BindingToText(keys.toggle).c_str(),
        inp::BindingToText(keys.open).c_str(), ok ? "" : " (menu unavailable)", styleAt, screenPlaying, loca ? "yes" : "no");
    return true;
}

} // namespace menu



