#ifndef __CC_WEB_BATCHER_H__
#define __CC_WEB_BATCHER_H__

#ifdef __EMSCRIPTEN__

#include "CCGL.h"
#include "ccTypes.h"

namespace cocos2d {

class CCGLProgram;

bool ccWebIsWebGL2();
void ccWebSetWebGL2(bool isWebGL2);

void ccWebBatchInit();
void ccWebBatchDrawQuad(GLuint textureId,
                        GLenum blendSrc,
                        GLenum blendDst,
                        CCGLProgram* program,
                        const ccV3F_C4B_T2F_Quad& localQuad);
void ccWebBatchFlush();
void ccWebBatchResetFrameStats(unsigned int* outFlushes, unsigned int* outQuads);

} // namespace cocos2d

#endif // __EMSCRIPTEN__

#endif // __CC_WEB_BATCHER_H__
