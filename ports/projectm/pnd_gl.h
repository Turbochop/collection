/* pnd_gl.h - what projectM 2.2.1's renderer takes from GLEW (its render targets: glewInit, then
 * glewIsSupported("GL_EXT_framebuffer_object") and the extension's functions), without GLEW: the
 * functions as the GL library exports them (the Pinedra driver's libGL.so.1 has
 * GL_EXT_framebuffer_object), the extension looked up in GL_EXTENSIONS. Force-included into every
 * file of the library (build.sh). */
#ifndef PND_GL_H
#define PND_GL_H
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <string.h>

static inline unsigned glewInit(void) { return 0; }

static inline unsigned char glewIsSupported(const char *ext)
{
    const char *x = (const char *)glGetString(GL_EXTENSIONS);
    return x && strstr(x, ext) != NULL;
}
#endif
