#ifndef __CCGL_H__
#define __CCGL_H__

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#define glClearDepth                glClearDepthf
#define glDeleteVertexArrays        glDeleteVertexArraysOES
#define glGenVertexArrays           glGenVertexArraysOES
#define glBindVertexArray           glBindVertexArrayOES
#define glMapBuffer                 glMapBufferOES
#define glUnmapBuffer               glUnmapBufferOES

#define GL_DEPTH24_STENCIL8         GL_DEPTH24_STENCIL8_OES
#define GL_WRITE_ONLY               GL_WRITE_ONLY_OES

#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif

#endif /* __CCGL_H__ */
