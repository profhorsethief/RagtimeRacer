/* Ragtime Racer: native Callback information screens.
 * Included only by game_type_select.c on Sailfish.
 * Uses the existing HUD shader and bitmap-font renderer.
 */
#ifndef RAGTIME_PRESENTATION_H
#define RAGTIME_PRESENTATION_H

#include "fonts.h"
#include "textures.h"
#include <string.h>
#include <stdio.h>

enum ragtime_page_id {
    RAGTIME_MENU = 0, RAGTIME_STORY, RAGTIME_TUX, RAGTIME_SCOTT, RAGTIME_SCOTT_LEGACY
};
static enum ragtime_page_id ragtime_page = RAGTIME_MENU;
static enum ragtime_page_id ragtime_cached_page = RAGTIME_MENU;
static int ragtime_subpage = 0;
static int ragtime_npages = 0;

static void ragtime_set_page(enum ragtime_page_id page, int last)
{
    ragtime_page = page;
    ragtime_cached_page = RAGTIME_MENU;
    ragtime_subpage = last ? -1 : 0;
    ragtime_npages = 0;
}

static const char *ragtime_story[] = {
    "A mighty winter wind has scattered the pages of Scott Joplin's precious songbook across the snowy mountains surrounding Whistler, British Columbia.",
    "Join Tux on his downhill adventure to recover the missing music. Collect as many pages as you can along the way!"
};
static const char *ragtime_tux_bio[] = {
    "Created by Larry Ewing in 1996, Tux became the beloved penguin mascot of Linux and a symbol of the free and open-source software community, which includes the original Tux Racer and this adaptation for the Callback 8020.",
    "In Ragtime Racer, our adventurous penguin trades his appetite for fish for a love of music, racing through the Canadian mountains to recover a missing collection of ragtime compositions that have inexplicably been scattered across the ski slopes of Whistler, British Columbia."
};
static const char *ragtime_scott_bio[] = {
    "Known as the King of Ragtime, Scott Joplin was an African American pianist and composer whose celebrated works include Maple Leaf Rag (1899), The Entertainer (1902), and the opera Treemonisha (1911). His distinctive musical style helped shape American popular music and laid the foundations for the Jazz Age.",
    "Born in Texas, Joplin rose to prominence in Missouri, where he performed at the 1904 World's Fair in St. Louis and formed his own opera company. Unfortunately, his musical accomplishments did not translate into financial wealth. He died in 1917, at approximately 48 or 49 years of age, and was buried in an unmarked grave.",
    "More than half a century later, Joplin's music reentered the American zeitgeist. Marvin Hamlisch's adaptations earned an Academy Award in 1974 and a Grammy in 1975, and Joplin himself was posthumously awarded a special Pulitzer Prize in 1976."
};

/* Existing HUD coordinates run from the bottom-left of the screen. */
static void ragtime_quad(char *binding, float x, float y,
                         float w, float h, const float color[4])
{
    GLuint texture;
    float sw = getparam_x_resolution(), sh = getparam_y_resolution();
    GLfloat vertices[] = {
        2*x/sw-1, 2*y/sh-1, 0,
        2*x/sw-1, 2*(y+h)/sh-1, 0,
        2*(x+w)/sw-1, 2*(y+h)/sh-1, 0,
        2*(x+w)/sw-1, 2*y/sh-1, 0
    };
    GLfloat uv[] = {0,0, 0,1, 1,1, 1,0};
    GLubyte indices[] = {0,1,2, 2,3,0};
    float tint[] = {color[0],color[1],color[2],color[3]};
    GLint vert, tex;
    if (!get_texture_binding(binding, &texture)) return;
    vert = shader_get_attrib_location(SHADER_VERTEX_NAME);
    tex = shader_get_attrib_location(SHADER_TEXTURE_COORD_NAME);
    if (vert < 0 || tex < 0) return;
    shader_set_texture(0);
    shader_set_color(tint);
    glBindTexture(GL_TEXTURE_2D, texture);
    glVertexAttribPointer(vert, 3, GL_FLOAT, GL_FALSE, 0, vertices);
    glEnableVertexAttribArray(vert);
    glVertexAttribPointer(tex, 2, GL_FLOAT, GL_FALSE, 0, uv);
    glEnableVertexAttribArray(tex);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, indices);
    glDisableVertexAttribArray(vert);
    glDisableVertexAttribArray(tex);
}

static void ragtime_text(char *binding, const char *text, int x, int y,
                         int centered)
{
    font_t *font;
    int w, asc, desc;
    if (!get_font_binding(binding, &font)) return;
    get_font_metrics(font, (char *)text, &w, &asc, &desc);
    if (centered) x -= w / 2;
    bind_font_texture(font);
    draw_string(font, (char *)text, x, y);
}

#define RAGTIME_MAX_LINES 512
#define RAGTIME_LINE_SIZE 192

/* Cached layout for the current page, measured using the live font. */
static char ragtime_lines[RAGTIME_MAX_LINES][RAGTIME_LINE_SIZE];
static int ragtime_starts[RAGTIME_MAX_LINES];
static int ragtime_ends[RAGTIME_MAX_LINES];
static int ragtime_layout_width = -1, ragtime_layout_height = -1;
static int ragtime_ascent, ragtime_line_height;
static char *ragtime_body_binding;

/* Greedy measured wrapping: break at spaces when possible. If a single
   word is too broad, break it at a glyph boundary rather than drop text.
   All current prose is ASCII. */
static int ragtime_wrap(font_t *font, const char *const *paragraphs, int count,
                        int max_width)
{
    int i, n = 0;
    for (i = 0; i < count; ++i) {
        const char *p = paragraphs[i];
        while (*p) {
            char trial[RAGTIME_LINE_SIZE];
            size_t fit = 0, space = 0, j, remaining, chosen;
            int w, asc, desc;
            while (*p == ' ') ++p;
            if (!*p) break;
            remaining = strlen(p);
            for (j = 1; j <= remaining && j < sizeof trial; ++j) {
                memcpy(trial, p, j);
                trial[j] = 0;
                get_font_metrics(font, trial, &w, &asc, &desc);
                if (w > max_width || w < 0) break;
                fit = j;
                if (p[j-1] == ' ') space = j-1;
            }
            if (!fit || n >= RAGTIME_MAX_LINES) return -1;
            chosen = (fit < remaining && p[fit] != ' ' && space)
                     ? space : fit;
            memcpy(ragtime_lines[n], p, chosen);
            ragtime_lines[n][chosen] = 0;
            ++n;
            p += chosen;
            while (*p == ' ') ++p;
        }
        if (i + 1 < count) {
            if (n >= RAGTIME_MAX_LINES) return -1;
            ragtime_lines[n++][0] = 0;
        }
    }
    return n;
}

static void ragtime_prepare_layout(const char *const *text, int count,
                                   int max_width, int available)
{
    char *bindings[] = {"ragtime_body_small", "ragtime_body_compact",
                         "credits_text_small"};
    int option;
    ragtime_npages = 0;
    ragtime_body_binding = NULL;
    for (option = 0; option < 3; ++option) {
        font_t *font;
        int w, asc, desc, n, capacity, i;
        if (!get_font_binding(bindings[option], &font)) continue;
        get_font_metrics(font, "Ag", &w, &asc, &desc);
        ragtime_line_height = asc + desc + 3;
        if (ragtime_line_height <= 0) continue;
        capacity = available / ragtime_line_height;
        if (capacity < 1 || (capacity < 4 && option < 2)) continue;
        n = ragtime_wrap(font, text, count, max_width);
        if (n <= 0) continue;
        ragtime_ascent = asc;
        ragtime_body_binding = bindings[option];
        /* A paragraph break consumes space, but never creates an empty page. */
        i = 0;
        while (i < n) {
            int end;
            while (i < n && !ragtime_lines[i][0]) ++i;
            if (i == n) break;
            end = i + capacity;
            if (end > n) end = n;
            ragtime_starts[ragtime_npages] = i;
            ragtime_ends[ragtime_npages] = end;
            ++ragtime_npages;
            i = end;
        }
        fprintf(stderr,
                "Ragtime layout: section=%d width=%d height=%d font=%s "
                "line=%d lines=%d pages=%d\n",
                (int)ragtime_page, max_width, available, bindings[option],
                ragtime_line_height, n, ragtime_npages);
        break;
    }
    ragtime_cached_page = ragtime_page;
    ragtime_layout_width = max_width;
    ragtime_layout_height = available;
}

/* Render only the current subset instead of rejecting an entire passage. */
static void ragtime_paragraphs(const char *const *text, int count,
                              int left, int top, int bottom, int max_width)
{
    int i, y, available = top - bottom;
    if (ragtime_cached_page != ragtime_page ||
        ragtime_layout_width != max_width ||
        ragtime_layout_height != available) {
        ragtime_prepare_layout(text, count, max_width, available);
    }
    if (!ragtime_body_binding || ragtime_npages < 1) {
        ragtime_text("ragtime_body_compact",
                     "Unable to load text font.", left, top-20, 0);
        return;
    }
    if (ragtime_subpage < 0 || ragtime_subpage >= ragtime_npages)
        ragtime_subpage = ragtime_npages - 1;
    y = top - ragtime_ascent;
    for (i = ragtime_starts[ragtime_subpage]; i < ragtime_ends[ragtime_subpage]; ++i) {
        if (ragtime_lines[i][0])
            ragtime_text(ragtime_body_binding, ragtime_lines[i], left, y, 0);
        y -= ragtime_line_height;
    }
}

static void ragtime_page_footer(int width)
{
    const char *action;
    char footer[96];
    if (ragtime_npages < 1) {
        ragtime_text("ragtime_body_compact", "Back: Menu", width/2, 25, 1);
        return;
    }
    if (ragtime_subpage + 1 < ragtime_npages)
        action = "Next";
    else if (ragtime_page == RAGTIME_STORY)
        action = "Begin";
    else if (ragtime_page == RAGTIME_TUX)
        action = "Scott";
    else if (ragtime_page == RAGTIME_SCOTT)
        action = "Legacy";
    else
        action = "Menu";
    snprintf(footer, sizeof footer, "5: %s   %d/%d", action,
             ragtime_subpage + 1, ragtime_npages);
    ragtime_text("ragtime_body_compact", footer, width/2, 25, 1);
}

static void ragtime_draw_page(void)
{
    int w = getparam_x_resolution(), h = getparam_y_resolution();
    int margin = w / 20;
    int portrait_h = h * 20 / 100;
    int portrait_y = h * 66 / 100;
    int body_top = portrait_y - 14;
    const float bg[] = {0.065f,0.095f,0.14f,1};
    const float panel[] = {0.095f,0.14f,0.20f,1};
    const float gold[] = {0.79f,0.63f,0.32f,1};
    float white[] = {1,1,1,1};

    ragtime_quad("white1x1", 0, 0, w, h, bg);
    ragtime_quad("white1x1", margin/2, 52, w-margin, h-108, panel);
    ragtime_quad("white1x1", margin, h-94, w-2*margin, 2, gold);
    ragtime_quad("white1x1", margin, 54, w-2*margin, 2, gold);

    if (ragtime_page == RAGTIME_STORY) {
        ragtime_text("ragtime_title", "Ragtime Racer", w/2, h-38, 1);
        ragtime_text("ragtime_heading", "The Missing Songbook", w/2, h-72, 1);
        ragtime_quad("ragtime_tux_portrait", (w-portrait_h)/2, portrait_y,
                     portrait_h, portrait_h, white);
        ragtime_paragraphs(ragtime_story, 2, margin, body_top, 67, w-2*margin);

    } else if (ragtime_page == RAGTIME_TUX) {
        ragtime_text("ragtime_title", "Meet Tux and Scott", w/2, h-38, 1);
        ragtime_text("ragtime_heading", "Tux", w/2, h-72, 1);
        ragtime_quad("ragtime_tux_portrait", (w-portrait_h)/2, portrait_y,
                     portrait_h, portrait_h, white);
        ragtime_paragraphs(ragtime_tux_bio, 2, margin, body_top, 67, w-2*margin);

    } else {
        int photo_w = portrait_h * 200 / 260;
        ragtime_text("ragtime_title", "Meet Tux and Scott", w/2, h-38, 1);
        ragtime_text("ragtime_heading", ragtime_page == RAGTIME_SCOTT_LEGACY ?
                     "Scott Joplin - His Legacy" : "Scott Joplin (c. 1868-1917)", w/2, h-72, 1);
        ragtime_quad("ragtime_scott_portrait", (w-photo_w)/2, portrait_y,
                     photo_w, portrait_h, white);
        if (ragtime_page == RAGTIME_SCOTT) {
            ragtime_paragraphs(ragtime_scott_bio, 2, margin, body_top, 67, w-2*margin);

        } else {
            ragtime_paragraphs(ragtime_scott_bio + 2, 1, margin, body_top, 67, w-2*margin);

        }
    }
    ragtime_page_footer(w);
    shader_set_color(white);
}
#endif
