#include "belay.h"

#include "fox_library.h"
#include "fox_scene.h"
#include "fox_structs.h"
#include "fox_mesh.h"
#include "fox_draw.h"

#include "models.h"
#include "objects/entities.h"

Camera_t cam;
Entity_t player;

Pixel_t *mainBuffer;
Pixel_t *screenBuffer;
int interlace = 0;
int interlaceAmt = 1;
bool canInterlace = false;
bool pause = false;

Mesh map;
Mesh *modelObjects;
MeshAnimations *animModels;
SpriteAnimList_t *animSprites;
Objects_t *objList;
Entity_t *entList;
int modelObjMax = 1;
int modelMax = 1;
int spriteMax = 0;
int objMax = 0;
int entMax = 1;

const int MAIN_SCREEN_W = TFT_WIDTH;
const int MAIN_SCREEN_H = TFT_HEIGHT;
const int SCREEN_W = (MAIN_SCREEN_W / 1);
const int SCREEN_H = (MAIN_SCREEN_H / 1);
const float ASPECT_RATIO = MAIN_SCREEN_W / MAIN_SCREEN_H;

float *zBuffer = NULL;

const char gameModeName[]  = "Belay";
const char BelayNVSKey[] = "belay";

// const trophyData_t BelayTrophies[] = {};

static void enterMode(void);
static void exitMode(void);
static void mainFunction(int64_t elapsedUs);

swadgeMode_t BelayMode = {
    .modeName                 = gameModeName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = enterMode,
    .fnExitMode               = exitMode,
    .fnMainLoop               = mainFunction,
    .trophyData               = NULL,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = NULL,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
};

static void enterMode(void) {
    led_t leds[CONFIG_NUM_LEDS] = {0};
    setLeds(leds, CONFIG_NUM_LEDS);
    printf("Enter Mode!");
}

static void exitMode(void) {
    printf("Exit Mode!");
}

static void init() {
    setFrameRateUs(30);

    screenBuffer = getPxTftFramebuffer();
    mainBuffer   = getPxTftFramebuffer();
    zBuffer      = fox_malloc(SCREEN_W * SCREEN_H * sizeof(float));

    modelObjects = fox_malloc(sizeof(Mesh) * modelObjMax);
    animModels   = fox_malloc(sizeof(MeshAnimations) * modelMax);
    animSprites  = fox_malloc(sizeof(SpriteAnimList_t) * spriteMax);
    objList      = fox_malloc(sizeof(Objects_t) * objMax);
    entList      = fox_malloc(sizeof(Entity_t) * entMax);

    cam = (Camera_t){
        .pos = (Vec3f){0.0f, 0.0f, -2.0f}, .rot = (Vec3f){0.0f, 0.0f, 0.0f},
        .fov = DEG2RAD(90.0f), .nearPlane = 0.001f, .farPlane = 1000.0f,
        .aspect = ASPECT_RATIO
    };

    player = (Entity_t){
        .coyote = 0, .grounded = 0, .radius = 0.8, .height = 1.8,
        .gravity = -5.8, .maxGrav = -20.36, .airFriction = 0, .airSpeed = 0, .friction = 0.95, .jumpPower = 0, .speed = 25.32,
        .object = (Objects_t){.pos = (Vec3f){0, 10, 0}, .rot = (Vec3f){0, 0, 0}, .size = (Vec3f){1, 1, 1}, .velocity = (Vec3f){0, 0, 0}, .modelID = 0, .distMod = 0.0f, .isSprite = false, .isAnimated = true}
    };

    entList[0] = (Entity_t){
        .coyote = 0, .grounded = 0, .radius = 0.8, .height = 1.8,
        .gravity = -5.8, .maxGrav = -20.36, .airFriction = 0, .airSpeed = 0, .friction = 0.95, .jumpPower = 0, .speed = 25.32,
        .object = (Objects_t){.pos = (Vec3f){0, 1, 0}, .rot = (Vec3f){0, 0, 0}, .size = (Vec3f){1, 1, 1}, .velocity = (Vec3f){0, 0, 0}, .modelID = 0, .distMod = 0.0f, .isSprite = false, .isAnimated = false}
    };

    // objList[0] = (Objects_t){.pos = (Vec3f){0, 0, 0}, .rot = (Vec3f){0, 0, 0}, .size = (Vec3f){1, 1, 1}, .modelID = 0, .distMod = 50.0f};

    load_mesh(&map, "mesh/Castle.fox", cnfsFileNames);
    load_mesh(&modelObjects[0], "mesh/Synth.fox", cnfsFileNames);
    load_modelAnimation(&animModels[0], "mesh/lennox/lennox.vul", cnfsFileNames);
    add_objCount(objMax + entMax + 1);

    resetCollisionSurface();

    setupMapCollision(map, (Vec2f){0, 0});
}

static void scale_buffer(Pixel_t *src, int srcWidth, int srcHeight, Pixel_t *dst, int dstWidth, int dstHeight) {
    for (int y = 0; y < dstHeight; y++) {
        for (int x = 0; x < dstWidth; x++) {
            int srcX = (srcWidth - 1) - (y * srcWidth / dstHeight);
            int srcY = x * srcHeight / dstWidth;
            
            dst[y * dstWidth + x] = src[srcY * srcWidth + srcX];
        }
    }
}

bool title = true;
static bool firstRun = true;
static void mainFunction(int64_t elapsedUs) {
    if (firstRun) {
        init();
        
        add_triCount(map.triCount);
        alloc_mesh();
        firstRun = false;
        
        return;
    }
    
    float deltaTime = elapsedUs / 1000000.0f;

    interlace ^= 1;
    clear_buf(0, cam.farPlane);

    buttonState_t buttons = button_inputs();
    if (title) {
        cam.pos = (Vec3f){-2.0f, 25.0f, -40.0f};
        cam.rot = (Vec3f){DEG2RAD(25.0f), 0.0f, 0.0f};

        computeCamData(&cam);
        camera_update_frustum(&cam, ASPECT_RATIO);

        computeMatrixModel(&map, (Vec3f){0, 0, 0}, (Vec3f){1.0f, 1.0f, 1.0f});
        if (check_renderable(&map, &cam, (Vec3f){0, 0, 0})) { add_mesh_scene(map, (Vec3f){0, 0, 0}, cam, true); }

        draw_tris(cam, objList, entList, player, animSprites, animModels, modelObjects);

        if (buttons.a) {
            cam.pos = (Vec3f){0.0f, 0.0f, -2.0f};
            cam.rot = (Vec3f){0.0f, 0.0f, 0.0f};
            title = false;
        }

        return;
    }

    for (int i=0; i < objMax; i++) {
        Objects_t obj = objList[i];
        Mesh model;
    
        if (obj.isAnimated) { model = animModels[obj.modelID].ModelAnimations[obj.currentAnim][obj.frameIDX].ModelFrame; }
        else { model = modelObjects[obj.modelID]; }

        if (check_renderable(&model, &cam, obj.pos)) { add_obj_scene(obj.pos, obj.distMod, cam, 0, OBJECT); }
    }

    for (int i=0; i < entMax; i++) {
        Entity_t ent = entList[i];
        Objects_t obj = ent.object;
        Mesh model;

        move_entity(&entList[i], deltaTime);

        if (obj.isAnimated) { model = animModels[obj.modelID].ModelAnimations[obj.currentAnim][obj.frameIDX].ModelFrame; }
        else { model = modelObjects[obj.modelID]; }

        if (check_renderable(&model, &cam, obj.pos)) { add_obj_scene(obj.pos, obj.distMod, cam, 0, ENTITY); }
    }

    rotate_camera(&cam);

    move_player(&player, cam, deltaTime, buttons);
    runAnimation(&player, animModels[player.object.modelID], deltaTime);

    Vec3f newCamPos = player.object.pos;  newCamPos.y += 2;
    move_cam_to(&cam, newCamPos);
    // move_camera(&cam, deltaTime);

    computeMatrixModel(&map, (Vec3f){0, 0, 0}, (Vec3f){1.0f, 1.0f, 1.0f});
    if (check_renderable(&map, &cam, (Vec3f){0, 0, 0})) { add_mesh_scene(map, (Vec3f){0, 0, 0}, cam, true); }

    computeCamData(&cam);
    camera_update_frustum(&cam, ASPECT_RATIO);

    draw_tris(cam, objList, entList, player, animSprites, animModels, modelObjects);

    DRAW_FPS_COUNTER((*getSysFont()));
}