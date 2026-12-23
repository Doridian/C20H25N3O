/* C20H25N3O: the GL renderer's insides (gpu_gl.c), shared with the wide
 * picture (gl_wide.c).  Not an interface: only port/gpu's GL files include
 * it. */
#ifndef PORT_GPU_GL_INT_H
#define PORT_GPU_GL_INT_H

#include "gl_api.h"

#include "gpu_gl.h"

#define VW PSXGPU_VRAM_W
#define VH PSXGPU_VRAM_H
#define BLK 16                    /* the dirty blocks, native pixels */
#define BW (VW / BLK)             /* 64: a row of blocks is one uint64_t */
#define BH (VH / BLK)
#define MAX_VERTS 49152           /* a batch, in vertices (triangles x 3) */
#define MAX_SEMI 4096             /* semi-transparent primitives' shapes a batch checks against */
#define GRID_CELL 32              /* their grid's cells, native pixels */
#define GRID_W (VW / GRID_CELL)
#define GRID_H (VH / GRID_CELL)

/* one vertex of a triangle; everything but the position is the triangle's */
typedef struct {
    float x, y;                   /* native position (the offset added) */
    float z;                      /* the primitive's place in the drawing order (the depth test) */
    float cx, cy;                 /* the plane's origin: the core vertex */
    uint8_t c0[4];                /* the plane at the core: u, v, r, g */
    uint8_t c1[4];                /* b, flags, the precise path's flags, 0 */
    int32_t dx[4];                /* d/dx of u, v, r, g: 12 fraction bits */
    int32_t dy[4];
    int32_t db[2];                /* db/dx, db/dy */
    uint16_t tex[4];              /* tpage_x | depth << 12, tpage_y, clut_x, clut_y */
    uint8_t tw[4];                /* texture window: mask x, y, offset x, y (units of 8) */
    float pu[3], pv[3], pw[3];    /* perspective (EF_PERSP): u w, v w and w at the core, d/dx, d/dy */
    uint8_t uvb[4];               /* the triangle's u min, u max, v min, v max (EF_PERSP, EF_FILTER, EF_MOVED) */
} GlVtx;

/* GlVtx.c1[2]: the precise path's flags (gl_precise.c) */
enum {
    EF_PERSP = 1 << 0,            /* texture coordinates from pu, pv / pw */
    EF_MOVED = 1 << 2,            /* the plane in floating point at scale 1 too, within the triangle's range */
    EF_FILTER = 1 << 1,           /* bilinear, after the CLUT */
};

typedef struct {
    int x0, y0, x1, y1;           /* inclusive */
} Box;

/* a semi-transparent primitive's shape in a batch: its box, and when it is
   a triangle its corners (what the overlap test checks against) */
typedef struct {
    Box b;
    float x[3], y[3];
    int tri;
    unsigned seen;                /* the test that saw it last */
} GlSemi;

/* a batch of triangles for one image (FutureTankSR's port/gpu/README.md, "The GL
   renderer": a batch ends at a change of drawing area or mask check, a
   primitive overlapping an earlier semi-transparent one, or when full) */
typedef struct GlBatch {
    GlVtx *v;
    int nv;
    int abr, mask_check, semi;    /* its semi-transparency mode, mask check, any semi prims */
    Box clip;
    GlSemi *semis;                /* MAX_SEMI */
    int nsemi;
    Box su;                       /* their boxes' union (pass 2's copy) */
    /* the semi-transparent shapes by grid cell: lists of nodes (cell_gen
       not gen: empty) */
    int32_t cell[GRID_W * GRID_H];
    unsigned cell_gen[GRID_W * GRID_H];
    unsigned gen, seen;
    int32_t *node_next, *node_semi;
    int nnode, cap_node;
    int open;
    int hi;                       /* the target's batch (its blocks get dirty) */
} GlBatch;

/* what a batch is drawn into */
typedef struct GlDest {
    GLuint fbo;                   /* drawn into: the multisampled one, or the image's */
    GLuint tex;                   /* the image, when fbo is its (0: multisampled) */
    GLuint copy_fbo, copy_tex;    /* pass 2's copy of it, the image's size */
    int pw, ph;                   /* its size in pixels */
    int dox, doy;                 /* where native (0, 0) of the dithering's pattern is */
    int *ms_dirty;                /* set when drawn into a multisampled one */
} GlDest;

typedef struct GlWide GlWide;
typedef struct GlScene GlScene;

struct PsxGl {
    int es;                       /* an ES 3.0 context (GLSL ES 3.00) */
    int tex_barrier;              /* glTextureBarrier (GL 4.5, ARB_ or NV_texture_barrier): pass 2 reads the image */
    int scale, max_scale, msaa, dither_opt;
    int llvmpipe;                 /* Mesa's software rasterizer */
    int hw, hh;                   /* hi's size */

    GLuint vram_tex, vram_fbo;
    GLuint hi_tex, hi_fbo;        /* the target (resolved, with msaa) */
    GLuint ms_rb, ms_fbo;         /* msaa: what is drawn into */
    int ms_dirty;                 /* drawn into ms since the last resolve */
    GLuint tmp_tex, tmp_fbo;      /* VRAM-to-VRAM copies' buffer at native size, R16UI */
    GLuint thi_tex, thi_fbo;      /* and at hi's, RGB10_A2 */
    GLuint out_tex, out_fbo;      /* the display, RGBA8 */
    int out_w, out_h;

    GLuint prog_draw, prog_down, prog_up, prog_disp, prog_copy, prog_fillu, prog_fillf;
    GLint u_draw_mask_check, u_draw_scale, u_draw_vscale, u_draw_corner, u_draw_size, u_draw_pass, u_draw_abr, u_draw_dither,
        u_draw_dorg;
    GLint u_down_scale, u_up_scale, u_up_size;
    GLint u_disp_scale, u_disp_org, u_disp_mode, u_disp_size, u_disp_xpad;
    GLint u_copy_off;
    GLuint vao, vbo, qvao, qvbo;

    GlBatch hb;                   /* the target's batch */
    uint32_t zcount;              /* primitives so far, for GlVtx.z (the depth buffers cleared when it wraps) */
    float zcur;

    uint64_t dirty[BH];           /* blocks of hi newer than vram */
    unsigned dirty_gen;           /* changes when a block gets dirty */

    PsxDisplay disp;
    uint32_t *rgba;
    size_t rgba_cap;
    uint16_t *rowbuf;
    size_t rowbuf_cap;
    PsxGlStats st;

    GlScene *scene;               /* gl_scene.c's, NULL until it is first drawn */
    int show_scene;               /* the display is asked for with it in its place */
    GlWide *wide;                 /* the wide picture (gl_wide.c), NULL when off */
    int wide_own;                 /* the list being drawn has a wide view of its own, drawn already: not mirrored */
    int narrow;                   /* the display is asked for without the wide picture */
    int between;                  /* ... is psxgl_between()'s picture */
    int tape;                     /* psxgl_tape's */
    double aspect;                /* psxgl_set_aspect's (0: off) */
    PsxGlEnhance enh;             /* psxgl_set_enhance's */
    GLint u_draw_true, u_disp_true;
};

/* quads for the copy programs (native or hi positions) */
typedef struct {
    float v[6 * 2 * 64];
    int n;
} Quads;

/* gpu_gl.c's, for gl_wide.c */
GLuint psxgl__link(PsxGl *gl, const char *vs, const char *fs);
extern const char *psxgl__vs_quad;
void psxgl__make_target(GLuint *tex, GLuint *fbo, GLenum fmt, int w, int h);
void psxgl__free_target(GLuint *tex, GLuint *fbo);
/* a multisampled renderbuffer and its framebuffer of w x h, n samples; 0 if it can't be had */
int psxgl__make_ms(GLuint *rb, GLuint *fbo, int n, int w, int h);
void psxgl__quad_add(Quads *q, float x0, float y0, float x1, float y1);
void psxgl__quads_draw(PsxGl *gl, Quads *q);
void psxgl__set_vsize(GLuint prog, float w, float h);
void psxgl__flush_batch(PsxGl *gl, GlBatch *b, const GlDest *d);
/* a batch's arrays (0: no memory), and freed */
uint32_t psxgl__own_z(PsxGl *gl, GLuint fbo);
void psxgl__own_z_end(PsxGl *gl, uint32_t was);
int psxgl__batch_init(GlBatch *b);
void psxgl__batch_free(GlBatch *b);
/* a framebuffer primitives are drawn into deleted (its depth buffer with it) */
void psxgl__delete_fbo(GLuint *fbo);
void psxgl__resolve(PsxGl *gl);
/* a primitive's triangles into a batch, as for the target (the texture
   already brought down) */
void psxgl__poly_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
void psxgl__line_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
void psxgl__rect_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
/* the display into out (sized *wp x *hp) as gpu_gl.c draws it, at x pad
   pixels in (out's size w + 2 pad); 0 when the display is empty */
int psxgl__display_into(PsxGl *gl, int pad, int *wp, int *hp);
/* out (RGBA8, filtered) made w x h, bound and cleared to black */
void psxgl__out_begin(PsxGl *gl, int w, int h);

/* gl_precise.c's, for gpu_gl.c: the precise hint a polygon is drawn with
   (NULL: none, scale 1, or every option off) */
const PsxGlPrecise *psxgl__precise(const PsxGl *gl, const PsxPrim *p);
/* a textured triangle's perspective planes and flags into t (its core at
   t->cx, t->cy), from its polygon's hint pr: x, y its vertices' positions,
   u, v their texture coordinates, w their 1 / depth */
void psxgl__precise_tri(const PsxGl *gl, GlVtx *t, const PsxGlPrecise *pr, const float x[3], const float y[3],
                        const float u[3], const float v[3], const float w[3], int textured);
/* the true colour's uniform (u_true) for the programs that have it */
int psxgl__true_color(const PsxGl *gl);

/* a polygon as a renderer gets it: one that lies over itself as two */
void psxgl__poly_split(PsxGl *gl, GlBatch *b, const PsxPrim *p);

/* gl_scene.c's, for gpu_gl.c */
void psxgl__scene_free(PsxGl *gl);
int psxgl__scene_flush(PsxGl *gl); /* 0: no scene is being drawn */
int psxgl__scene_display(PsxGl *gl, int *wp, int *hp);

/* gl_wide.c's, for gpu_gl.c */
void psxgl__wide_free(PsxGl *gl);
void psxgl__wide_prim(PsxGl *gl, const PsxPrim *p, int kind); /* kind: 0 polygon, 1 line, 2 rectangle */
void psxgl__wide_flush(PsxGl *gl);
void psxgl__wide_fill(PsxGl *gl, int x, int y, int w, int h, uint16_t color);
void psxgl__wide_mirror(PsxGl *gl, int x, int y, int w, int h, int upload); /* hi's rectangle into the screens */
void psxgl__wide_rescale(PsxGl *gl);
void psxgl__wide_flip(PsxGl *gl); /* the display moved to another place in VRAM */
/* the display, wide: 1 if done (out as render_display leaves it) */
int psxgl__wide_display(PsxGl *gl, int *wp, int *hp);
int psxgl__wide_display_size(const PsxGl *gl, int *w, int *h);
int psxgl__between_display(PsxGl *gl, int *wp, int *hp);
#endif /* PORT_GPU_GL_INT_H */
