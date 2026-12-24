/* C20H25N3O: the port's own pictures: what port/n2o/scene.c (the game's
   side) gives port/host/compose.c (the picture's). */
#ifndef PORT_N2O_SCENE_H
#define PORT_N2O_SCENE_H

#include <stdint.h>

/* a primitive of the tunnel or of something in it, for one picture */
typedef struct ScenePrim {
    uint16_t entry;      /* the ordering table's entry it is in */
    uint8_t n;           /* corners: 3 or 4, a line's 2 to 4; 0: words alone (a texture page) */
    uint8_t known;       /* x, y are its corners, else the words' */
    uint8_t uv;          /* u, v, range are its texture's */
    uint8_t range[4];
    uint8_t len;
    uint32_t page;       /* a word for the GPU before it (E1), or 0 */
    uint32_t words[13];
    float x[4], y[4];    /* from the pixel's corner, as the GTE's integers */
    float w[4];          /* 1 / depth; w[0] 0: not known */
    float u[4], v[4];
} ScenePrim;

/* a 2D primitive of the game's list, or an entry of one of its tables */
typedef struct SceneItem {
    int16_t entry;       /* >= 0: the table's entry from here on */
    uint8_t list;        /* 0 ot, 1 ot2 */
    uint8_t place;       /* PORT_PLACE_* */
    int8_t scene;        /* the view it was made in (then not to be drawn), or -1 */
    uint8_t after;       /* linked in after that list's view was drawn: comes before it */
    uint8_t len;
    uint32_t at;         /* the words, in SceneFrame.words */
} SceneItem;

typedef struct SceneView {
    int on;
    int list;            /* the table it is linked in */
} SceneView;

typedef struct SceneFrame {
    int split;           /* two views side by side, each half of the picture */
    int w, h;            /* 368 or 512, 240 or 256 */
    int bg;              /* the picture is cleared to rgb first */
    uint8_t rgb[3];
    uint32_t page;       /* E1 as the drawing environment sets it */
    int vblanks;         /* how long it is shown */
    SceneView view[2];
    const SceneItem *items;
    int nitems;
    const uint32_t *words;
} SceneFrame;

extern int scene_wanted;    /* frames are to be kept */
extern int scene_rows;      /* how many segments ahead are drawn: 24 is the game's */
extern int scene_near_textures; /* the walls' textures by what can be seen of them, not the game's distances */
extern int scene_ship_log;  /* where the ships are drawn, and where the game's lists have them, on stderr */

/* the frame shown now, and the one after it; NULL: there is none to show */
const SceneFrame *scene_frame(int next);
/* in the game's wait between the two: a picture can be made of them */
int scene_waiting(void);
/* the pairs of frames there have been */
extern unsigned scene_pairs;
/* something else has been shown or drawn: no picture of the frames kept */
void scene_foreign(void);

/* main itself is drawing its list, which the port's pictures are in place of */
int scene_mains(void);

/* what the mouse can click in the frame that is shown next, and where that
   goes in the picture (PORT_PLACE_*) */
typedef struct SceneArea {
    int x, y, w, h, place;
} SceneArea;
const SceneArea *scene_areas(int *n);

/* the game's state set aside, for the pictures of one wait, and given back */
void scene_begin(void);
void scene_end(void);
/* The tunnel of view v, t (0 to 1) of the way from the frame shown to the
   next; seen: its picture's edges in the game's own coordinates (left, top,
   right, bottom).  By entry, each one's in the order they are drawn. */
const ScenePrim *const *scene_tunnel(int v, double t, const float seen[4], int *n);
/* how far the lines of the picture reach below the game's (tall windows) */
void scene_bottom(int lines);

/* how many of the shown picture's pixels one of the game's is wide */
void scene_pixels(double n);

/* every byte of the game's that a frame leaves: for the test that nothing
   here changes it */
uint32_t scene_state_hash(void);

#endif /* PORT_N2O_SCENE_H */
