// The game's movies and local files, through the calls they go through:
//
//   VideoPlayer.isPlaying  true for a movie that couldn't be played and is
//                      skipped, until it's closed (battle_hooks.cpp)
//   VideoPlayer.Play   The movies' sound ignores the game's volume options
//                      (#16): their audio source follows the music volume, and
//                      gosr.ini [audio] movie_volume (percent, default 100).
//   WebRequestUtils.MakeInitialUrl  (arm64_recomp.py --hook)
//                      The game loads its asset bundles from "file://" + the
//                      game folder. System.Uri reads a '#' in that path as the
//                      start of a fragment (and '?' of a query) and cut the path
//                      there: black screen after the Konami logo (#43, #47).
//                      Such local URLs are handed on whole; the engine opens
//                      them as they are (it decodes no escapes in them).
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "il2cpp-api.h"
#include "il2cpp-object-internals.h"
#include "recomp_ctx.h"

namespace recomp
{
    bool SkippedVideoPlaying(Il2CppObject* player);  // battle_hooks.cpp
}

namespace
{
    using Play = void (*)(Il2CppObject*);
    Play g_play;
    using IsPlaying = bool (*)(Il2CppObject*);
    IsPlaying g_isPlaying;

    std::wstring IniPath()
    {
        wchar_t path[MAX_PATH * 4];
        DWORD len = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
        std::wstring ini(path, len);
        return ini.substr(0, ini.find_last_of(L"\\/") + 1) + L"gosr.ini";
    }

    // gdUser.Instance.option.option.bgm: volume 0-5 (x0.2) and on/off, as the
    // game's ApplySoundOption uses them
    float MusicVolume()
    {
        auto field = [](Il2CppObject* obj, const char* name) -> Il2CppObject* {
            if (!obj)
                return nullptr;
            for (Il2CppClass* k = il2cpp_object_get_class(obj); k; k = il2cpp_class_get_parent(k))
                if (FieldInfo* f = il2cpp_class_get_field_from_name(k, name))
                {
                    Il2CppObject* v = nullptr;
                    il2cpp_field_get_value(obj, f, &v);
                    return v;
                }
            return nullptr;
        };
        static FieldInfo* instance = [] {
            size_t n = 0;
            const Il2CppAssembly** assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &n);
            for (size_t i = 0; i < n; i++)
                for (Il2CppClass* k = il2cpp_class_from_name(il2cpp_assembly_get_image(assemblies[i]), "", "gdUser"); k;
                     k = il2cpp_class_get_parent(k))
                    if (FieldInfo* f = il2cpp_class_get_field_from_name(k, "<Instance>k__BackingField"))
                        return f;
            return static_cast<FieldInfo*>(nullptr);
        }();
        Il2CppObject* user = nullptr;
        if (instance)
            il2cpp_field_static_get_value(instance, &user);
        Il2CppObject* bgm = field(field(field(user, "<option>k__BackingField"), "option"), "bgm");
        if (!bgm)
            return 1.0f;
        int32_t volume = 5;
        bool enable = true;
        Il2CppClass* k = il2cpp_object_get_class(bgm);
        if (FieldInfo* f = il2cpp_class_get_field_from_name(k, "_volume"))
            il2cpp_field_get_value(bgm, f, &volume);
        if (FieldInfo* f = il2cpp_class_get_field_from_name(k, "_enable"))
            il2cpp_field_get_value(bgm, f, &enable);
        if (!enable)
            return 0.0f;
        return volume < 0 ? 0.0f : volume > 5 ? 1.0f : float(volume) * 0.2f;
    }

    void PlayAtGameVolume(Il2CppObject* player)
    {
        static const float factor = [] {
            int percent = int(GetPrivateProfileIntW(L"audio", L"movie_volume", 100, IniPath().c_str()));
            return float(percent < 0 ? 0 : percent > 200 ? 200 : percent) / 100.0f;
        }();
        using GetSource = Il2CppObject* (*)(Il2CppObject*, uint16_t);
        using SetVolume = void (*)(Il2CppObject*, float);
        static auto getSource = reinterpret_cast<GetSource>(il2cpp_resolve_icall("UnityEngine.Video.VideoPlayer::GetTargetAudioSource(System.UInt16)"));
        static auto setVolume = reinterpret_cast<SetVolume>(il2cpp_resolve_icall("UnityEngine.AudioSource::set_volume(System.Single)"));
        if (player && getSource && setVolume)
            if (Il2CppObject* source = getSource(player, 0))
            {
                float volume = MusicVolume() * factor;
                setVolume(source, volume > 1.0f ? 1.0f : volume);
            }
        g_play(player);
    }

    bool IsPlayingOrSkipped(Il2CppObject* player)
    {
        return recomp::SkippedVideoPlaying(player) || g_isPlaying(player);
    }

    bool Named(const char* name, const char* method)  // "Class::Method(...)" or "Class::Method"
    {
        size_t n = strlen(method);
        return !strncmp(name, method, n) && (name[n] == '(' || name[n] == 0);
    }
}

namespace recomp
{
    void f_16d26e0_orig(Ctx& c);

    // UnityEngine.WebRequestUtils.MakeInitialUrl(targetUrl, localUrl), see the top
    void HookMakeInitialUrl(Ctx& c)
    {
        auto* target = reinterpret_cast<Il2CppString*>(c.x[0]);
        if (target)
        {
            std::wstring s(reinterpret_cast<const wchar_t*>(il2cpp_string_chars(target)), size_t(il2cpp_string_length(target)));
            if (!_wcsnicmp(s.c_str(), L"file:", 5) && s.find_first_of(L"#?%") != std::wstring::npos)
            {
                size_t at = 5;
                while (at < s.size() && (s[at] == L'/' || s[at] == L'\\'))
                    at++;
                std::wstring url = L"file:///" + s.substr(at);
                for (size_t i = 8; i < url.size(); i++)
                    if (url[i] == L'\\')
                        url[i] = L'/';
                c.x[0] = reinterpret_cast<uint64_t>(il2cpp_string_new_utf16(reinterpret_cast<const Il2CppChar*>(url.c_str()), int32_t(url.size())));
                return;
            }
        }
        f_16d26e0_orig(c);
    }

    void* WrapVideoIcall(const char* name, void* original)
    {
        if (!original)
            return original;
        if (Named(name, "UnityEngine.Video.VideoPlayer::Play"))
            return g_play = reinterpret_cast<Play>(original), reinterpret_cast<void*>(&PlayAtGameVolume);
        if (Named(name, "UnityEngine.Video.VideoPlayer::get_isPlaying"))
            return g_isPlaying = reinterpret_cast<IsPlaying>(original), reinterpret_cast<void*>(&IsPlayingOrSkipped);
        return original;
    }
}
