#include "canvas.h"
#include "hw32x.h"

const uint16_t canvasFrameBufferWidth = 512;
uint8_t canvasScreenHeight = 224;

#define NO_IMAGE_YET 0
#define M_OK 0x4D5F4F4Bu
#define S_OK 0x535F4F4Bu

static void initLineTable(void) {
    for (int y = 0; y < canvasScreenHeight; y++)
        frameBufferAsWord[y] = (uint16_t)((LINE_TABLE_OFFSET + y * canvasFrameBufferWidth) / 2);
}

static void masterFrames(void) {
    uint16_t frame = NO_IMAGE_YET;

    for (;;) {
        frame++;
        if (frame == NO_IMAGE_YET)
            frame = 1;

        canvas_app_update(commPortAsWord[4]);
        barrier();
        commPortAsWord[1] = frame;

        canvas_app_draw(0, 2);

        while (commPortAsWord[2] != frame) {
            // Wait for Slave to have drawn its part of the frame.
        }

        /*
         * If rendering finishes before the next VBlank, wait until display
         * starts before requesting the swap, so it takes effect next VBlank.
         */
        while (*frameBufferControlRegister & 0x8000) {
            // Wait for display.
        }

        swapFrameBuffer();
    }
}

static void slaveFrames(void) {
    uint16_t previousFrame = NO_IMAGE_YET;

    for (;;) {
        uint16_t currentFrame;
        do {
            currentFrame = commPortAsWord[1];
        } while (currentFrame == previousFrame);

        barrier();
        canvas_app_draw(1, 2);
        barrier();

        commPortAsWord[2] = currentFrame;
        previousFrame = currentFrame;
    }
}

void start_master(void) {
    while ((*interruptMaskRegister & 0x8000u) == 0) {
        // Wait for FM to be set by md68k.s.
    }

    while (commPortAsLong[1] != S_OK) {
        // Wait for Slave readiness.
    }

    const uint16_t mode = *bitmapModeRegister;
    const int isPal = (mode & 0x8000) == 0;
    const int pal240 = (mode & 0x0040) != 0;
    canvasScreenHeight = (isPal && pal240) ? 240 : 224;

    *bitmapModeRegister &= 0xFFFC;

    initLineTable();
    swapFrameBuffer();
    initLineTable();
    swapFrameBuffer();

    canvas_app_init();

    *bitmapModeRegister = (*bitmapModeRegister & 0xFFFC) | 1;

    barrier();
    commPortAsLong[0] = 0;

    masterFrames();
}

void start_slave(void) {
    while (commPortAsLong[0] == M_OK) {
        // Wait for Master initialization.
    }

    barrier();
    commPortAsLong[1] = 0;

    slaveFrames();
}
