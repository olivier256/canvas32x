#ifndef CANVAS_H
#define CANVAS_H

#include <stdint.h>

extern const uint16_t canvasFrameBufferWidth;
extern uint8_t canvasScreenHeight;

void start_master(void);
void start_slave(void);

/* Called once by the Master before releasing the Slave. */
void canvas_app_init(void);

/* Called once per frame by the Master before publishing the frame number. */
void canvas_app_update(uint16_t pad);

/* Called on both SH2s: firstLine is 0 on Master, 1 on Slave; lineStep is 2. */
void canvas_app_draw(int firstLine, int lineStep);

#endif
