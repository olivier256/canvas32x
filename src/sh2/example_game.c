#include "assets.h"
#include "canvas.h"
#include "example_game.h"
#include "hw32x.h"
#include "plane.h"
#include "sprite.h"

static Scene localScene;
static Scene sharedScene;

#define NO_IMAGE_YET 0

const uint16_t canvasFrameBufferWidth = 512;
uint8_t canvasScreenHeight = 224;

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

static void canvasUpdate(uint16_t pad) {
    updateSceneFromPad(&localScene, pad);
    *CACHE_THROUGH(&sharedScene) = localScene;
}

void canvasDraw(int firstLine, int lineStep) {
    const Scene scene = *CACHE_THROUGH(&sharedScene);
    drawScene(&scene, firstLine, lineStep);
}

void masterMain(void) {
    uint16_t frame = NO_IMAGE_YET;
    const uint16_t mode = *bitmapModeRegister;
    const int isPal = (mode & 0x8000) == 0;
    const int pal240 = (mode & 0x0040) != 0;
    canvasScreenHeight = (isPal && pal240) ? 240 : 224;

    *bitmapModeRegister &= 0xFFFC;

    initLineTable(canvasFrameBufferWidth, canvasScreenHeight);
    swapFrameBuffer();
    initLineTable(canvasFrameBufferWidth, canvasScreenHeight);
    swapFrameBuffer();

    localScene = (Scene){.scrollX = 0, .shipX = 40, .shipY = 96};
    for (int i = 0; i < 256; i++)
        palette[i] = asset_palette[i];

    *bitmapModeRegister = (*bitmapModeRegister & 0xFFFC) | 1;

    for (;;) {
        frame++;
        if (frame == NO_IMAGE_YET)
            frame = 1;

        canvasUpdate(commPortAsWord[4]);
        barrier();
        commPortAsWord[1] = frame;
        canvasDraw(0, 2);

        while (commPortAsWord[2] != frame) {
            // Wait for Slave to have drawn its part of the frame.
        }

        while (*frameBufferControlRegister & 0x8000) {
            // Wait for display before requesting the next VBlank swap.
        }

        swapFrameBuffer();
    }
}
