#include <string.h>
#include <stdlib.h>
#include <emscripten.h>

#include "platform/CCImage.h"
#include "platform/CCCommon.h"
#include "CCStdC.h"
#include "platform/CCFileUtils.h"
#include "support/image_support/TGAlib.h"
#include "png.h"

NS_CC_BEGIN

#define CC_RGB_PREMULTIPLY_ALPHA(vr, vg, vb, va) \
    (unsigned)(((unsigned)((unsigned char)(vr) * ((unsigned char)(va) + 1)) >> 8) | \
    ((unsigned)((unsigned char)(vg) * ((unsigned char)(va) + 1) >> 8) << 8) | \
    ((unsigned)((unsigned char)(vb) * ((unsigned char)(va) + 1) >> 8) << 16) | \
    ((unsigned)(unsigned char)(va) << 24))

typedef struct
{
    unsigned char* data;
    int size;
    int offset;
} tImageSource;

static void pngReadCallback(png_structp png_ptr, png_bytep data, png_size_t length)
{
    tImageSource* isource = (tImageSource*)png_get_io_ptr(png_ptr);
    if ((int)(isource->offset + length) <= isource->size)
    {
        memcpy(data, isource->data + isource->offset, length);
        isource->offset += (int)length;
    }
    else
    {
        png_error(png_ptr, "pngReaderCallback failed");
    }
}

EM_JS(unsigned char*, ns_js_render_text, (
    const char* textPtr,
    int reqWidth,
    int reqHeight,
    int alignMask,
    const char* fontNamePtr,
    int fontSize,
    int* outWidth,
    int* outHeight
), {
    var text = UTF8ToString(textPtr || 0);
    var fontName = fontNamePtr ? UTF8ToString(fontNamePtr) : '';
    var size = fontSize > 0 ? fontSize : 16;
    if (!fontName || fontName.indexOf('.ttf') !== -1 || fontName === 'Arial' || fontName === 'Microsoft YaHei' || fontName === 'Helvetica') {
        fontName = '-apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif';
    }

    var canvas = document.createElement('canvas');
    var ctx = canvas.getContext('2d');
    var fontSpec = size + 'px ' + fontName;
    ctx.font = fontSpec;

    var rawLines = (text || ' ').split('\n');
    var lines = [];
    if (reqWidth > 0) {
        for (var r = 0; r < rawLines.length; r++) {
            var line = rawLines[r];
            var words = line.split(/(\s+)/);
            var cur = '';
            for (var w = 0; w < words.length; w++) {
                var test = cur + words[w];
                if (ctx.measureText(test).width > reqWidth && cur.length > 0) {
                    lines.push(cur.trimRight());
                    cur = words[w].trimLeft();
                } else {
                    cur = test;
                }
            }
            lines.push(cur);
        }
    } else {
        lines = rawLines;
    }

    var maxW = 1;
    for (var i = 0; i < lines.length; i++) {
        var mw = Math.ceil(ctx.measureText(lines[i]).width);
        if (mw > maxW) maxW = mw;
    }

    var lineHeight = Math.ceil(size * 1.25);
    var w = reqWidth > 0 ? reqWidth : Math.max(2, maxW + 4);
    var totalTextH = Math.max(lineHeight, lines.length * lineHeight);
    var h = reqHeight > 0 ? reqHeight : Math.max(2, totalTextH);

    canvas.width = w;
    canvas.height = h;
    ctx = canvas.getContext('2d');
    ctx.clearRect(0, 0, w, h);
    ctx.font = fontSpec;
    ctx.fillStyle = '#ffffff';
    ctx.textBaseline = 'top';

    var hAlign = alignMask & 0x0F; // 1: left, 2: right, 3: center
    var vAlign = (alignMask >> 4) & 0x0F; // 1: top, 2: bottom, 3: center

    var startY = 0;
    if (vAlign === 3) startY = Math.max(0, (h - totalTextH) * 0.5);
    else if (vAlign === 2) startY = Math.max(0, h - totalTextH);

    for (var li = 0; li < lines.length; li++) {
        var ln = lines[li];
        var lw = ctx.measureText(ln).width;
        var x = 0;
        if (hAlign === 3) x = (w - lw) * 0.5;
        else if (hAlign === 2) x = w - lw;
        ctx.fillText(ln, x, startY + li * lineHeight);
    }

    var imgData = ctx.getImageData(0, 0, w, h).data;
    var byteLen = w * h * 4;
    var ptr = _malloc(byteLen);
    HEAPU8.set(imgData, ptr);
    HEAP32[outWidth >> 2] = w;
    HEAP32[outHeight >> 2] = h;
    return ptr;
});

CCImage::CCImage()
    : m_nWidth(0)
    , m_nHeight(0)
    , m_nBitsPerComponent(0)
    , m_pData(0)
    , m_bHasAlpha(false)
    , m_bPreMulti(false)
{
}

CCImage::~CCImage()
{
    CC_SAFE_DELETE_ARRAY(m_pData);
}

bool CCImage::initWithImageFile(const char* strPath, EImageFormat eImgFmt)
{
    bool bRet = false;
    unsigned long nSize = 0;
    std::string fullPath = CCFileUtils::sharedFileUtils()->fullPathForFilename(strPath);
    unsigned char* pBuffer = CCFileUtils::sharedFileUtils()->getFileData(fullPath.c_str(), "rb", &nSize);
    if (pBuffer != NULL && nSize > 0)
    {
        bRet = initWithImageData(pBuffer, (int)nSize, eImgFmt);
    }
    CC_SAFE_DELETE_ARRAY(pBuffer);
    return bRet;
}

bool CCImage::initWithImageFileThreadSafe(const char* fullpath, EImageFormat imageType)
{
    return initWithImageFile(fullpath, imageType);
}

bool CCImage::initWithImageData(void* pData,
                                int nDataLen,
                                EImageFormat eFmt,
                                int nWidth,
                                int nHeight,
                                int nBitsPerComponent)
{
    bool bRet = false;
    do
    {
        CC_BREAK_IF(!pData || nDataLen <= 0);

        if (kFmtPng == eFmt)
        {
            bRet = _initWithPngData(pData, nDataLen);
            break;
        }
        else if (kFmtJpg == eFmt)
        {
            bRet = _initWithJpgData(pData, nDataLen);
            break;
        }
        else if (kFmtTiff == eFmt)
        {
            bRet = _initWithTiffData(pData, nDataLen);
            break;
        }
        else if (kFmtWebp == eFmt)
        {
            bRet = _initWithWebpData(pData, nDataLen);
            break;
        }
        else if (kFmtRawData == eFmt)
        {
            bRet = _initWithRawData(pData, nDataLen, nWidth, nHeight, nBitsPerComponent, false);
            break;
        }
        else
        {
            if (nDataLen > 8)
            {
                unsigned char* pHead = (unsigned char*)pData;
                if (pHead[0] == 0x89 && pHead[1] == 0x50 && pHead[2] == 0x4E && pHead[3] == 0x47 &&
                    pHead[4] == 0x0D && pHead[5] == 0x0A && pHead[6] == 0x1A && pHead[7] == 0x0A)
                {
                    bRet = _initWithPngData(pData, nDataLen);
                    break;
                }
            }
        }
    } while (0);
    return bRet;
}

bool CCImage::_initWithPngData(void* pData, int nDatalen)
{
#define PNGSIGSIZE 8
    bool bRet = false;
    png_byte header[PNGSIGSIZE] = {0};
    png_structp png_ptr = 0;
    png_infop info_ptr = 0;

    do
    {
        CC_BREAK_IF(nDatalen < PNGSIGSIZE);
        memcpy(header, pData, PNGSIGSIZE);
        CC_BREAK_IF(png_sig_cmp(header, 0, PNGSIGSIZE));

        png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0);
        CC_BREAK_IF(!png_ptr);

        info_ptr = png_create_info_struct(png_ptr);
        CC_BREAK_IF(!info_ptr);

        CC_BREAK_IF(setjmp(png_jmpbuf(png_ptr)));

        tImageSource imageSource;
        imageSource.data = (unsigned char*)pData;
        imageSource.size = nDatalen;
        imageSource.offset = 0;
        png_set_read_fn(png_ptr, &imageSource, pngReadCallback);

        png_read_info(png_ptr, info_ptr);

        m_nWidth = (short)png_get_image_width(png_ptr, info_ptr);
        m_nHeight = (short)png_get_image_height(png_ptr, info_ptr);
        m_nBitsPerComponent = png_get_bit_depth(png_ptr, info_ptr);
        png_uint_32 color_type = png_get_color_type(png_ptr, info_ptr);

        if (color_type == PNG_COLOR_TYPE_PALETTE)
        {
            png_set_palette_to_rgb(png_ptr);
        }
        if (color_type == PNG_COLOR_TYPE_GRAY && m_nBitsPerComponent < 8)
        {
            png_set_expand_gray_1_2_4_to_8(png_ptr);
        }
        if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
        {
            png_set_tRNS_to_alpha(png_ptr);
        }
        if (m_nBitsPerComponent == 16)
        {
            png_set_strip_16(png_ptr);
        }
        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        {
            png_set_gray_to_rgb(png_ptr);
        }

        m_nBitsPerComponent = 8;
        png_read_update_info(png_ptr, info_ptr);
        png_uint_32 rowbytes = png_get_rowbytes(png_ptr, info_ptr);

        png_bytep* row_pointers = (png_bytep*)malloc(sizeof(png_bytep) * m_nHeight);
        m_pData = new unsigned char[rowbytes * m_nHeight];
        if (!m_pData || !row_pointers)
        {
            CC_SAFE_FREE(row_pointers);
            break;
        }

        for (unsigned short i = 0; i < m_nHeight; ++i)
        {
            row_pointers[i] = m_pData + i * rowbytes;
        }
        png_read_image(png_ptr, row_pointers);
        png_read_end(png_ptr, NULL);

        png_uint_32 channel = rowbytes / m_nWidth;
        if (channel == 4)
        {
            m_bHasAlpha = true;
            unsigned int* tmp = (unsigned int*)m_pData;
            for (unsigned short i = 0; i < m_nHeight; i++)
            {
                const unsigned char* row = row_pointers[i];
                for (unsigned int j = 0; j < rowbytes; j += 4)
                {
                    unsigned char a = row[j + 3];
                    if (a == 0)
                    {
                        *tmp++ = 0;
                    }
                    else if (a == 255)
                    {
                        *tmp++ = (unsigned int)(row[j] | (row[j + 1] << 8) | (row[j + 2] << 16) | 0xFF000000u);
                    }
                    else
                    {
                        *tmp++ = CC_RGB_PREMULTIPLY_ALPHA(row[j], row[j + 1], row[j + 2], a);
                    }
                }
            }
            m_bPreMulti = true;
        }
        else
        {
            m_bHasAlpha = false;
            m_bPreMulti = false;
        }

        CC_SAFE_FREE(row_pointers);
        bRet = true;
    } while (0);

    if (png_ptr)
    {
        png_destroy_read_struct(&png_ptr, (info_ptr) ? &info_ptr : 0, 0);
    }
    return bRet;
}

bool CCImage::_initWithJpgData(void* pData, int nDatalen)
{
    CC_UNUSED_PARAM(pData);
    CC_UNUSED_PARAM(nDatalen);
    return false;
}

bool CCImage::_initWithTiffData(void* pData, int nDataLen)
{
    CC_UNUSED_PARAM(pData);
    CC_UNUSED_PARAM(nDataLen);
    return false;
}

bool CCImage::_initWithWebpData(void* pData, int nDataLen)
{
    CC_UNUSED_PARAM(pData);
    CC_UNUSED_PARAM(nDataLen);
    return false;
}

bool CCImage::_initWithRawData(void* pData, int nDatalen, int nWidth, int nHeight, int nBitsPerComponent, bool bPreMulti)
{
    bool bRet = false;
    do
    {
        CC_BREAK_IF(0 == nWidth || 0 == nHeight);
        m_nBitsPerComponent = nBitsPerComponent;
        m_nHeight = (short)nHeight;
        m_nWidth = (short)nWidth;
        m_bHasAlpha = true;
        m_bPreMulti = bPreMulti;

        int nBytesPerComponent = 4;
        int nSize = nHeight * nWidth * nBytesPerComponent;
        m_pData = new unsigned char[nSize];
        CC_BREAK_IF(!m_pData);
        memcpy(m_pData, pData, nSize);
        bRet = true;
    } while (0);
    return bRet;
}

bool CCImage::initWithString(
    const char* pText,
    int nWidth,
    int nHeight,
    ETextAlign eAlignMask,
    const char* pFontName,
    int nSize)
{
    if (!pText) return false;

    int w = 0, h = 0;
    unsigned char* raw = ns_js_render_text(
        pText,
        nWidth,
        nHeight,
        (int)eAlignMask,
        pFontName ? pFontName : "",
        nSize,
        &w,
        &h
    );

    if (!raw || w <= 0 || h <= 0)
    {
        if (raw) free(raw);
        return false;
    }

    int totalBytes = w * h * 4;
    m_pData = new unsigned char[totalBytes];
    unsigned int* dst = (unsigned int*)m_pData;
    int pxCount = w * h;
    for (int i = 0; i < pxCount; ++i)
    {
        unsigned char* p = raw + i * 4;
        dst[i] = CC_RGB_PREMULTIPLY_ALPHA(p[0], p[1], p[2], p[3]);
    }
    free(raw);

    m_nWidth = (short)w;
    m_nHeight = (short)h;
    m_bHasAlpha = true;
    m_bPreMulti = true;
    m_nBitsPerComponent = 8;
    return true;
}

bool CCImage::saveToFile(const char* pszFilePath, bool bIsToRGB)
{
    CC_UNUSED_PARAM(pszFilePath);
    CC_UNUSED_PARAM(bIsToRGB);
    return false;
}

NS_CC_END
