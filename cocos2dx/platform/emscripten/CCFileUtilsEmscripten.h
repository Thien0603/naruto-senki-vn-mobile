#ifndef __CC_FILEUTILS_EMSCRIPTEN_H__
#define __CC_FILEUTILS_EMSCRIPTEN_H__

#include "platform/CCFileUtils.h"
#include "platform/CCPlatformMacros.h"
#include "ccTypes.h"
#include <string>

NS_CC_BEGIN

class CC_DLL CCFileUtilsEmscripten : public CCFileUtils
{
    friend class CCFileUtils;
    CCFileUtilsEmscripten();
    std::string m_writablePath;

public:
    bool init() override;
    virtual std::string getWritablePath() override;
    virtual bool isFileExist(const std::string& strFilePath) override;
};

NS_CC_END

#endif /* __CC_FILEUTILS_EMSCRIPTEN_H__ */
