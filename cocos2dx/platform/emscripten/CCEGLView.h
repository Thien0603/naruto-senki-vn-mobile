#ifndef __CCEGLVIEW_EMSCRIPTEN_H__
#define __CCEGLVIEW_EMSCRIPTEN_H__

#include "platform/CCCommon.h"
#include "cocoa/CCGeometry.h"
#include "platform/CCEGLViewProtocol.h"
#include <emscripten/html5.h>

NS_CC_BEGIN

class CCEGLView : public CCEGLViewProtocol
{
public:
    CCEGLView();
    virtual ~CCEGLView();

    virtual void setFrameSize(float width, float height) override;
    virtual void setViewPortInPoints(float x, float y, float w, float h) override;
    virtual void setScissorInPoints(float x, float y, float w, float h) override;
    void updateFrameSize(float width, float height);

    void setTitle(const char* title);
    void setIcon(const char* path);
    void setFrameZoomFactor(float fZoomFactor);
    float getFrameZoomFactor();

    virtual bool isOpenGLReady() override;
    virtual void end() override;
    virtual void swapBuffers() override;
    virtual void setIMEKeyboardState(bool bOpen) override;

    static CCEGLView* sharedOpenGLView();

    float m_fFrameZoomFactor;

private:
    bool initGL();
    bool bIsInit;
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_webglContext;
};

NS_CC_END

#endif /* __CCEGLVIEW_EMSCRIPTEN_H__ */
