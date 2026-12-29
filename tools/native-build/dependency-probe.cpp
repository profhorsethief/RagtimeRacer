#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>

#include <GLES2/gl2.h>
#include <glm/glm.hpp>

extern "C" {
#include <tcl.h>
}

static int failures = 0;

static void check(const char *name, bool passed)
{
    std::printf("%s: %s\n", name,
                passed ? "PASS" : "FAIL");

    if (!passed)
        ++failures;
}

static int native_double(
    ClientData,
    Tcl_Interp *interp,
    int argc,
    const char *argv[])
{
    int value;

    if (argc != 2)
        return TCL_ERROR;

    if (Tcl_GetInt(interp, argv[1], &value) != TCL_OK)
        return TCL_ERROR;

    Tcl_SetObjResult(
        interp,
        Tcl_NewIntObj(value * 2)
    );

    return TCL_OK;
}

static bool evaluate(
    Tcl_Interp *interp,
    const char *script,
    const char *expected)
{
    int result = Tcl_Eval(interp, script);

    const char *actual = Tcl_GetStringResult(interp);

    std::printf("Tcl result: %s\n", actual);

    return result == TCL_OK &&
           std::strcmp(actual, expected) == 0;
}

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    if (argc != 5) {
        std::fprintf(
            stderr,
            "Usage: %s TCL_LIBRARY SCRIPT PNG MUSIC\n",
            argv[0]
        );

        return 2;
    }

    std::puts("=== NATIVE DEPENDENCY PROBE ===");

    std::puts("\n=== TCL INTERPRETER ===");

    setenv("TCL_LIBRARY", argv[1], 1);

    Tcl_FindExecutable(argv[0]);

    Tcl_Interp *interp = Tcl_CreateInterp();

    check("Interpreter creation", interp != nullptr);

    if (interp) {
        int result = Tcl_Init(interp);

        if (result != TCL_OK)
            std::printf("Tcl_Init error: %s\n",
                        Tcl_GetStringResult(interp));

        check("Standard library initialization",
              result == TCL_OK);

        check("Tcl version",
              evaluate(interp,
                       "info patchlevel",
                       "8.5.19"));

        check("Arithmetic",
              evaluate(interp,
                       "expr {6 * 7}",
                       "42"));

        check("Regular expressions",
              evaluate(interp,
                       "regexp {^[a-z]+[0-9]+$} tux8020",
                       "1"));

        Tcl_CreateCommand(
            interp,
            "native_double",
            native_double,
            nullptr,
            nullptr
        );

        check("Native C callback",
              evaluate(interp,
                       "native_double 21",
                       "42"));

        result = Tcl_EvalFile(interp, argv[2]);

        std::printf("External script result: %s\n",
                    Tcl_GetStringResult(interp));

        check("External Tcl script",
              result == TCL_OK &&
              std::strcmp(
                  Tcl_GetStringResult(interp),
                  "42"
              ) == 0);

        Tcl_DeleteInterp(interp);
    }

    Tcl_Finalize();

    std::puts("\n=== GLM MATHEMATICS ===");

    glm::mat4 identity(1.0f);
    glm::vec4 input(1.0f, 2.0f, 3.0f, 1.0f);
    glm::vec4 output = identity * input;

    check("GLM matrix-vector multiplication",
          std::fabs(output.x - 1.0f) < 0.001f &&
          std::fabs(output.y - 2.0f) < 0.001f &&
          std::fabs(output.z - 3.0f) < 0.001f &&
          std::fabs(output.w - 1.0f) < 0.001f);

    std::puts("\n=== SDL2 RUNTIME ===");

    SDL_version version;
    SDL_GetVersion(&version);

    std::printf("SDL2 runtime: %u.%u.%u\n",
                version.major,
                version.minor,
                version.patch);

    const SDL_version *image_version =
        IMG_Linked_Version();

    const SDL_version *mixer_version =
        Mix_Linked_Version();

    std::printf("SDL2_image runtime: %u.%u.%u\n",
                image_version->major,
                image_version->minor,
                image_version->patch);

    std::printf("SDL2_mixer runtime: %u.%u.%u\n",
                mixer_version->major,
                mixer_version->minor,
                mixer_version->patch);

    int sdl_result = SDL_Init(SDL_INIT_VIDEO);

    check("SDL2 video initialization",
          sdl_result == 0);

    if (sdl_result != 0)
        std::printf("SDL error: %s\n", SDL_GetError());

    std::puts("\n=== ORIGINAL GAME TEXTURE ===");

    int image_flags = IMG_Init(IMG_INIT_PNG);

    check("PNG decoder initialization",
          (image_flags & IMG_INIT_PNG) != 0);

    SDL_Surface *surface = IMG_Load(argv[3]);

    check("Original PNG texture loading",
          surface != nullptr);

    if (surface) {
        std::printf("Texture dimensions: %d x %d\n",
                    surface->w, surface->h);

        SDL_FreeSurface(surface);
    } else {
        std::printf("Image error: %s\n",
                    IMG_GetError());
    }

    IMG_Quit();

    std::puts("\n=== ORIGINAL TRACKER MUSIC ===");

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        int mixer_flags = Mix_Init(MIX_INIT_MOD);

        std::printf("MOD decoder flag: %s\n",
                    (mixer_flags & MIX_INIT_MOD)
                    ? "AVAILABLE" : "UNAVAILABLE");

        if (Mix_OpenAudio(
                44100,
                MIX_DEFAULT_FORMAT,
                2,
                1024) == 0) {

            Mix_Music *music = Mix_LoadMUS(argv[4]);

            if (music) {
                std::puts("Tracker music decoding: PASS");
                Mix_FreeMusic(music);
            } else {
                std::printf(
                    "Tracker music decoding: DEFERRED (%s)\n",
                    Mix_GetError()
                );
            }

            Mix_CloseAudio();
        } else {
            std::printf(
                "Audio initialization: DEFERRED (%s)\n",
                Mix_GetError()
            );
        }

        Mix_Quit();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    } else {
        std::printf(
            "SDL audio: DEFERRED (%s)\n",
            SDL_GetError()
        );
    }

    std::puts("\n=== OPENGL ES ===");

    if (sdl_result == 0) {
        SDL_GL_SetAttribute(
            SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_ES
        );

        SDL_GL_SetAttribute(
            SDL_GL_CONTEXT_MAJOR_VERSION, 2
        );

        SDL_GL_SetAttribute(
            SDL_GL_CONTEXT_MINOR_VERSION, 0
        );

        SDL_Window *window = SDL_CreateWindow(
            "Tux Racer Dependency Probe",
            SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,
            480,
            640,
            SDL_WINDOW_OPENGL |
            SDL_WINDOW_FULLSCREEN_DESKTOP
        );

        check("OpenGL ES window creation",
              window != nullptr);

        if (window) {
            SDL_GLContext context =
                SDL_GL_CreateContext(window);

            check("OpenGL ES context creation",
                  context != nullptr);

            if (context) {
                const GLubyte *renderer =
                    glGetString(GL_RENDERER);

                const GLubyte *glversion =
                    glGetString(GL_VERSION);

                std::printf("Renderer: %s\n",
                            renderer
                            ? reinterpret_cast<const char *>(renderer)
                            : "unknown");

                std::printf("OpenGL version: %s\n",
                            glversion
                            ? reinterpret_cast<const char *>(glversion)
                            : "unknown");

                int width, height;

                SDL_GL_GetDrawableSize(
                    window, &width, &height
                );

                std::printf("Drawable: %d x %d\n",
                            width, height);

                glViewport(0, 0, width, height);

                glClearColor(
                    0.10f, 0.35f, 0.70f, 1.0f
                );

                glClear(GL_COLOR_BUFFER_BIT);

                SDL_GL_SwapWindow(window);

                check("OpenGL ES rendering",
                      glGetError() == GL_NO_ERROR);

                SDL_Delay(1500);

                SDL_GL_DeleteContext(context);
            } else {
                std::printf("Context error: %s\n",
                            SDL_GetError());
            }

            SDL_DestroyWindow(window);
        } else {
            std::printf("Window error: %s\n",
                        SDL_GetError());
        }
    }

    SDL_Quit();

    std::puts("\n=== FINAL PROBE RESULT ===");

    std::printf("Essential failures: %d\n", failures);

    std::puts(failures == 0
              ? "DEPENDENCY PROBE: PASS"
              : "DEPENDENCY PROBE: FAIL");

    return failures == 0 ? 0 : 1;
}
