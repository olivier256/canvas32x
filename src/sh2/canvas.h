#ifndef CANVAS_H
#define CANVAS_H

#include <stdint.h>

void start_master(void);
void start_slave(void);

/* Initialize the Packed Pixel line table for the requested frame buffer. */
void initLineTable(uint16_t frameBufferWidth, uint16_t lines);

/* Implemented by the game and called after the Master startup handshake. */
void masterMain(void);

/* Called by the canvas Slave loop to draw its assigned lines. */
void canvasDraw(int firstLine, int lineStep);

#endif
