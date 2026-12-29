/* 
 * Tux Racer 
 * Copyright (C) 1999-2001 Jasmin F. Patry
 * 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */

#include "tuxracer.h"
#include "fonts.h"
#include "gl_util.h"
#include "textures.h"
#include "fps.h"
#include "phys_sim.h"
#include "platform.h"
#include "multiplayer.h"
#include "ui_mgr.h"
#include "game_logic_util.h"
#include "course_load.h"
#include "fonts.h"
#include "loop.h"
#include "racing.h"
#include "paused.h"
#include "hud.h"
#include "hud_training.h"
#include "game_over.h"
#include "shaders.h"
#ifdef TARGET_OS_IPHONE
#include "sharedGeneralFunctions.h"
#endif

static int step = -1;
static Uint32 first_time_true = 0;
static bool_t is_condition_verified = False;
static bool_t training_abort = False;
static bool_t pause_for_long_tutorial_explanation = False;
static bool_t resume_from_tutorial_explanation = False;

#if defined(TR8020_SAILFISH)
static void print_instruction(const char *string, int line)
{
    char *bindings[] = { "instructions", "ragtime_hud_small", "ragtime_hud_compact" };
    font_t *font;
    int width = getparam_x_resolution(), height = getparam_y_resolution();
    int left = width / 30, limit = width * 3 / 4 - left;
    int w, asc, desc, spacing, y, i;
    float dark[] = {0.035f, 0.055f, 0.08f, 0.86f};
    float white[] = {1, 1, 1, 1};
    GLuint texture;
    GLint vert, tex;

    if (!get_font_binding(bindings[0], &font)) return;
    get_font_metrics(font, "Ag", &w, &asc, &desc);
    spacing = asc + desc + 5;
    y = height * 36 / 100 - (line - 1) * spacing;
    for (i = 0; i < 3; ++i) {
        if (!get_font_binding(bindings[i], &font)) continue;
        get_font_metrics(font, (char *)string, &w, &asc, &desc);
        if (w <= limit || i == 2) break;
    }
    if (i == 3) return;
    if (get_texture_binding("white1x1", &texture)) {
        float x0 = 2.0f * (left-6) / width - 1.0f;
        float x1 = 2.0f * (left+w+6) / width - 1.0f;
        float y0 = 2.0f * (y-desc-2) / height - 1.0f;
        float y1 = 2.0f * (y+asc+2) / height - 1.0f;
        GLfloat vertices[] = {x0,y0,0, x0,y1,0, x1,y1,0, x1,y0,0};
        GLfloat uv[] = {0,0,0,1,1,1,1,0};
        GLubyte indices[] = {0,1,2,2,3,0};
        vert = shader_get_attrib_location(SHADER_VERTEX_NAME);
        tex = shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME);
        if (vert >= 0 && tex >= 0) {
            shader_set_color(dark);
            glBindTexture(GL_TEXTURE_2D, texture);
            glVertexAttribPointer(vert,3,GL_FLOAT,GL_FALSE,0,vertices);
            glEnableVertexAttribArray(vert);
            glVertexAttribPointer(tex,2,GL_FLOAT,GL_FALSE,0,uv);
            glEnableVertexAttribArray(tex);
            glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_BYTE,indices);
            glDisableVertexAttribArray(vert);
            glDisableVertexAttribArray(tex);
            shader_set_color(white);
        }
    }
    bind_font_texture(font);
    draw_string(font, (char *)string, left, y);
}
#else
static void print_instruction(const char *string, int line)
{

    char *binding = "instructions";
    font_t *font;
    int w, asc, desc;
    const int width = getparam_x_resolution();
    const int height = getparam_y_resolution();
    const int y_base = winsys_scale(75);
    float transparent_bg[] = {1, 1, 1, 0.4};
    float white[] = {1, 1, 1, 1};
    GLuint texobj;

    if (!get_font_binding(binding, &font))
    {
        print_warning(IMPORTANT_WARNING,
                      "Couldn't get font for binding %s", binding);
        return;
    }

    get_font_metrics(font, (char *)string, &w, &asc, &desc);

    shader_set_color(transparent_bg);

    if (!get_texture_binding("white1x1", &texobj))
    {
        return;
    }
    glBindTexture(GL_TEXTURE_2D, texobj);

#define TO_RELATIVE(screen, val) (((val) / screen * 2.0) - 1.0)
    {
        GLfloat vertices[] = {
            -0.6, TO_RELATIVE(height, (y_base - (line - 2) * (asc + desc)) - winsys_scale(5.0)), 0,
            -0.6, TO_RELATIVE(height, (y_base - (line - 1) * (asc + desc)) - winsys_scale(5.0)), 0,
            0.6, TO_RELATIVE(height, (y_base - (line - 1) * (asc + desc)) - winsys_scale(5.0)), 0,
            0.6, TO_RELATIVE(height, (y_base - (line - 2) * (asc + desc)) - winsys_scale(5.0)), 0};

        GLfloat texcoords[] = {
            0, 0,
            0, 1,
            1, 1,
            1, 0};

        GLubyte indices[] = {0, 1, 2, 2, 3, 0};

        glVertexAttribPointer(shader_get_attrib_location(SHADER_VERTEX_NAME), 3, GL_FLOAT, GL_FALSE, 0, vertices);
        glEnableVertexAttribArray(shader_get_attrib_location(SHADER_VERTEX_NAME));

        glVertexAttribPointer(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME), 2, GL_FLOAT, GL_FALSE, 0, texcoords);
        glEnableVertexAttribArray(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME));

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, indices);

        glDisableVertexAttribArray(shader_get_attrib_location(SHADER_VERTEX_NAME));
        glDisableVertexAttribArray(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME));

        shader_set_color(white);
    }

    bind_font_texture(font);

    draw_string(font, (char *)string, width / 2 - w / 2, y_base - (line - 1) * (asc + desc));
}

#endif

static void drawRedCircle(GLint x, GLint y, GLint diameter)
{
    int x_org = x;
    int y_org = y;
    const int width = getparam_x_resolution();
    const int height = getparam_y_resolution();
    GLuint texobj;
    point2d_t tll, tur;
    point2d_t ll, ur;
    if (!get_texture_binding("red_circle", &texobj))
    {
        texobj = 0;
    }

    glBindTexture(GL_TEXTURE_2D, texobj);

    ll = make_point2d(x_org, y_org);
    ur = make_point2d(x_org + diameter, y_org + diameter);
    tll = make_point2d(0, 0);
    tur = make_point2d(1, 1);

    {
        GLfloat texcoords[] = {
            tll.x, tll.y,
            tll.x, tur.y,
            tur.x, tur.y,
            tur.x, tll.y};

#define TO_RELATIVE(screen, val) (((val) / screen * 2.0) - 1.0)
        GLfloat vertices[] = {
            TO_RELATIVE(width, ll.x), TO_RELATIVE(height, ll.y), 0,
            TO_RELATIVE(width, ll.x), TO_RELATIVE(height, ur.y), 0,
            TO_RELATIVE(width, ur.x), TO_RELATIVE(height, ur.y), 0,
            TO_RELATIVE(width, ur.x), TO_RELATIVE(height, ll.y), 0};

        GLubyte indices[] = {0, 1, 2, 2, 3, 0};

        glEnable(GL_TEXTURE_2D);

        glVertexAttribPointer(shader_get_attrib_location(SHADER_VERTEX_NAME), 3, GL_FLOAT, GL_FALSE, 0, vertices);
        glEnableVertexAttribArray(shader_get_attrib_location(SHADER_VERTEX_NAME));

        glVertexAttribPointer(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME), 2, GL_FLOAT, GL_FALSE, 0, texcoords);
        glEnableVertexAttribArray(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME));

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, indices);

        glDisableVertexAttribArray(shader_get_attrib_location(SHADER_VERTEX_NAME));
        glDisableVertexAttribArray(shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME));
    }
}

/* verifie qu'une condition a bien été vérifiée pendant au moins "sec" secondes */
static bool_t check_condition_for_time(bool_t condition, unsigned int ms)
{
    if (condition)
    {
        if (first_time_true == UINT_MAX)
        {
            first_time_true = SDL_GetTicks();
        }
        else
        {
            if (SDL_GetTicks() - first_time_true > ms)
            {
                return True;
            }
        }
    }
    else
    {
        first_time_true = UINT_MAX;
    }
    return False;
}

static void training_pause_for_tutorial_explanation(void)
{
    if (!pause_for_long_tutorial_explanation)
    {
        pause_for_long_tutorial_explanation = True;
        resume_from_tutorial_explanation = False;
        force_pause_for_ticks(1000);
        set_game_mode(PAUSED);
    }
}

static bool_t training_is_resumed(void)
{
    if (resume_from_tutorial_explanation)
    {
        resume_from_tutorial_explanation = False;
        pause_for_long_tutorial_explanation = False;
        return True;
    }
    return False;
}

bool_t game_abort_is_for_tutorial(void)
{
    return training_abort;
}

bool_t pause_is_for_long_tutorial_explanation(void)
{
    return pause_for_long_tutorial_explanation;
}

void training_resume_from_tutorial_explanation(void)
{
    resume_from_tutorial_explanation = True;
}

static void draw_instructions(player_data_t *plyr)
{
    switch (step)
    {
    case 0:
        print_instruction(Localize("Get ready to race!", ""), 1);
        print_instruction(Localize("Use the keypad to steer Tux.", ""), 2);
        //N'est affiché que endant l'intro
        if (g_game.time > 0)
            step++;
        break;
    case 1:
        print_instruction(Localize("Try to make tux turn right.", ""), 1);
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Press Right or 6.", ""), 2);
#else
        if (!winsys_is_controller_active())
        {
            print_instruction(Localize("(Turn your device to the right)", ""), 2);
        }
        else
        {
            print_instruction(Localize("(Use the left analog stick)", ""), 2);
        }
#endif
        if (plyr->control.turn_fact > 0.5)
            step++;
        break;
    case 2:
        print_instruction(Localize("Now make tux turn left.", ""), 1);
        if (plyr->control.turn_fact < -0.4)
            step++;
        break;
    case 3:
        print_instruction(Localize("Tux can paddle to go faster.", ""), 1);
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Hold Up or 2 to paddle.", ""), 2);
#else
        if (!winsys_is_controller_active())
        {
            const GLint radius = winsys_scale(55);
            print_instruction(Localize("(Tap the bottom right corner of the screen)", ""), 2);
            drawRedCircle(getparam_x_resolution() - radius * 2, 0, radius * 2);
        }
        else
        {
            print_instruction(Localize("(Push the analog stick forward)", ""), 2);
        }
#endif
        if (check_condition_for_time(plyr->control.is_accelerating, 1000))
            step++;
        break;
    case 4:
        print_instruction(Localize("Braking lets tux turn harder at high speed.", ""), 1);
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Hold Down or 8 to brake.", ""), 2);
#else
        if (!winsys_is_controller_active())
        {
            const GLint radius = winsys_scale(55);
            print_instruction(Localize("Tap the bottom right corner to brake.", ""), 2);
            drawRedCircle(0, 0, radius * 2);
        }
        else
        {
            print_instruction(Localize("Pull the analog stick back to brake.", ""), 2);
        }
#endif
        if (check_condition_for_time(plyr->control.is_braking, 1000))
        {
            step++;
            check_condition_for_time(False, 0);
        }
        break;
    case 5:
        print_instruction(Localize("Now let's learn how to pause.", ""), 1);
        if (check_condition_for_time(True, 2000))
            step++;
        break;
    case 6:
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Press Back to pause.", ""), 1);
#else
        if (!winsys_is_controller_active())
        {
            print_instruction(Localize("Tap the center of the screen", ""), 1);
        }
        else
        {
            print_instruction(Localize("Press the \x04 button", ""), 1);
        }
#endif
        if (g_game.race_paused == True)
            step++;
        break;
    case 7:
        print_instruction(Localize("Cool! Now come back to game.", ""), 0);

        if (g_game.race_paused == False)
            step = -1;
        break;
    case -1:
        training_pause_for_tutorial_explanation();
        print_instruction(Localize("Great work! Find the missing pages!", ""), 0);

        set_game_mode(GAME_OVER);
        break;
        /* Fin du premier Tutorial */

        /* Début du second Tutorial */
    case 10:
        print_instruction(Localize("Welcome to the Jump tutorial where", ""), 1);
        print_instruction(Localize("you'll will learn to jump, fly and", ""), 2);
        print_instruction(Localize("do tricks!", ""), 3);
        //N'est affiché que endant l'intro
        if (g_game.time > 0)
            step = 11;
        break;
    case 11:
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Hold Centre or 5", ""), 1);
        print_instruction(Localize("to charge your jump.", ""), 2);
#else
        if (!winsys_is_controller_active())
        {
            const GLint radius = winsys_scale(55);
            print_instruction(Localize("Push the red area to accumulate enough", ""), 1);
            print_instruction(Localize("energy to jump.", ""), 2);
            drawRedCircle(0, getparam_y_resolution() - radius * 2, radius * 2);
        }
        else
        {
            print_instruction(Localize("Hold down \x01 to accumulate enough energy", ""), 1);
            print_instruction(Localize("to jump.", ""), 2);
        }
#endif
        check_condition_for_time(False, 0);
        if (plyr->control.jump_charging)
            step++;
        break;
    case 12:
        print_instruction(Localize("You can see the energy gauge filling...", ""), 1);
        if (check_condition_for_time(True, 1000))
        {
            check_condition_for_time(False, 0);
            step++;
        }
        break;
    case 13:
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Release Centre or 5 to jump!", ""), 1);
#else
        if (winsys_is_controller_active())
        {
            print_instruction(Localize("Release \x01 to jump!", ""), 1);
        }
        else
        {
            print_instruction(Localize("Release to jump!", ""), 1);
        }
#endif
        if (plyr->control.jumping)
            step++;
        break;
    case 14:
        print_instruction(Localize("Ok, now try to do a longer jump. See", ""), 1);
        print_instruction(Localize("if you can spend a whole second in the", ""), 2);
        print_instruction(Localize("air. Use the terrain to your advantage.", ""), 3);
        if (check_condition_for_time(True, 5000))
        {
            check_condition_for_time(False, 0);
            step++;
        }
        break;
    case 15:
        print_instruction(Localize("Try to do a longer jump (>1sec) off a bump.", ""), -3);
        if (check_condition_for_time(plyr->control.is_flying, 1000))
        {
            check_condition_for_time(False, 0);
            step++;
        }
        break;
    case 16:
        print_instruction(Localize("Great!", ""), 1);
        if (check_condition_for_time(True, 2000))
            step++;
        break;
    case 17:
        training_pause_for_tutorial_explanation();
        print_instruction(Localize("There are two main things you can do while", ""), 0);
        print_instruction(Localize("you're in the air. First, you can try and", ""), 1);
        print_instruction(Localize("do a cool trick. Second, you can accelerate", ""), 2);
        print_instruction(Localize("to fly longer and go faster.", ""), 3);
        if (training_is_resumed())
        {
            step++;
        }
        else
        {
            break;
        }
    case 18:
        training_pause_for_tutorial_explanation();
        print_instruction(Localize("To do a trick, find a bump while you're going", ""), 1);
        print_instruction(Localize("fast and jump off of it. While you're in the air,", ""), 2);
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Hold 7 and steer in the air.", ""), 3);
#else
        if (!winsys_is_controller_active())
        {
            const GLint radius = winsys_scale(55);
            print_instruction(Localize("tap the upper right corner of the screen.", ""), 3);
            drawRedCircle(getparam_x_resolution() - radius * 2, getparam_y_resolution() - radius * 2, radius * 2);
        }
        else
        {
            print_instruction(Localize("press the " OUYA_Y_BUTTON "button.", ""), 3);
        }
#endif
        plyr->tricks = 0;
        if (training_is_resumed())
            step++;
        break;
    case 19:
        print_instruction(Localize("Try to jump and do a trick.", ""), 1);
        check_condition_for_time(False, 0);
        if (plyr->tricks > 0)
            step++;
        break;
    case 20:
        print_instruction(Localize("Great!", ""), 1);
        if (check_condition_for_time(True, 2000))
            step++;
        break;
    case 21:
        training_pause_for_tutorial_explanation();
        print_instruction(Localize("Now, to finish, try to do a long jump", ""), 1);
        print_instruction(Localize("while flapping your wings to go faster.", ""), 2);
        if (training_is_resumed())
        {
            step++;
            check_condition_for_time(False, 0);
            /* This code resets the player to somewhere else on the map. Why was this put here???
				if ((plyr->pos.z)<(-200)) {
                    point_t p = make_point(48.0,-105.8,-200.0);
                    racing_init_for_tutorial(p);
                }
				*/
        }
        break;
    case 22:
        print_instruction(Localize("Try to do a long flying jump (>1sec).", ""), -3);
#if defined(TR8020_SAILFISH)
        print_instruction(Localize("Hold Up or 2 to flap.", ""), -2);
#else
        if (winsys_is_controller_active())
        {
            print_instruction(Localize("Make sure you're pushing the analog stick.", ""), -2);
        }
        else
        {
            print_instruction(Localize("Make sure you're tapping the lower right.", ""), -2);
        }
#endif
        if (check_condition_for_time((bool_t)(plyr->control.is_flying && plyr->control.is_accelerating), 1000))
            step = -2;
        break;
    case -2:
        print_instruction(Localize("Congratulations, you finished this tutorial.", ""), -1);
        print_instruction(Localize("You can apply these skills to different", ""), 0);
        print_instruction(Localize("courses. Sometimes you should focus on speed", ""), 1);
        print_instruction(Localize("and collecting pages. Sometimes you must", ""), 2);
        print_instruction(Localize("do tricks to get a good score.", ""), 3);
        set_game_mode(GAME_OVER);
        break;
        /* Fin du second Tutorial */
        break;
        /*    abandon     */
    case -100:
        print_instruction(Localize("You didn't finish this tutorial.", ""), 1);
        print_instruction(Localize("You should try again!", ""), 2);
        break;

    default:
        break;
    }
}

void draw_hud_training(player_data_t *plyr)
{
    if (!g_game.practicing)
    {
        vector_t vel;
        scalar_t speed;

        vel = plyr->vel;
        speed = normalize_vector(&vel);

        ui_setup_display();
        draw_instructions(plyr);
    }
    //draw_gauge( speed * M_PER_SEC_TO_KM_PER_H, plyr->control.jump_amt );
}

void init_starting_tutorial_step(int i)
{
    is_condition_verified = False;
    training_abort = False;
    pause_for_long_tutorial_explanation = False;
    step = i;
    game_over_set_next_mode(GAME_TYPE_SELECT);
}
