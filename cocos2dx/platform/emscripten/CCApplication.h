#ifndef __CC_APPLICATION_EMSCRIPTEN_H__
#define __CC_APPLICATION_EMSCRIPTEN_H__

#include "platform/CCCommon.h"
#include "platform/CCApplicationProtocol.h"
#include <string>

NS_CC_BEGIN

class CC_DLL CCApplication : public CCApplicationProtocol
{
public:
    CCApplication();
    virtual ~CCApplication();

    void setAnimationInterval(double interval) override;
    int run();

    static CCApplication* sharedApplication();

    virtual ccLanguageType getCurrentLanguage() override;
    virtual TargetPlatform getTargetPlatform() override;

    CC_DEPRECATED_ATTRIBUTE void setResourceRootPath(const std::string& rootResDir);
    CC_DEPRECATED_ATTRIBUTE const std::string& getResourceRootPath(void);

protected:
    double m_dAnimationInterval;
    std::string m_resourceRootPath;
    static CCApplication* sm_pSharedApplication;
};

NS_CC_END

#endif /* __CC_APPLICATION_EMSCRIPTEN_H__ */
