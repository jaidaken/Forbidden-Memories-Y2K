#ifndef MEMORIES_PC_MODELS_GLB_H
#define MEMORIES_PC_MODELS_GLB_H
/* A mod's own model or scene, from a glTF 2.0 binary file (.glb) as Blender exports one, for the GPU to draw
 * (pc/render/gpu_scene.h, notes/gpu-scenes.md).
 *
 * The files come from strangers. Glb_Read is the only thing that looks into one: it checks every number before it is used and
 * every limit before memory is asked for, and what it gives has no offset or index that leads out of it.
 *
 * Taken: triangle meshes with the nodes' places baked in, positions, normals, texture coordinates, vertex colours, and of a
 * material its base colour and texture, alpha mode, double-sidedness and "unlit". Refused by name: what the file says it cannot
 * be read without (extensionsRequired: Draco and the like), sparse accessors, data outside the file, images that are not PNG.
 * The rest is left out, and named in `left_out`. */
#include <stddef.h>
#include <stdint.h>

#define GLB_UNITS 100               /* of the game's field to a metre of the file */
#define GLB_FILE_MOST (64u << 20)
#define GLB_TRIANGLES_MOST 200000   /* the nodes applied: a mesh that ten nodes show counts ten times */
#define GLB_VERTICES_MOST 600000
#define GLB_PIECES_MOST 16384       /* primitives, likewise, those that are left out among them */
#define GLB_MATERIALS_MOST 256
#define GLB_IMAGES_MOST 64          /* that are used */
#define GLB_IMAGE_SIDE 2048         /* a larger one, up to twice that, is halved */
#define GLB_PIXELS_MOST (16u << 20) /* of all its images, 4 bytes each */

typedef struct GlbLook {
    int8_t normal[4]; /* of 127 */
    float uv[2];
    uint8_t color[4]; /* as the screen has it, not the file's linear light */
} GlbLook;
enum { GLB_OPAQUE, GLB_MASK, GLB_BLEND };
enum { GLB_REPEAT, GLB_MIRROR, GLB_CLAMP };
typedef struct GlbMaterial {
    float color[4]; /* likewise, and the alpha */
    float cutoff;   /* GLB_MASK: a pixel with less alpha is not there */
    int image;      /* -1 none */
    int alpha, two_sided, unlit;
    int wrap[2], nearest;
} GlbMaterial;
/* A stretch of the indices with one material: all of an opaque one's, or one primitive of a blending one's. The blending ones
 * come last. */
typedef struct GlbPart {
    int first, count, material;
    float centre[3];
} GlbPart;
typedef struct GlbImage {
    int w, h;
    uint8_t *rgba; /* rows from the top, as v grows */
} GlbImage;
typedef struct GlbScene {
    int vertex_count, index_count, part_count, material_count, image_count;
    float (*places)[3]; /* in the game's units and turned its way: y down, the file's front towards the player */
    GlbLook *looks;
    uint32_t *indices;  /* a triangle's front goes round counterclockwise for who looks at it */
    GlbPart *parts;
    GlbMaterial *materials;
    GlbImage *images;
    float low[3], high[3];
    size_t bytes;       /* the memory it takes */
    char left_out[320]; /* what of the file is not shown, "" nothing */
} GlbScene;

/* NULL, and in `why` what is wrong, when it cannot be shown. */
GlbScene *Glb_Read(const void *bytes, size_t size, char *why, size_t why_size);
void Glb_Free(GlbScene *scene);

#endif
