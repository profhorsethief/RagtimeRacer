#include "tuxracer.h"
#include "shaders.h"
#include "winsys.h"
#include "multiplayer.h"
#include "gl_util.h"
#include "course_load.h"
#include "SDL.h"

#define MAX_SHADER_SIZE 10000

static GLuint generic_program;
static GLuint hud_program;
static GLuint terrain_program_high;
static GLuint terrain_program_low;
static GLuint tree_program;
static GLuint tux_program;

static GLuint active_program;

static bool_t programs_initialized = False;

int load_shader(GLenum type, char *filename)
{
    GLuint shader;
    size_t chars_read;
    Sint64 file_size;
    GLint source_length;
    SDL_RWops *file;
    GLint compiled;
    GLchar shader_source[MAX_SHADER_SIZE];
    const GLchar *source_ptr = shader_source;

    shader = glCreateShader(type);

    file = SDL_RWFromFile(filename, "rb");

    if (file == NULL)
    {
        fprintf(stderr, "Cannot open shader %s: %s\n",
                filename, SDL_GetError());
        winsys_exit(1);
        return 0;
    }

    file_size = SDL_RWsize(file);

    if (file_size <= 0 || file_size >= MAX_SHADER_SIZE)
    {
        fprintf(stderr, "Invalid shader size: %s\n", filename);
        SDL_RWclose(file);
        winsys_exit(1);
        return 0;
    }

    chars_read = SDL_RWread(file, shader_source, 1,
                           (size_t)file_size);

    SDL_RWclose(file);

    if (chars_read != (size_t)file_size)
    {
        fprintf(stderr, "Incomplete shader read: %s\n", filename);
        winsys_exit(1);
        return 0;
    }

    shader_source[chars_read] = '\0';
    source_length = (GLint)chars_read;

    glShaderSource(shader, 1, &source_ptr, &source_length);

    glCompileShader(shader);

    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE)
    {
        GLchar log[4096];
        GLsizei log_length = 0;

        log[0] = '\0';

        glGetShaderInfoLog(shader, sizeof(log),
                           &log_length, log);

        fprintf(stderr, "Shader compilation failed: %s\n%s\n",
                filename, log);

        winsys_exit(1);
        return 0;
    }

    return shader;
}

void init_shader_program(GLuint *program, char *vertfile, char *fragfile)
{
    GLint linked;

    *program = glCreateProgram();

    glAttachShader(*program, load_shader(GL_VERTEX_SHADER, vertfile));
    glAttachShader(*program, load_shader(GL_FRAGMENT_SHADER, fragfile));

    glLinkProgram(*program);

    glGetProgramiv(*program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE)
    {
        GLchar log[4096];
        GLsizei log_length = 0;

        log[0] = '\0';

        glGetProgramInfoLog(*program, sizeof(log),
                            &log_length, log);

        fprintf(stderr,
                "Shader linking failed: %s + %s\n%s\n",
                vertfile, fragfile, log);

        winsys_exit(1);
    }
}

void init_programs()
{
    if (programs_initialized)
    {
        return;
    }

    init_shader_program(&generic_program, "shaders/generic.vert", "shaders/generic.frag");
    init_shader_program(&hud_program, "shaders/hud.vert", "shaders/hud.frag");
    init_shader_program(&terrain_program_high, "shaders/terrain.vert", "shaders/terrain.frag");
    init_shader_program(&terrain_program_low, "shaders/terrainlow.vert", "shaders/terrainlow.frag");
    init_shader_program(&tree_program, "shaders/trees.vert", "shaders/trees.frag");
    init_shader_program(&tux_program, "shaders/tux.vert", "shaders/tux.frag");

    programs_initialized = True;
}

static void set_tux_pos()
{
    GLfloat tux_pos[3];
    player_data_t *plyr = get_player_data(local_player());
    tux_pos[0] = plyr->pos.x;
    tux_pos[1] = plyr->pos.y;
    tux_pos[2] = plyr->pos.z;
    glUniform3fv(glGetUniformLocation(active_program, "tux_pos"), 1, tux_pos);
}

static bool_t use_program(GLuint program)
{
    if (programs_initialized && active_program != program)
    {
        glUseProgram(program);
        active_program = program;
        set_MVP();
        set_light_uniforms();
        glUniform1f(shader_get_uniform_location(SHADER_CLIP_NAME), getparam_forward_clip_distance() / 3);
        return True;
    }
    return False;
}

void use_terrain_program()
{
    GLuint terrain_program = terrain_program_low;
    if (getparam_terrain_envmap())
    {
        terrain_program = terrain_program_high;
    }
    if (use_program(terrain_program))
    {
        set_light_uniforms();
        set_tux_pos();
    }
}

void use_generic_program()
{
    if (use_program(generic_program))
    {
        glUniform1f(glGetUniformLocation(active_program, "course_angle"), get_course_angle() / 180 * 3.14159);
        set_light_uniforms();
    }
}

void use_hud_program()
{
    use_program(hud_program);
}

void use_tree_program()
{
    if (use_program(tree_program))
    {
        set_light_uniforms();
        set_tux_pos();
    }
}

void use_tux_program()
{
    use_program(tux_program);
}

GLuint shader_get_attrib_location(char *name)
{
    return glGetAttribLocation(active_program, name);
}

GLuint shader_get_uniform_location(char *name)
{
    return glGetUniformLocation(active_program, name);
}

void shader_set_texture(GLuint texture)
{
    glUniform1i(glGetUniformLocation(active_program, "texture"), texture);
}

void shader_set_color(GLfloat *argb)
{
    glUniform4fv(glGetUniformLocation(active_program, "uniform_color"), 1, argb);
}
