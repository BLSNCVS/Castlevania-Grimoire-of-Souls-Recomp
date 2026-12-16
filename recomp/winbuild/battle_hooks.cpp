// Native hooks inside recompiled game functions (arm64_recomp.py --hook):
// each runs before the original, which it calls as f_<addr>_orig.
//
//   ope_pl_status.Damage(int)            damage the player's character takes
//   ope_en_status.Damage(int, int, int)  damage an enemy takes
//   uiUtility.GetKeyboardInputText(KEYBOARD_TRIGGER)  key names in the options
//   SPFXCameraSimple/SPFXCameraCommandBuffer.UpdateVRev()  effects' vertical reverse
//   gsVideoPlayer.ErrorProc(VideoPlayer, string)  videos Windows can't decode: skipped
//   ope_og.Director.Loader / outMuseumModel.Enemy.Director .Finalize()  keep models' bundles
//   ope_og.PlayAnimation(int, float)     the hub/roster animation each character was asked for
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <iterator>
#include <string>
#include <cstdint>
#include <unordered_map>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "il2cpp-api.h"
#include "recomp_ctx.h"

namespace recomp
{
    void f_23b08bc_orig(Ctx& c);
    void f_1e08d38_orig(Ctx& c);
    void f_1bec6fc_orig(Ctx& c);
    void f_2f03f64_orig(Ctx& c);
    void f_2f01c78_orig(Ctx& c);
    void f_24fe5e8_orig(Ctx& c);
    void f_192cd30_orig(Ctx& c);
    bool MouseButtonsEnabled();  // mouse_keys.cpp

    // Set from the debug menu
    std::atomic<bool> g_invincible{ false };
    std::atomic<int> g_damageDealtFactor{ 1 };

    void HookPlayerDamage(Ctx& c)
    {
        if (g_invincible)
            c.x[1] = 0;
        f_23b08bc_orig(c);
    }

    void HookEnemyDamage(Ctx& c)
    {
        int factor = g_damageDealtFactor;
        if (factor > 1)
        {
            int64_t damage = int64_t(int32_t(uint32_t(c.x[1]))) * factor;
            if (damage > 999999999)
                damage = 999999999;
            c.x[1] = uint32_t(int32_t(damage));
        }
        f_1e08d38_orig(c);
    }

    // The game's key list has no mouse buttons; they stand in for keys a PC
    // keyboard lacks (mouse_keys.cpp), and get their own names here.
    void HookKeyboardInputText(Ctx& c)
    {
        const char* name = nullptr;
        if (MouseButtonsEnabled())
        {
            switch (int32_t(uint32_t(c.x[0])))  // gsJoystick.KEYBOARD_TRIGGER
            {
            case 83: name = "Mouse L"; break;  // LeftCommand
            case 82: name = "Mouse R"; break;  // RightCommand
            case 49: name = "Mouse M"; break;  // F15
            case 47: name = "Mouse 4"; break;  // F13
            case 48: name = "Mouse 5"; break;  // F14
            }
        }
        if (!name)
            return f_1bec6fc_orig(c);
        c.x[0] = reinterpret_cast<uint64_t>(il2cpp_string_new(name));
    }

    // The effect cameras flip their projection per graphics API (VRevDirectX,
    // VRevMetal, ... chosen from SystemInfo.graphicsDeviceType). The Direct3D
    // values were made for the game's own Windows rendering setup; here the
    // macOS setup runs, which needs the Metal ones: with the Direct3D values
    // the UI cameras' effects (results, rewards, skill tree) came out upside
    // down. VRevDirectX 0x41, VRevMetal 0x43 in both components.
    static void UseMetalReverse(Ctx& c)
    {
        if (auto* self = reinterpret_cast<uint8_t*>(c.x[0]))
            self[0x41] = self[0x43];
    }

    void HookSimpleCameraVRev(Ctx& c)
    {
        uint64_t self = c.x[0];
        f_2f03f64_orig(c);
        c.x[0] = self;
        UseMetalReverse(c);
    }

    void HookCommandBufferCameraVRev(Ctx& c)
    {
        uint64_t self = c.x[0];
        f_2f01c78_orig(c);
        c.x[0] = self;
        UseMetalReverse(c);
    }

    // A movie Windows' decoder can't play (hardware decoding broken in the
    // driver, some Wine/Proton builds). The game would show "An error
    // happened when reading the video" and wait for a Close that never brings
    // it back, or stay on a black screen after the Konami logo (#15, #47): the
    // movie is skipped instead, so the game goes on.
    // gosr.ini [video] on_error=dialog keeps the game's own handling.
    static bool SkipBrokenVideos()
    {
        static const bool skip = [] {
            wchar_t path[MAX_PATH * 4], value[16] = {};
            DWORD len = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
            std::wstring ini(path, len);
            ini = ini.substr(0, ini.find_last_of(L"\\/") + 1) + L"gosr.ini";
            GetPrivateProfileStringW(L"video", L"on_error", L"skip", value, 16, ini.c_str());
            return _wcsicmp(value, L"dialog") != 0;
        }();
        return skip;
    }

    // gsVideoPlayer is a singleton that lives as long as the game
    static Il2CppObject* g_skippedVideo;   // the gsVideoPlayer
    static Il2CppObject* g_skippedPlayer;  // its VideoPlayer
    static int g_skippedFrames;

    // Closed: Close() drops m_startCoroutine (0xa8); Routine_Close sets isClosing (0x39)
    static bool SkippedVideoClosed(Il2CppObject* video)
    {
        auto* b = reinterpret_cast<uint8_t*>(video);
        return b[0x39] || !*reinterpret_cast<void**>(b + 0xa8);
    }

    void HookVideoError(Ctx& c)
    {
        const char* text = "?";
        std::string message;
        if (auto* msg = reinterpret_cast<Il2CppString*>(c.x[2]))
        {
            for (int i = 0; i < il2cpp_string_length(msg); i++)
                message += char(il2cpp_string_chars(msg)[i] < 128 ? il2cpp_string_chars(msg)[i] : '?');
            text = message.c_str();
        }
        auto* self = reinterpret_cast<Il2CppObject*>(c.x[0]);
        if (!SkipBrokenVideos() || !self || !c.x[1])
        {
            fprintf(stderr, "GoSRecomp: a video could not be played (%s)\n", text);
            return f_24fe5e8_orig(c);
        }
        fprintf(stderr, "GoSRecomp: a video could not be played (%s), skipped\n", text);
        // The movie goes on as one that played and ended. Callers like the
        // splash (konamiLogoMain) wait for isGetVideoClip (0xa1, set once the
        // clip is loaded, never for a broken one), then for the player to play,
        // then call Close, which waits for it to stop: the player reports
        // playing until Close (SkippedVideoPlaying). Movies nobody closes are
        // closed by TickSkippedVideo.
        reinterpret_cast<uint8_t*>(self)[0xa1] = 1;
        g_skippedVideo = self;
        g_skippedPlayer = reinterpret_cast<Il2CppObject*>(c.x[1]);
        g_skippedFrames = 0;
    }

    // VideoPlayer.isPlaying for the skipped movie's player (video.cpp)
    bool SkippedVideoPlaying(Il2CppObject* player)
    {
        return g_skippedVideo && player == g_skippedPlayer && !SkippedVideoClosed(g_skippedVideo);
    }

    // Main thread, every frame (debug_menu.cpp RunPending)
    void TickSkippedVideo()
    {
        Il2CppObject* self = g_skippedVideo;
        if (!self)
            return;
        if (SkippedVideoClosed(self))
        {
            g_skippedVideo = g_skippedPlayer = nullptr;
            return;
        }
        if (++g_skippedFrames < 30)
            return;
        g_skippedVideo = g_skippedPlayer = nullptr;
        if (const MethodInfo* close = il2cpp_class_get_method_from_name(il2cpp_object_get_class(self), "Close", 0))
        {
            Il2CppException* exc = nullptr;
            il2cpp_runtime_invoke(close, self, nullptr, &exc);
            if (exc)
                fprintf(stderr, "GoSRecomp: closing the video failed\n");
        }
    }

    // ope_og.PlayAnimation(stateKey, duration): the animation the game last
    // asked each hub/roster character for (see KeepHubCharacterAnimated in
    // debug_menu.cpp). Main thread only.
    static std::unordered_map<Il2CppObject*, int32_t> g_hubAnimation;

    void HookOgPlayAnimation(Ctx& c)
    {
        if (auto* self = reinterpret_cast<Il2CppObject*>(c.x[0]))
        {
            if (g_hubAnimation.size() > 512)
                g_hubAnimation.clear();
            g_hubAnimation[self] = int32_t(uint32_t(c.x[1]));
        }
        f_192cd30_orig(c);
    }

    // -1 when the game never asked
    int32_t LastHubAnimation(Il2CppObject* character)
    {
        auto it = g_hubAnimation.find(character);
        return it == g_hubAnimation.end() ? -1 : it->second;
    }

    // The loaders of the hub/roster characters (ope_og.Director.Loader) and of
    // the museum's enemy models unload their asset bundles in their
    // finalizers, i.e. whenever the garbage collector happens to collect them,
    // while the model they built is still on screen using those animation
    // clips. The clips then vanish and the model falls back to its controller's
    // placeholder: the T-pose in the hub and roster, which came and went with
    // the collector's timing (driver, Proton version, a Dispatch mission...).
    // The bundles are left loaded; the game still unloads them on its normal
    // paths, and loading the same bundle again reuses it.
    void HookCharacterLoaderFinalize(Ctx&) {}
    void HookMuseumEnemyDirectorFinalize(Ctx&) {}
}
