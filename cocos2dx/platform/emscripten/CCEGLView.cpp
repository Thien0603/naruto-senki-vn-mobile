#include "CCEGLView.h"
#include "CCWebBatcher.h"
#include "CCGL.h"
#include "ccMacros.h"
#include "CCDirector.h"
#include "touch_dispatcher/CCTouch.h"
#include "touch_dispatcher/CCTouchDispatcher.h"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <math.h>

NS_CC_BEGIN

static double s_cachedCssW = 0.0;
static double s_cachedCssH = 0.0;

EM_JS(void, ns_js_get_canvas_rect, (double* outW, double* outH), {
    var canvas = document.getElementById('canvas');
    if (!canvas) {
        HEAPF64[outW >> 3] = 1280;
        HEAPF64[outH >> 3] = 720;
        return;
    }
    var rect = canvas.getBoundingClientRect();
    HEAPF64[outW >> 3] = rect.width > 0 ? rect.width : canvas.width;
    HEAPF64[outH >> 3] = rect.height > 0 ? rect.height : canvas.height;
});

static void refreshCanvasCssRect()
{
    ns_js_get_canvas_rect(&s_cachedCssW, &s_cachedCssH);
    if (s_cachedCssW <= 0.0) s_cachedCssW = 1.0;
    if (s_cachedCssH <= 0.0) s_cachedCssH = 1.0;
}

EM_JS(void, ns_js_set_title, (const char* title), {
    if (title) {
        document.title = UTF8ToString(title);
    }
});

CCEGLView::CCEGLView()
    : m_fFrameZoomFactor(1.0f)
    , bIsInit(false)
    , m_webglContext(0)
{
}

CCEGLView::~CCEGLView()
{
}

void CCEGLView::setTitle(const char* title)
{
    ns_js_set_title(title);
}

void CCEGLView::setIcon(const char* path)
{
    CC_UNUSED_PARAM(path);
}

void CCEGLView::setFrameSize(float width, float height)
{
    CCAssert(width > 0 && height > 0, "invalid canvas size");

    emscripten_set_canvas_element_size("#canvas", (int)width, (int)height);

    if (!bIsInit)
    {
        EmscriptenWebGLContextAttributes attrs;
        emscripten_webgl_init_context_attributes(&attrs);
        attrs.alpha = EM_FALSE;
        attrs.depth = EM_FALSE;
        attrs.stencil = EM_TRUE;
        attrs.antialias = EM_FALSE;
        attrs.preserveDrawingBuffer = EM_FALSE;
        attrs.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
        attrs.majorVersion = 2;
        attrs.minorVersion = 0;

        m_webglContext = emscripten_webgl_create_context("#canvas", &attrs);
        bool isWebGL2 = (m_webglContext > 0);
        if (m_webglContext <= 0)
        {
            attrs.majorVersion = 1;
            attrs.minorVersion = 0;
            m_webglContext = emscripten_webgl_create_context("#canvas", &attrs);
            isWebGL2 = false;
        }
        if (m_webglContext <= 0)
        {
            CCLog("Failed to create WebGL context: %d", (int)m_webglContext);
            return;
        }
        emscripten_webgl_make_context_current(m_webglContext);
        ccWebSetWebGL2(isWebGL2);

        bIsInit = initGL();
        if (bIsInit)
        {
            ccWebBatchInit();
        }
    }

    CCEGLViewProtocol::setFrameSize(width, height);
    refreshCanvasCssRect();
}

void CCEGLView::updateFrameSize(float width, float height)
{
    if (width <= 0 || height <= 0) return;

    emscripten_set_canvas_element_size("#canvas", (int)width, (int)height);
    m_obScreenSize = CCSize(width, height);
    refreshCanvasCssRect();

    if (m_eResolutionPolicy != kResolutionUnKnown)
    {
        float baseH = m_obDesignResolutionSize.height > 0 ? m_obDesignResolutionSize.height : 320.0f;
        float baseW = m_obDesignResolutionSize.width > 0 ? m_obDesignResolutionSize.width : 570.0f;
        setDesignResolutionSize(baseW, baseH, m_eResolutionPolicy);
    }
    else
    {
        m_obDesignResolutionSize = m_obScreenSize;
    }

    CCDirector::sharedDirector()->setProjection(CCDirector::sharedDirector()->getProjection());
}

void CCEGLView::setFrameZoomFactor(float fZoomFactor)
{
    m_fFrameZoomFactor = fZoomFactor;
}

float CCEGLView::getFrameZoomFactor()
{
    return m_fFrameZoomFactor;
}

void CCEGLView::setViewPortInPoints(float x, float y, float w, float h)
{
    CCEGLViewProtocol::setViewPortInPoints(x, y, w, h);
}

void CCEGLView::setScissorInPoints(float x, float y, float w, float h)
{
    CCEGLViewProtocol::setScissorInPoints(x, y, w, h);
}

bool CCEGLView::isOpenGLReady()
{
    return bIsInit;
}

void CCEGLView::end()
{
    emscripten_cancel_main_loop();
}

void CCEGLView::swapBuffers()
{
}

void CCEGLView::setIMEKeyboardState(bool bOpen)
{
    CC_UNUSED_PARAM(bOpen);
}

bool CCEGLView::initGL()
{
    const GLubyte* glVersion = glGetString(GL_VERSION);
    CCLog("WebGL initialized: %s", glVersion ? (const char*)glVersion : "unknown");
    return true;
}

CCEGLView* CCEGLView::sharedOpenGLView()
{
    static CCEGLView* s_pEglView = NULL;
    if (s_pEglView == NULL)
    {
        s_pEglView = new CCEGLView();
    }
    return s_pEglView;
}

NS_CC_END

extern "C" {

EMSCRIPTEN_KEEPALIVE void ns_on_touch(int phase, int id, float x, float y)
{
    cocos2d::CCEGLView* view = cocos2d::CCEGLView::sharedOpenGLView();
    if (!view || !view->isOpenGLReady()) return;
    if (phase == 0)
        view->handleTouchesBegin(1, &id, &x, &y);
    else if (phase == 1)
        view->handleTouchesMove(1, &id, &x, &y);
    else if (phase == 2)
        view->handleTouchesEnd(1, &id, &x, &y);
    else if (phase == 3)
        view->handleTouchesCancel(1, &id, &x, &y);
}

EMSCRIPTEN_KEEPALIVE void ns_on_resize(int width, int height)
{
    if (width <= 0 || height <= 0) return;
    cocos2d::CCEGLView* view = cocos2d::CCEGLView::sharedOpenGLView();
    if (view && view->isOpenGLReady())
    {
        view->updateFrameSize((float)width, (float)height);
    }
}

void ns_sync_save_fs()
{
    EM_ASM({
        if (window.NSSyncSave) {
            window.NSSyncSave();
        }
    });
}

}
