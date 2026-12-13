#include "CCFileUtilsEmscripten.h"
#include "platform/CCCommon.h"
#include "ccMacros.h"
#include <sys/stat.h>
#include <unistd.h>

NS_CC_BEGIN

CCFileUtils* CCFileUtils::sharedFileUtils()
{
    if (s_sharedFileUtils == NULL)
    {
        s_sharedFileUtils = new CCFileUtilsEmscripten();
        s_sharedFileUtils->init();
    }
    return s_sharedFileUtils;
}

CCFileUtilsEmscripten::CCFileUtilsEmscripten()
{
}

bool CCFileUtilsEmscripten::init()
{
    m_strDefaultResRootPath = "/Resources/";
    m_writablePath = "/save/";

    struct stat st;
    if (stat("/save", &st) != 0)
    {
        mkdir("/save", 0755);
    }

    return CCFileUtils::init();
}

std::string CCFileUtilsEmscripten::getWritablePath()
{
    struct stat st;
    if (stat("/save", &st) != 0)
    {
        mkdir("/save", 0755);
    }
    return m_writablePath;
}

bool CCFileUtilsEmscripten::isFileExist(const std::string& strFilePath)
{
    if (strFilePath.empty())
    {
        return false;
    }

    std::string strPath = strFilePath;
    if (!isAbsolutePath(strPath))
    {
        strPath.insert(0, m_strDefaultResRootPath);
    }

    struct stat sts;
    return (stat(strPath.c_str(), &sts) != -1);
}

NS_CC_END
