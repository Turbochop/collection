/* glut.c - The GLUT functions GLExcess calls, on SDL2 (the ports' runtime: the "pinedra" video
 * driver, its OpenGL context, the core's keyboard and gamepad) instead of freeglut on X11.
 *
 * One window, the size the program asks for; game mode is never possible (GLExcess then asks
 * for glutFullScreen, which keeps the window: on the MiSTer the window is the whole picture).
 * glutMainLoop runs as freeglut's: the events (keys as characters to the keyboard function,
 * Escape 27), the timers that are due, the display function when a redisplay was posted, the
 * idle function. The gamepad stands in for the keys: A is the space bar (GLExcess's next scene),
 * Back and Start are Escape. Swaps wait for the vertical sync (one swap a refresh; GLExcess moves
 * one step a frame), unless the driver's PND_VSYNC says otherwise. exit() closes the context
 * (atexit), so the driver leaves a black picture. */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#include "GL/glut.h"

#define MAX_TIMERS 16

static SDL_Window *win;
static int win_w = 300, win_h = 300;
static int redisplay;
static void (*display_fn)(void);
static void (*idle_fn)(void);
static void (*keyboard_fn)(unsigned char, int, int);
static struct {
    Uint32 due;
    void (*fn)(int);
    int value;
} timers[MAX_TIMERS];
static int n_timers;

static void quit(void)
{
    SDL_Quit();
}

void glutInit(int *argc, char **argv)
{
    (void)argc, (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "glut: SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }
    atexit(quit);
}

void glutInitDisplayMode(unsigned int mode)
{
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, (mode & GLUT_DOUBLE) ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, (mode & GLUT_DEPTH) ? 24 : 0);
}

void glutInitWindowPosition(int x, int y)
{
    (void)x, (void)y;
}

void glutInitWindowSize(int width, int height)
{
    win_w = width, win_h = height;
}

int glutCreateWindow(const char *title)
{
    win = SDL_CreateWindow(title, 0, 0, win_w, win_h, SDL_WINDOW_OPENGL);
    if (!win || !SDL_GL_CreateContext(win)) {
        fprintf(stderr, "glut: a %dx%d window: %s\n", win_w, win_h, SDL_GetError());
        exit(1);
    }
    SDL_GL_SetSwapInterval(1);
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i))
            SDL_GameControllerOpen(i);
    return 1;
}

void glutFullScreen(void) {}
void glutGameModeString(const char *string) { (void)string; }
int glutGameModeGet(GLenum query) { (void)query; return 0; }
int glutEnterGameMode(void) { return 0; }
void glutDisplayFunc(void (*func)(void)) { display_fn = func; }
void glutIdleFunc(void (*func)(void)) { idle_fn = func; }
void glutKeyboardFunc(void (*func)(unsigned char, int, int)) { keyboard_fn = func; }
void glutPostRedisplay(void) { redisplay = 1; }
void glutSwapBuffers(void) { SDL_GL_SwapWindow(win); }

int glutGet(GLenum query)
{
    return query == GLUT_ELAPSED_TIME ? (int)SDL_GetTicks() : 0;
}

void glutTimerFunc(unsigned int msecs, void (*func)(int), int value)
{
    if (n_timers == MAX_TIMERS)
        return;
    timers[n_timers].due = SDL_GetTicks() + msecs;
    timers[n_timers].fn = func;
    timers[n_timers].value = value;
    n_timers++;
}

static void key(unsigned char c)
{
    if (keyboard_fn)
        keyboard_fn(c, 0, 0);
}

static void events(void)
{
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:
            exit(0);
        case SDL_KEYDOWN:
            /* the keys as their characters: letters, digits, space, Escape */
            if (ev.key.keysym.sym > 0 && ev.key.keysym.sym < 128)
                key((unsigned char)ev.key.keysym.sym);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            if (ev.cbutton.button == SDL_CONTROLLER_BUTTON_A)
                key(' ');
            else if (ev.cbutton.button == SDL_CONTROLLER_BUTTON_BACK || ev.cbutton.button == SDL_CONTROLLER_BUTTON_START)
                key(27);
            break;
        case SDL_CONTROLLERDEVICEADDED:
            SDL_GameControllerOpen(ev.cdevice.which);
            break;
        }
    }
}

static void run_timers(void)
{
    Uint32 now = SDL_GetTicks();
    for (int i = 0; i < n_timers;) {
        if ((Sint32)(now - timers[i].due) >= 0) {
            void (*fn)(int) = timers[i].fn;
            int value = timers[i].value;
            timers[i] = timers[--n_timers];
            fn(value);
        } else {
            i++;
        }
    }
}

void glutMainLoop(void)
{
    for (;;) {
        events();
        run_timers();
        if (redisplay && display_fn) {
            redisplay = 0;
            display_fn();
        }
        if (idle_fn)
            idle_fn();
        else if (!redisplay)
            SDL_Delay(1);
    }
}
