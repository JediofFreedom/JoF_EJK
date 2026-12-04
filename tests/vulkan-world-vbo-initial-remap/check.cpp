#include <cstdio>
#include <cstdlib>
#define CHECK(v) do { if (!(v)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#v); std::exit(1); } } while (0)
#define USE_VBO
typedef int qboolean;
typedef unsigned char color4ub_t[4];
typedef float vec2_t[2];
enum { qfalse, qtrue };
enum { MAX_VBO_STAGES = 4, NUM_TEXTURE_BUNDLES = 3 };
enum { TESS_RGBA0 = 1, TESS_RGBA1 = 2, TESS_RGBA2 = 4, TESS_ST0 = 8, TESS_ST1 = 16, TESS_ST2 = 32 };
enum { ACFF_NONE };
struct textureBundle_t { int rgbGen, alphaGen, adjustColorsForFog; };
struct shaderStage_t { qboolean active, depthFragment; int tessFlags; textureBundle_t bundle[NUM_TEXTURE_BUNDLES]; };
struct shader_t {
    const char *name;
    shader_t *remappedShader;
    qboolean isStaticShader, isSky, entityMergable;
    int numDeforms, numUnfoggedPasses, svarsSize, iboOffset, vboOffset;
    int curIndexes, curVertexes, numIndexes, numVertexes;
    shaderStage_t *stages[MAX_VBO_STAGES];
    float timeOffset, clampTime;
};
struct msurface_t { shader_t *shader; int *data; };
static struct {
    shader_t *shader, *originalShader;
    qboolean allowVBO;
    int fogNum, numIndexes, numVertexes, multiDrawPrimitives, numPasses, registration;
    shaderStage_t **xstages;
    float shaderTime;
    bool entityMergable, fading;
} tess;
typedef decltype(tess) shaderCommands_t;
static struct { struct { float floatTime; } refdef; } backEnd;

static qboolean isStaticTCmod(const textureBundle_t *) { return qtrue; }
static qboolean isStaticTCgen(const shaderStage_t *, int) { return qtrue; }
static qboolean isStaticRGBgen(int) { return qtrue; }
static qboolean isStaticAgen(int) { return qtrue; }

static shader_t *bakedWith, *bakedRemapDuringTess;
static int pushes, pushedItem;
static void tessellate(void *) { bakedWith = tess.shader; bakedRemapDuringTess = tess.originalShader->remappedShader; }
static void (*rb_surfaceTable[1])(void *) = { tessellate };
static void VBO_PushData(int itemIndex, shaderCommands_t *input) { CHECK(input == &tess); ++pushes; pushedItem = itemIndex; }

#include "vbo-functions.h"

int main() {
    shaderStage_t stage = {}; stage.active = qtrue; stage.tessFlags = TESS_RGBA0 | TESS_ST0;
    shaderStage_t effectStage = {}; effectStage.active = qtrue; effectStage.tessFlags = TESS_ST0;
    shader_t original = {}; original.name = "textures/map/wall"; original.numUnfoggedPasses = 1; original.stages[0] = &stage;
    shader_t effect = {}; effect.name = "textures/map/wall_effect"; effect.numUnfoggedPasses = 1; effect.stages[0] = &effectStage;
    int surfaceType = 0;
    msurface_t surface = { &original, &surfaceType };

    original.remappedShader = &effect;

    CHECK(isStaticShader(surface.shader));
    CHECK(original.isStaticShader && original.svarsSize == (int)(sizeof(color4ub_t) + sizeof(vec2_t)));
    VBO_BakeSurface(&surface, 7);
    CHECK(bakedWith == &original && !bakedRemapDuringTess);
    CHECK(pushes == 1 && pushedItem == 7 && !tess.allowVBO);
    CHECK(original.remappedShader == &effect);

    RB_BeginSurface(&original, 0);
    CHECK(!tess.allowVBO && tess.shader == &effect && tess.originalShader == &original);

    original.remappedShader = nullptr;
    RB_BeginSurface(&original, 0);
    CHECK(tess.allowVBO && tess.shader == &original);

    shader_t sky = {}; sky.isSky = qtrue; sky.numUnfoggedPasses = 1; sky.stages[0] = &stage;
    CHECK(!isStaticShader(&sky));

    std::puts("A remap active at map load keeps the surface in the world VBO, baked with its original shader; the VBO is used once the remap is cleared.");
}
