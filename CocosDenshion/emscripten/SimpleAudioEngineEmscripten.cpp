#include "SimpleAudioEngine.h"
#include <emscripten.h>
#include <string>

namespace CocosDenshion {

static std::string normalizeAudioUrl(const char* pszFilePath)
{
    if (!pszFilePath || !*pszFilePath) return "";
    std::string p(pszFilePath);
    for (char& ch : p)
    {
        if (ch == '\\') ch = '/';
    }

    const std::string resPrefix = "/Resources/";
    if (p.rfind(resPrefix, 0) == 0)
    {
        p = p.substr(resPrefix.size());
    }
    const std::string dotPrefix = "./";
    if (p.rfind(dotPrefix, 0) == 0)
    {
        p = p.substr(dotPrefix.size());
    }
    while (!p.empty() && p[0] == '/')
    {
        p = p.substr(1);
    }

    auto endsWithCI = [](const std::string& s, const char* suf) -> bool {
        size_t slen = strlen(suf);
        if (s.size() < slen) return false;
        for (size_t i = 0; i < slen; ++i) {
            char a = s[s.size() - slen + i];
            char b = suf[i];
            if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
            if (a != b) return false;
        }
        return true;
    };
    if (endsWithCI(p, ".ogg") || endsWithCI(p, ".wav") || endsWithCI(p, ".mp3"))
    {
        p.replace(p.size() - 4, 4, ".mp3");
    }

    return std::string("./audio/") + p;
}

static SimpleAudioEngine* s_pSharedEngine = nullptr;

SimpleAudioEngine::SimpleAudioEngine()
{
}

SimpleAudioEngine::~SimpleAudioEngine()
{
}

SimpleAudioEngine* SimpleAudioEngine::sharedEngine()
{
    if (!s_pSharedEngine)
    {
        s_pSharedEngine = new SimpleAudioEngine();
    }
    return s_pSharedEngine;
}

void SimpleAudioEngine::end()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.end) window.NSAudio.end();
    });
    delete s_pSharedEngine;
    s_pSharedEngine = nullptr;
}

void SimpleAudioEngine::preloadBackgroundMusic(const char* pszFilePath)
{
    std::string url = normalizeAudioUrl(pszFilePath);
    if (url.empty()) return;
    EM_ASM({
        if (window.NSAudio && window.NSAudio.preloadMusic) window.NSAudio.preloadMusic(UTF8ToString($0));
    }, url.c_str());
}

void SimpleAudioEngine::playBackgroundMusic(const char* pszFilePath, bool bLoop)
{
    std::string url = normalizeAudioUrl(pszFilePath);
    if (url.empty()) return;
    EM_ASM({
        if (window.NSAudio && window.NSAudio.playMusic) window.NSAudio.playMusic(UTF8ToString($0), !!$1);
    }, url.c_str(), bLoop ? 1 : 0);
}

void SimpleAudioEngine::stopBackgroundMusic(bool bReleaseData)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.stopMusic) window.NSAudio.stopMusic(!!$0);
    }, bReleaseData ? 1 : 0);
}

void SimpleAudioEngine::pauseBackgroundMusic()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.pauseMusic) window.NSAudio.pauseMusic();
    });
}

void SimpleAudioEngine::resumeBackgroundMusic()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.resumeMusic) window.NSAudio.resumeMusic();
    });
}

void SimpleAudioEngine::rewindBackgroundMusic()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.rewindMusic) window.NSAudio.rewindMusic();
    });
}

bool SimpleAudioEngine::willPlayBackgroundMusic()
{
    return true;
}

bool SimpleAudioEngine::isBackgroundMusicPlaying()
{
    return EM_ASM_INT({
        return (window.NSAudio && window.NSAudio.isMusicPlaying) ? (window.NSAudio.isMusicPlaying() ? 1 : 0) : 0;
    }) != 0;
}

float SimpleAudioEngine::getBackgroundMusicVolume()
{
    return (float)EM_ASM_DOUBLE({
        return (window.NSAudio && window.NSAudio.getMusicVolume) ? window.NSAudio.getMusicVolume() : 1.0;
    });
}

void SimpleAudioEngine::setBackgroundMusicVolume(float volume)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.setMusicVolume) window.NSAudio.setMusicVolume($0);
    }, (double)volume);
}

float SimpleAudioEngine::getEffectsVolume()
{
    return (float)EM_ASM_DOUBLE({
        return (window.NSAudio && window.NSAudio.getEffectsVolume) ? window.NSAudio.getEffectsVolume() : 1.0;
    });
}

void SimpleAudioEngine::setEffectsVolume(float volume)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.setEffectsVolume) window.NSAudio.setEffectsVolume($0);
    }, (double)volume);
}

unsigned int SimpleAudioEngine::playEffect(const char* pszFilePath, bool bLoop)
{
    std::string url = normalizeAudioUrl(pszFilePath);
    if (url.empty()) return 0;
    return (unsigned int)EM_ASM_INT({
        return (window.NSAudio && window.NSAudio.playEffect) ? window.NSAudio.playEffect(UTF8ToString($0), !!$1) : 0;
    }, url.c_str(), bLoop ? 1 : 0);
}

void SimpleAudioEngine::pauseEffect(unsigned int nSoundId)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.pauseEffect) window.NSAudio.pauseEffect($0);
    }, nSoundId);
}

void SimpleAudioEngine::pauseAllEffects()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.pauseAllEffects) window.NSAudio.pauseAllEffects();
    });
}

void SimpleAudioEngine::resumeEffect(unsigned int nSoundId)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.resumeEffect) window.NSAudio.resumeEffect($0);
    }, nSoundId);
}

void SimpleAudioEngine::resumeAllEffects()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.resumeAllEffects) window.NSAudio.resumeAllEffects();
    });
}

void SimpleAudioEngine::stopEffect(unsigned int nSoundId)
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.stopEffect) window.NSAudio.stopEffect($0);
    }, nSoundId);
}

void SimpleAudioEngine::stopAllEffects()
{
    EM_ASM({
        if (window.NSAudio && window.NSAudio.stopAllEffects) window.NSAudio.stopAllEffects();
    });
}

void SimpleAudioEngine::preloadEffect(const char* pszFilePath)
{
    std::string url = normalizeAudioUrl(pszFilePath);
    if (url.empty()) return;
    EM_ASM({
        if (window.NSAudio && window.NSAudio.preloadEffect) window.NSAudio.preloadEffect(UTF8ToString($0));
    }, url.c_str());
}

void SimpleAudioEngine::unloadEffect(const char* pszFilePath)
{
    std::string url = normalizeAudioUrl(pszFilePath);
    if (url.empty()) return;
    EM_ASM({
        if (window.NSAudio && window.NSAudio.unloadEffect) window.NSAudio.unloadEffect(UTF8ToString($0));
    }, url.c_str());
}

} // namespace CocosDenshion
