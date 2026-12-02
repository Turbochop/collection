/* freeglut_internal.h - What freeglut 2.8.1's freeglut_geometry.c needs of freeglut's internals,
 * for the solid shapes of ports/glexcess/glut.c: no initialisation check, fgError ends the
 * program. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define FREEGLUT_EXIT_IF_NOT_INITIALISED(name)
#define fgError(...) (fprintf(stderr, "glut: " __VA_ARGS__), fputc('\n', stderr), exit(1))
