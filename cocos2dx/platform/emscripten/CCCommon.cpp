#include "platform/CCCommon.h"
#include "CCStdC.h"
#include <emscripten.h>

NS_CC_BEGIN

#define MAX_LEN (cocos2d::kMaxLogLen + 1)

void CCLog(const char* pszFormat, ...)
{
#if defined(COCOS2D_DEBUG) && COCOS2D_DEBUG > 0
    char szBuf[MAX_LEN];

    va_list ap;
    va_start(ap, pszFormat);
    vsnprintf(szBuf, MAX_LEN, pszFormat, ap);
    va_end(ap);

    size_t len = strlen(szBuf);
    while (len && szBuf[len - 1] == '\n')
    {
        szBuf[len - 1] = '\0';
        len--;
    }

    printf("cocos2d: %s\n", szBuf);
#else
    CC_UNUSED_PARAM(pszFormat);
#endif
}

void CCMessageBox(const char* pszMsg, const char* pszTitle)
{
    fprintf(stderr, "[MessageBox] %s: %s\n", pszTitle ? pszTitle : "", pszMsg ? pszMsg : "");
    EM_ASM({
        if (window.NSOnToast) {
            window.NSOnToast(UTF8ToString($0), UTF8ToString($1));
        }
    }, pszTitle ? pszTitle : "", pszMsg ? pszMsg : "");
}

void CCLuaLog(const char* pszFormat)
{
    puts(pszFormat ? pszFormat : "");
}

NS_CC_END
