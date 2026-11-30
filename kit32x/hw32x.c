
#include "hw32x.h"

volatile uint16_t *const interruptMaskRegister = (volatile uint16_t *)0x20004000;
volatile uint8_t *const commPortAsByte = (volatile uint8_t *)0x20004020;
volatile uint16_t *const commPortAsWord = (volatile uint16_t *)0x20004020;
volatile uint32_t *const commPortAsLong = (volatile uint32_t *)0x20004020;

volatile uint16_t *const bitmapModeRegister = (volatile uint16_t *)0x20004100;
volatile uint16_t *const frameBufferControlRegister = (volatile uint16_t *)0x2000410A;
volatile uint16_t *const palette = (volatile uint16_t *)0x20004200;

volatile uint8_t *const frameBufferAsByte = (volatile uint8_t *)0x24000000;
volatile uint16_t *const frameBufferAsWord = (volatile uint16_t *)0x24000000;
volatile uint8_t *const overwriteAsByte = (volatile uint8_t *)0x24020000;
volatile uint16_t *const overwriteAsWord = (volatile uint16_t *)0x24020000;

uint32_t getPixelAddr(uint16_t frameBufferWidth, int x, int y) {
    return (uint32_t)(LINE_TABLE_OFFSET + y * frameBufferWidth + x);
}

/*
 * Swapping the Frame Buffer is allowed during V Blank (VBLK = 1) or
 * when in the blank mode. However, writing the FS bit is always allowed,
 * and when written during display, swapping is done at the next V Blank.
 * With respect to read, the value, which indicates DRAM during display
 * until the next V Blank, is returned.
 * When having swapped the Frame Buffer, be sure to access the Frame
 * Buffer after confirming that VBLK = 1 or FS bit has changed.
 */
void swapFrameBuffer(void) {
    const uint16_t newFS = (uint16_t)((*frameBufferControlRegister ^ 1) & 1);

    // Toggle FS, resets FEN (ie, Frame Buffer access approved)
    *frameBufferControlRegister = newFS;

    // Wait for newFS to be acknowledged
    while ((*frameBufferControlRegister & 1) != newFS) {
        ;
    }
}