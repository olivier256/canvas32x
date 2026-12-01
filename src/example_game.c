#include "assets.h"
#include "canvas.h"
#include "example_game.h"
#include "hw32x.h"
#include "plane.h"
#include "sprite.h"

static Scene localScene;
static Scene sharedScene;

static int scrollStep(uint16_t pad) {
    if (pad & HW_PAD_A)
        return 0;
    if (pad & HW_PAD_B)
        return -1;
    return 1;
}

static void updateSceneFromPad(Scene *scene, uint16_t pad) {
    const int speed = (pad & HW_PAD_C) ? 4 : 1;

    if (pad & HW_PAD_RIGHT)
        scene->shipX += speed;
    if (pad & HW_PAD_LEFT)
        scene->shipX -= speed;
    if (pad & HW_PAD_DOWN)
        scene->shipY += speed;
    if (pad & HW_PAD_UP)
        scene->shipY -= speed;

    if (scene->shipX < 0)
        scene->shipX = 0;
    if (scene->shipX > SCREEN_WIDTH - asset_vaisseau.width)
        scene->shipX = SCREEN_WIDTH - asset_vaisseau.width;
    if (scene->shipY < 0)
        scene->shipY = 0;
    if (scene->shipY > canvasScreenHeight - asset_vaisseau.height)
        scene->shipY = canvasScreenHeight - asset_vaisseau.height;

    scene->scrollX += scrollStep(pad);
}

static void drawScene(const Scene *scene, int firstLine, int lineStep) {
    const Lines lines = {.firstLine = firstLine, .lineStep = lineStep};

    for (int y = firstLine; y < canvasScreenHeight; y += lineStep)
        plane_draw_line(canvasFrameBufferWidth, y, &asset_fond, &asset_tiles, scene->scrollX, y + 32);

    sprite_draw(canvasFrameBufferWidth, canvasScreenHeight, &lines, &asset_vaisseau, scene->shipX, scene->shipY);
}

void canvas_app_init(void) {
    localScene = (Scene){.scrollX = 0, .shipX = 40, .shipY = 96};

    for (int i = 0; i < 256; i++)
        palette[i] = asset_palette[i];
}

void canvas_app_update(uint16_t pad) {
    updateSceneFromPad(&localScene, pad);
    *CACHE_THROUGH(&sharedScene) = localScene;
}

void canvas_app_draw(int firstLine, int lineStep) {
    const Scene scene = *CACHE_THROUGH(&sharedScene);
    drawScene(&scene, firstLine, lineStep);
}
