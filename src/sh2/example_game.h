#ifndef EXAMPLE_GAME_H
#define EXAMPLE_GAME_H

#include <stdint.h>

typedef struct {
    int16_t scrollX;
    int16_t shipX;
    int16_t shipY;
} Scene;

extern const uint16_t canvasFrameBufferWidth;
extern uint8_t canvasScreenHeight;

#endif
