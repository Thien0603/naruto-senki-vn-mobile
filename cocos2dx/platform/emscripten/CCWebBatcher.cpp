#include "CCWebBatcher.h"

#ifdef __EMSCRIPTEN__

#include "shaders/CCGLProgram.h"
#include "shaders/ccGLStateCache.h"
#include "CCDirector.h"
#include "kazmath/GL/matrix.h"
#include <string.h>

#ifdef glGenVertexArrays
#undef glGenVertexArrays
#endif
#ifdef glBindVertexArray
#undef glBindVertexArray
#endif
#ifdef glDeleteVertexArrays
#undef glDeleteVertexArrays
#endif

extern "C" {
void glGenVertexArrays(GLsizei n, GLuint* arrays);
void glBindVertexArray(GLuint array);
void glDeleteVertexArrays(GLsizei n, const GLuint* arrays);
}

namespace cocos2d {

namespace {

constexpr int kMaxBatchQuads = 512;

bool s_isWebGL2 = false;
bool s_initialized = false;
GLuint s_vbo = 0;
GLuint s_ibo = 0;
GLuint s_vao = 0;

ccV3F_C4B_T2F_Quad s_quads[kMaxBatchQuads];
int s_quadCount = 0;

GLuint s_curTex = 0;
GLenum s_curBlendSrc = GL_ONE;
GLenum s_curBlendDst = GL_ONE_MINUS_SRC_ALPHA;
CCGLProgram* s_curProgram = nullptr;

unsigned int s_frameFlushes = 0;
unsigned int s_frameQuads = 0;

inline void transformVertex(const float* m, const ccVertex3F& src, ccVertex3F& dst)
{
    const float x = src.x;
    const float y = src.y;
    const float z = src.z;
    dst.x = m[0] * x + m[4] * y + m[8] * z + m[12];
    dst.y = m[1] * x + m[5] * y + m[9] * z + m[13];
    dst.z = m[2] * x + m[6] * y + m[10] * z + m[14];
}

} // namespace

bool ccWebIsWebGL2()
{
    return s_isWebGL2;
}

void ccWebSetWebGL2(bool isWebGL2)
{
    s_isWebGL2 = isWebGL2;
}

void ccWebBatchInit()
{
    if (s_initialized)
        return;

    glGenBuffers(1, &s_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(s_quads), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    GLushort indices[kMaxBatchQuads * 6];
    for (int i = 0; i < kMaxBatchQuads; ++i)
    {
        GLushort base = (GLushort)(i * 4);
        int idx = i * 6;
        indices[idx + 0] = (GLushort)(base + 0);
        indices[idx + 1] = (GLushort)(base + 1);
        indices[idx + 2] = (GLushort)(base + 2);
        indices[idx + 3] = (GLushort)(base + 2);
        indices[idx + 4] = (GLushort)(base + 1);
        indices[idx + 5] = (GLushort)(base + 3);
    }

    glGenBuffers(1, &s_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    if (s_isWebGL2)
    {
        glGenVertexArrays(1, &s_vao);
        glBindVertexArray(s_vao);
        glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_ibo);

        constexpr GLsizei kStride = (GLsizei)sizeof(ccV3F_C4B_T2F);
        glEnableVertexAttribArray(kCCVertexAttrib_Position);
        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, vertices));

        glEnableVertexAttribArray(kCCVertexAttrib_Color);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_UNSIGNED_BYTE, GL_TRUE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, colors));

        glEnableVertexAttribArray(kCCVertexAttrib_TexCoords);
        glVertexAttribPointer(kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, texCoords));

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    s_initialized = true;
}

void ccWebBatchDrawQuad(GLuint textureId,
                        GLenum blendSrc,
                        GLenum blendDst,
                        CCGLProgram* program,
                        const ccV3F_C4B_T2F_Quad& localQuad)
{
    if (!s_initialized)
    {
        ccWebBatchInit();
    }

    if (s_quadCount > 0 &&
        (textureId != s_curTex ||
         blendSrc != s_curBlendSrc ||
         blendDst != s_curBlendDst ||
         program != s_curProgram ||
         s_quadCount >= kMaxBatchQuads))
    {
        ccWebBatchFlush();
    }

    if (s_quadCount == 0)
    {
        s_curTex = textureId;
        s_curBlendSrc = blendSrc;
        s_curBlendDst = blendDst;
        s_curProgram = program;
    }

    kmMat4 mv;
    kmGLGetMatrix(KM_GL_MODELVIEW, &mv);

    ccV3F_C4B_T2F_Quad& dst = s_quads[s_quadCount++];
    dst = localQuad;
    transformVertex(mv.mat, localQuad.tl.vertices, dst.tl.vertices);
    transformVertex(mv.mat, localQuad.bl.vertices, dst.bl.vertices);
    transformVertex(mv.mat, localQuad.tr.vertices, dst.tr.vertices);
    transformVertex(mv.mat, localQuad.br.vertices, dst.br.vertices);
}

void ccWebBatchFlush()
{
    if (s_quadCount <= 0 || !s_curProgram)
    {
        s_quadCount = 0;
        return;
    }

    const int count = s_quadCount;
    CCGLProgram* prog = s_curProgram;
    const GLuint tex = s_curTex;
    const GLenum srcBlend = s_curBlendSrc;
    const GLenum dstBlend = s_curBlendDst;

    s_quadCount = 0;

    prog->use();

    kmMat4 matP;
    kmGLGetMatrix(KM_GL_PROJECTION, &matP);
    const GLint mvpLoc = prog->getUniformLocation(kCCUniformMVPMatrix);
    if (mvpLoc >= 0)
    {
        prog->setUniformLocationWithMatrix4fv(mvpLoc, matP.mat, 1);
    }
    const GLint pLoc = prog->getUniformLocation(kCCUniformPMatrix);
    if (pLoc >= 0)
    {
        prog->setUniformLocationWithMatrix4fv(pLoc, matP.mat, 1);
    }
    const GLint mvLoc = prog->getUniformLocation(kCCUniformMVMatrix);
    if (mvLoc >= 0)
    {
        static float s_identity[16] = {
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1
        };
        prog->setUniformLocationWithMatrix4fv(mvLoc, s_identity, 1);
    }

    ccGLBlendFunc(srcBlend, dstBlend);
    ccGLBindTexture2D(tex);

    if (s_vao)
    {
        glBindVertexArray(s_vao);
        glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(count * sizeof(ccV3F_C4B_T2F_Quad)), s_quads);
        glDrawElements(GL_TRIANGLES, (GLsizei)(count * 6), GL_UNSIGNED_SHORT, 0);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    else
    {
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_PosColorTex);
        glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(count * sizeof(ccV3F_C4B_T2F_Quad)), s_quads);

        constexpr GLsizei kStride = (GLsizei)sizeof(ccV3F_C4B_T2F);
        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, vertices));
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_UNSIGNED_BYTE, GL_TRUE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, colors));
        glVertexAttribPointer(kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, kStride,
                              (const GLvoid*)offsetof(ccV3F_C4B_T2F, texCoords));

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_ibo);
        glDrawElements(GL_TRIANGLES, (GLsizei)(count * 6), GL_UNSIGNED_SHORT, 0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    CC_INCREMENT_GL_DRAWS(1);
    s_frameFlushes += 1;
    s_frameQuads += (unsigned int)count;
}

void ccWebBatchResetFrameStats(unsigned int* outFlushes, unsigned int* outQuads)
{
    if (outFlushes) *outFlushes = s_frameFlushes;
    if (outQuads) *outQuads = s_frameQuads;
    s_frameFlushes = 0;
    s_frameQuads = 0;
}

} // namespace cocos2d

#endif // __EMSCRIPTEN__
