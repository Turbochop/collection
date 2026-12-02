/* GL/glut.h - The GLUT functions GLExcess calls, as ports/glexcess/glut.c provides them on SDL2
 * (the ports' runtime) instead of freeglut on X11. The solid shapes come from freeglut 2.8.1's
 * freeglut_geometry.c, compiled by build.sh against this header. */
#ifndef PND_GLUT_H
#define PND_GLUT_H

#include <GL/gl.h>
#include <GL/glu.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FGAPIENTRY

#define GLUT_RGB 0
#define GLUT_RGBA 0
#define GLUT_SINGLE 0
#define GLUT_DOUBLE 2
#define GLUT_DEPTH 16
#define GLUT_GAME_MODE_ACTIVE 0
#define GLUT_GAME_MODE_POSSIBLE 1
#define GLUT_ELAPSED_TIME 700

void glutInit(int *argc, char **argv);
void glutInitDisplayMode(unsigned int mode);
void glutInitWindowPosition(int x, int y);
void glutInitWindowSize(int width, int height);
int glutCreateWindow(const char *title);
void glutFullScreen(void);
void glutGameModeString(const char *string);
int glutGameModeGet(GLenum query);
int glutEnterGameMode(void);
void glutDisplayFunc(void (*func)(void));
void glutIdleFunc(void (*func)(void));
void glutKeyboardFunc(void (*func)(unsigned char key, int x, int y));
void glutTimerFunc(unsigned int msecs, void (*func)(int value), int value);
void glutPostRedisplay(void);
void glutSwapBuffers(void);
int glutGet(GLenum query);
void glutMainLoop(void);

void glutSolidCube(GLdouble size);
void glutSolidSphere(GLdouble radius, GLint slices, GLint stacks);
void glutSolidCone(GLdouble base, GLdouble height, GLint slices, GLint stacks);
void glutSolidTorus(GLdouble innerRadius, GLdouble outerRadius, GLint sides, GLint rings);
void glutSolidDodecahedron(void);

#ifdef __cplusplus
}
#endif

#endif
