#include "CCApplication.h"
#include "CCDirector.h"
#include "ccMacros.h"
#include "CCWebBatcher.h"
#include "platform/CCFileUtils.h"
#include <emscripten.h>
#include <string>

NS_CC_BEGIN

CCApplication* CCApplication::sm_pSharedApplication = 0;

static double s_fpsLastMs = 0.0;
static int s_fpsFrames = 0;

static void ns_emscripten_main_loop()
{
    g_uNumberOfDraws = 0;
    CCDirector::sharedDirector()->mainLoop();
    unsigned int flushes = 0, quads = 0;
    ccWebBatchResetFrameStats(&flushes, &quads);
    unsigned int draws = g_uNumberOfDraws;
    s_fpsFrames++;
    double now = emscripten_get_now();
    if (s_fpsLastMs <= 0.0)
    {
        s_fpsLastMs = now;
    }
    else if (now - s_fpsLastMs >= 1000.0)
    {
        int fps = (int)((s_fpsFrames * 1000.0) / (now - s_fpsLastMs) + 0.5);
        EM_ASM({
            if (window.NSUpdateFps) window.NSUpdateFps($0, $1);
        }, fps, draws);
        s_fpsFrames = 0;
        s_fpsLastMs = now;
    }
}

CCApplication::CCApplication()
    : m_dAnimationInterval(1.0 / 60.0)
{
    CC_ASSERT(!sm_pSharedApplication);
    sm_pSharedApplication = this;
}

CCApplication::~CCApplication()
{
    CC_ASSERT(this == sm_pSharedApplication);
    sm_pSharedApplication = NULL;
}

int CCApplication::run()
{
    if (!applicationDidFinishLaunching())
    {
        return 0;
    }

    emscripten_set_main_loop(ns_emscripten_main_loop, 0, 0);
    return 0;
}

void CCApplication::setAnimationInterval(double interval)
{
    m_dAnimationInterval = interval;
}

void CCApplication::setResourceRootPath(const std::string& rootResDir)
{
    m_resourceRootPath = rootResDir;
    if (!m_resourceRootPath.empty() && m_resourceRootPath.back() != '/')
    {
        m_resourceRootPath += '/';
    }
    CCFileUtils* pFileUtils = CCFileUtils::sharedFileUtils();
    std::vector<std::string> searchPaths = pFileUtils->getSearchPaths();
    searchPaths.insert(searchPaths.begin(), m_resourceRootPath);
    pFileUtils->setSearchPaths(searchPaths);
}

const std::string& CCApplication::getResourceRootPath(void)
{
    return m_resourceRootPath;
}

TargetPlatform CCApplication::getTargetPlatform()
{
    return kTargetEmscripten;
}

CCApplication* CCApplication::sharedApplication()
{
    CC_ASSERT(sm_pSharedApplication);
    return sm_pSharedApplication;
}

ccLanguageType CCApplication::getCurrentLanguage()
{
    return kLanguageEnglish;
}

NS_CC_END
