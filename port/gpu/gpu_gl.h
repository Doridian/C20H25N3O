/* C20H25N3O: the accelerated renderer, OpenGL 3.3 core or OpenGL ES 3.0
 * (WebGL 2), a PsxRenderer like the software one (gpu.h; FutureTankSR's
 * FutureTankSR's port/gpu/README.md, "The GL renderer", explains it at length).
 *
 * VRAM is two images on the graphics card: the native one (1024x512, 16 bits
 * a pixel, the texture every primitive samples its texels and CLUTs from)
 * and a colour target at the internal resolution (scale times native) that
 * stands for all of VRAM and that the primitives are drawn into.  The
 * target is always current; the native image is brought up to date from it
 * where it was drawn (16x16 blocks) before anything reads it: a texture or
 * a CLUT, a VRAM-to-CPU or VRAM-to-VRAM transfer.  Transfers to VRAM and
 * fills write both.  At scale 1 with dithering the drawing follows the
 * software renderer's rules (the same plane equations, in integers);
 * gl_replay (port/gpu/tools) measures what differs.
 *
 * The caller owns the GL context: everything here must be called with it
 * current.  Nothing here depends on SDL, the game or libgpu.
 */
#ifndef PORT_GPU_GL_H
#define PORT_GPU_GL_H

#include <stdint.h>

#include "gpu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxGl PsxGl;

typedef struct PsxGlOptions {
    int scale;   /* internal resolution, times native (1..8; clamped to what the GL can hold) */
    int msaa;    /* samples (0 or 1: none); only at scales above 1 is it worth it */
    int dither;  /* -1: the GPU's dithering at scale 1, none above; 0 never; 1 always */
} PsxGlOptions;

/* A polygon of the 3D world, with its precise vertices (from the GTE's
   precise path: port/host/precise.c), a hint in PsxPrim.hint's chain
   (gpu.h's PsxHint, magic PSXGL_PRECISE_MAGIC).  Above scale 1 and as
   psxgl_set_enhance() says: with subpixel, its coverage and planes come
   from the integer vertices moved by (dx, dy) (sub-pixel: each within a
   pixel); with perspective and w[] given, its texture coordinates are
   interpolated perspective-correctly; with a filter, its texels are
   filtered.  With moved (the pictures between the game's frames, below) the
   offsets are any, and count at any scale and whatever the options.  The
   hint is read when the primitive is drawn (it needn't outlive the
   renderer's polygon call). */
#define PSXGL_PRECISE_MAGIC 0x56585350u /* "PSXV" */
typedef struct PsxGlPrecise {
    PsxHint h;
    uint8_t moved;        /* moved vertices */
    uint8_t flat;         /* and nothing else: neither w nor the filter */
    float dx[4], dy[4];   /* added to the integer vertices (v[].x, v[].y) */
    float w[4];           /* each vertex's 1 / depth (any common scale, > 0), or w[0] 0: none */
    uint8_t has_uv;       /* the texture coordinates are these, not the vertices' bytes, */
    float u[4], v[4];
    uint8_t range[4];     /* within these texels: u's first and last, v's */
} PsxGlPrecise;

/* the PlayStation's artefacts optional (docs/PORT.md, "The precise GTE
   path"), all above scale 1 only: scale 1 stays the GPU's rules */
enum { PSXGL_FILTER_NEAREST = 0, PSXGL_FILTER_BILINEAR = 1 };
typedef struct PsxGlEnhance {
    int subpixel;     /* the precise hints' sub-pixel vertices */
    int perspective;  /* their perspective-correct texture coordinates */
    int filter;       /* PSXGL_FILTER_*: their texels (after the CLUT, in the texture window) */
    int true_color;   /* gouraud shading and texture modulation in full precision (not cut
                         to 5 bits a component), every primitive but rectangles */
} PsxGlEnhance;
void psxgl_set_enhance(PsxGl *gl, const PsxGlEnhance *e);

/* ---- the wide picture (widescreen: gl_wide.c; FutureTankSR's port/gpu/README.md, "The
   wide picture") ----

   The game draws its 4:3 frame into VRAM as ever (the target, and VRAM,
   stay exactly what they were).  Besides, each "screen" (a drawing area as
   wide and as high as the display, at the display's column: the two
   buffers the game flips) has a wide image, `off` native columns wider on
   each side, that every primitive drawn into the screen is drawn into too,
   moved by off.  In a draw call begun with world set (psxgl_wide_begin)
   the primitives drawn with the whole screen as their drawing area are
   clipped at the wide image's edges instead, so the game's own projection
   goes on into the sides; a rectangle of the 2D spanning the screen from
   edge to edge is widened to the wide edges; a primitive with a
   PsxGlWideHint moves by side * off (the HUD at the sides).  Fills,
   uploads and copies into a screen are mirrored into its wide image (a
   fill as wide as the screen fills its sides too; an upload touching the
   screen's edge blacks out the side beyond it, in its rows: full-screen
   pictures and movies are pillarboxed).  The display shows the wide image
   of the screen it shows when that screen's last draw call was a world
   one, else the 4:3 picture in the middle, black at the sides. */
#define PSXGL_WIDE_MAGIC 0x45444957u /* "WIDE" */
typedef struct PsxGlWideHint {
    PsxHint h;
    int side;  /* -1: moved off columns left, 1: right, 0: not moved */
} PsxGlWideHint;

/* the picture's shape (width over height, as shown: 4:3 is 1.333...); 0 or
   anything up to 4:3 turns the wide picture off (the default), unless
   always is set: the same with no columns more, for a list of its own */
void psxgl_set_aspect(PsxGl *gl, double aspect, int always);
int psxgl_has_wide(const PsxGl *gl);
double psxgl_aspect(const PsxGl *gl);
/* a draw call's start (world: the game's 3D view is in it;
   PSXGL_WORLD_NARROW: a list of its own which the wide image shows as it
   is, black at the sides) and end */
#define PSXGL_WORLD_NARROW 2
void psxgl_wide_begin(PsxGl *gl, int world);
void psxgl_wide_end(PsxGl *gl);
/* The renderer of a list that is only for the wide picture (the world as a
   wider view has it, which the game's 4:3 list doesn't): between
   psxgl_wide_begin(gl, 1) and psxgl_wide_end().  It has primitives only,
   the screen they are for being the drawing area's; the picture is black
   before the first. */
PsxRenderer psxgl_wide_renderer(PsxGl *gl);
/* 1: what is drawn from now on has been drawn so already, and isn't
   mirrored into the wide picture; 0: it is again */
void psxgl_wide_own(PsxGl *gl, int own);
/* the columns each side of a picture `w` native pixels wide at the aspect */
int psxgl_wide_off(const PsxGl *gl, int w);

/* ---- the pictures between the game's frames (--interpolate:
   port/host/interp.c) ----

   With the tape on, the renderer keeps the primitives and fills of the
   frame being drawn, from the one that covers the whole screen on, as the
   wide picture has them (psxgl_set_aspect() with always, at least).
   psxgl_between() draws them again into an image of its own, the corners
   moved as `move` says, and psxgl_between_present() and
   psxgl_between_rgba() show that one as the display would.  Neither VRAM,
   the target nor the screens change.

   A primitive is known to `move` by its PsxGlTag hint's id; those without
   one are drawn as they were. */
enum {
    PSXGL_TAPE_ON = 1,
    PSXGL_TAPE_IDLE = 2,  /* the screens' own images aren't drawn: they are there for the tape alone (the 4:3
                             picture) */
    PSXGL_TAPE_BASE = 4,  /* a frame that doesn't clear the screen is drawn again over what was there when not
                             moved either (else over the picture shown, as one that is) */
};
#define PSXGL_TAG_MAGIC 0x47415450u /* "PTAG" */
typedef struct PsxGlTag {
    PsxHint h;
    int id;               /* >= 0 */
    int first;            /* the hint's vertex 0 is this one of the primitive's (a quad's second triangle: 1) */
} PsxGlTag;
/* the primitive's vertices (nverts of them, from its first'th on): where
   each is to be drawn, from where it was (its integer place), and its
   1 / depth (0: as it was); 0: not moved */
typedef int (*PsxGlMove)(void *ctx, int id, int first, int nverts, const PsxGlPrecise *was, float dx[4], float dy[4],
                         float w[4]);
void psxgl_tape(PsxGl *gl, int flags);
/* whether the frame on the tape can be drawn again: it has primitives, it
   began with the whole screen, and nothing was uploaded into it since */
int psxgl_tape_whole(const PsxGl *gl);
int psxgl_between(PsxGl *gl, PsxGlMove move, void *ctx); /* 0: it can't */
void psxgl_between_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h);
const uint32_t *psxgl_between_rgba(PsxGl *gl, int *w, int *h);

/* ---- the scene (gl_scene.c; port/host/scene.c) ----

   A picture of w by h native pixels at a scale of its own, drawn from the
   primitives given to psxgl_scene_prim() (kind 0 a polygon, 1 a line, 2 a
   rectangle, with the image's coordinates and drawing area in it) over the
   colour rgb, between psxgl_scene_begin() (0: it can't be) and
   psxgl_scene_end(): nothing else may be drawn in between.  The textures
   are VRAM's as it was written: what was drawn into VRAM since psxgl_flush()
   and is a texture is not brought down for it.  It is shown in the display's
   place by psxgl_scene_present() and psxgl_scene_rgba(). */
int psxgl_scene_begin(PsxGl *gl, int w, int h, int scale, const uint8_t rgb[3]);
void psxgl_scene_prim(PsxGl *gl, const PsxPrim *p, int kind);
void psxgl_scene_end(PsxGl *gl);
void psxgl_scene_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h);
const uint32_t *psxgl_scene_rgba(PsxGl *gl, int *w, int *h);

typedef struct PsxGlStats {
    uint64_t prims, tris, draws, batches;
    uint64_t sync_blocks;        /* 16x16 blocks brought down from the target to the native image */
    uint64_t sync_events;        /* times a draw, read or copy needed that */
    uint64_t uploads, fills, reads, copies;
    uint64_t flush_overlap, flush_state, flush_texture, flush_vram, flush_full;
} PsxGlStats;

/* Creates the renderer in the current context (GL 3.3 core or ES 3.0:
   the GLSL is chosen from the context).  VRAM is zero.  NULL, with a message
   on stderr, if the context can't do it. */
PsxGl *psxgl_create(const PsxGlOptions *o);
void psxgl_destroy(PsxGl *gl);
PsxRenderer psxgl_renderer(PsxGl *gl);

/* the internal resolution: VRAM is kept, brought to the new size */
void psxgl_set_scale(PsxGl *gl, int scale);
int psxgl_scale(const PsxGl *gl);
int psxgl_max_scale(const PsxGl *gl);

/* draws what is queued */
void psxgl_flush(PsxGl *gl);

/* The displayed picture (the last `display` state) at the internal
   resolution: the display area times the scale (24-bit displays at
   native), *w by *h.  psxgl_present draws it into the framebuffer fb
   (0: the window's) at x, y, w, h (GL window coordinates), filtered, the
   right way up; the rest of fb is left alone.  psxgl_display_rgba reads it
   into memory: bytes R, G, B, 0xFF, rows top first; the buffer is the
   renderer's, valid until the next call.  0 when the display is empty. */
int psxgl_display_size(const PsxGl *gl, int *w, int *h);
void psxgl_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h);
const uint32_t *psxgl_display_rgba(PsxGl *gl, int *w, int *h);
/* the same without the wide picture: the 4:3 one */
const uint32_t *psxgl_display_rgba_narrow(PsxGl *gl, int *w, int *h);

const PsxGlStats *psxgl_stats(const PsxGl *gl);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_GL_H */
