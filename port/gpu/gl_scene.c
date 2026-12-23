/* C20H25N3O: the GL renderer's scene (gpu_gl.h, "the scene"): a picture of
 * the host's own size and resolution, put together from primitives that
 * needn't be the ones the game's GPU was fed.  Its textures are VRAM's;
 * VRAM, the target and the display never see it.
 *
 * It is drawn by gpu_gl.c's own batches, into an image of its own with its
 * own scale: the target stands for all of VRAM, so it is dear at the
 * window's resolution, and needn't have it when this is what is shown.
 */
#include "gpu_gl_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct GlScene {
    int w, h, scale, msaa;        /* native size, resolution, samples asked for */
    GLuint tex, fbo;              /* the image, RGB10_A2 */
    GLuint copy_tex, copy_fbo;    /* pass 2's copy */
    GLuint ms_rb, ms_fbo;
    int ms_dirty;
    GlBatch b;
    int batch_ok;
    GLuint prog_disp, prog_fill;
    GLint u_size, u_true, u_c;
    int open;                     /* between psxgl_scene_begin() and _end() */
    int drawn;                    /* there is a picture */
    int keep_scale;
    uint32_t keep_z;
};

/* the image to the display (out): out's top row is the image's first */
static const char *FS_SDISP =
    "uniform highp sampler2D u_img;\n"
    "uniform ivec2 u_size;\n"
    "uniform int u_true;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() {\n"
    "    vec4 h = texelFetch(u_img, ivec2(int(gl_FragCoord.x), u_size.y - 1 - int(gl_FragCoord.y)), 0);\n"
    "    uvec3 c5 = uvec3(h.rgb * 1023.0 + 0.5) >> 5;\n"
    "    uvec3 k = min((uvec3(h.rgb * 1023.0 + 0.5) * 33u + 64u) >> 7, 255u);\n"
    "    o_col = vec4(vec3(u_true != 0 ? k : (c5 << 3) | (c5 >> 2)) / 255.0, 1.0);\n"
    "}\n";

static const char *FS_SFILL =
    "uniform vec4 u_c;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() { o_col = u_c; }\n";

static void images_free(GlScene *s) {
    psxgl__delete_fbo(&s->fbo);
    psxgl__free_target(&s->tex, &s->fbo);
    psxgl__free_target(&s->copy_tex, &s->copy_fbo);
    if (s->ms_fbo)
        psxgl__delete_fbo(&s->ms_fbo);
    if (s->ms_rb)
        glDeleteRenderbuffers(1, &s->ms_rb);
    s->ms_fbo = s->ms_rb = 0;
    s->drawn = 0;
}

void psxgl__scene_free(PsxGl *gl) {
    GlScene *s = gl->scene;
    if (!s)
        return;
    images_free(s);
    if (s->batch_ok)
        psxgl__batch_free(&s->b);
    glDeleteProgram(s->prog_disp);
    glDeleteProgram(s->prog_fill);
    free(s);
    gl->scene = NULL;
}

static GlScene *scene(PsxGl *gl) {
    if (gl->scene)
        return gl->scene;
    GlScene *s = calloc(1, sizeof *s);
    if (!s)
        return NULL;
    gl->scene = s;
    s->batch_ok = psxgl__batch_init(&s->b);
    s->prog_disp = psxgl__link(gl, psxgl__vs_quad, FS_SDISP);
    s->prog_fill = psxgl__link(gl, psxgl__vs_quad, FS_SFILL);
    if (!s->batch_ok || !s->prog_disp || !s->prog_fill) {
        fprintf(stderr, "gpu_gl: no scene\n");
        psxgl__scene_free(gl);
        return NULL;
    }
    glUseProgram(s->prog_disp);
    glUniform1i(glGetUniformLocation(s->prog_disp, "u_img"), 1);
    s->u_size = glGetUniformLocation(s->prog_disp, "u_size");
    s->u_true = glGetUniformLocation(s->prog_disp, "u_true");
    s->u_c = glGetUniformLocation(s->prog_fill, "u_c");
    return s;
}

static GLuint drawn_into(const GlScene *s) { return s->ms_fbo ? s->ms_fbo : s->fbo; }

int psxgl_scene_begin(PsxGl *gl, int w, int h, int scale, const uint8_t rgb[3]) {
    GlScene *s = scene(gl);
    GLint most = 0;
    if (!s)
        return 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
    while (scale > 1 && (w * scale > most || h * scale > most))
        scale--;
    psxgl_flush(gl);
    if (s->w != w || s->h != h || s->scale != scale || s->msaa != gl->msaa || !s->fbo) {
        images_free(s);
        s->w = w, s->h = h, s->scale = scale, s->msaa = gl->msaa;
        psxgl__make_target(&s->tex, &s->fbo, GL_RGB10_A2, w * scale, h * scale);
        psxgl__make_target(&s->copy_tex, &s->copy_fbo, GL_RGB10_A2, w * scale, h * scale);
        psxgl__make_ms(&s->ms_rb, &s->ms_fbo, scale > 1 ? gl->msaa : 0, w * scale, h * scale);
    }
    /* (gpu_gl.c's drawing goes by the renderer's scale) */
    s->keep_scale = gl->scale;
    gl->scale = scale;
    s->open = 1;
    s->keep_z = psxgl__own_z(gl, drawn_into(s));
    glBindFramebuffer(GL_FRAMEBUFFER, drawn_into(s));
    glViewport(0, 0, w * scale, h * scale);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(s->prog_fill);
    psxgl__set_vsize(s->prog_fill, (float)w, (float)h);
    glUniform4f(s->u_c, (float)(rgb[0] * 4) / 1023.0f, (float)(rgb[1] * 4) / 1023.0f, (float)(rgb[2] * 4) / 1023.0f, 0);
    static Quads q;
    psxgl__quad_add(&q, 0, 0, (float)w, (float)h);
    psxgl__quads_draw(gl, &q);
    s->ms_dirty = s->ms_fbo != 0;
    return 1;
}

int psxgl__scene_flush(PsxGl *gl) {
    GlScene *s = gl->scene;
    if (!s || !s->open)
        return 0;
    GlDest d = {drawn_into(s), s->ms_fbo ? 0 : s->tex, s->copy_fbo, s->copy_tex, s->w * s->scale, s->h * s->scale, 0, 0,
                s->ms_fbo ? &s->ms_dirty : NULL};
    psxgl__flush_batch(gl, &s->b, &d);
    return 1;
}

void psxgl_scene_prim(PsxGl *gl, const PsxPrim *p, int kind) {
    GlScene *s = gl->scene;
    if (!s || !s->open)
        return;
    if (kind == 0)
        psxgl__poly_split(gl, &s->b, p);
    else if (kind == 1)
        psxgl__line_into(gl, &s->b, p);
    else
        psxgl__rect_into(gl, &s->b, p);
}

void psxgl_scene_end(PsxGl *gl) {
    GlScene *s = gl->scene;
    if (!s || !s->open)
        return;
    psxgl__scene_flush(gl);
    s->open = 0;
    gl->scale = s->keep_scale;
    psxgl__own_z_end(gl, s->keep_z);
    s->drawn = 1;
}

static int scene_out(PsxGl *gl, int *wp, int *hp) {
    GlScene *s = gl->scene;
    if (!s || !s->drawn)
        return 0;
    int w = s->w * s->scale, h = s->h * s->scale;
    psxgl_flush(gl);
    if (s->ms_fbo && s->ms_dirty) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, s->ms_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s->fbo);
        glDisable(GL_SCISSOR_TEST);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        s->ms_dirty = 0;
    }
    psxgl__out_begin(gl, w, h);
    glDisable(GL_BLEND);
    glUseProgram(s->prog_disp);
    psxgl__set_vsize(s->prog_disp, (float)w, (float)h);
    glUniform2i(s->u_size, w, h);
    glUniform1i(s->u_true, s->scale > 1 && gl->enh.true_color);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    static Quads q;
    psxgl__quad_add(&q, 0, 0, (float)w, (float)h);
    psxgl__quads_draw(gl, &q);
    *wp = w, *hp = h;
    return 1;
}

/* (gpu_gl.c's render_display) */
int psxgl__scene_display(PsxGl *gl, int *wp, int *hp) { return scene_out(gl, wp, hp); }

void psxgl_scene_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h) {
    gl->show_scene = 1;
    psxgl_present(gl, fb, x, y, w, h);
    gl->show_scene = 0;
}

const uint32_t *psxgl_scene_rgba(PsxGl *gl, int *wp, int *hp) {
    gl->show_scene = 1;
    const uint32_t *px = psxgl_display_rgba(gl, wp, hp);
    gl->show_scene = 0;
    return px;
}
