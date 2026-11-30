#ifndef HW32X_H
#define HW32X_H

#include <stdbool.h>
#include <stdint.h>

#define SCREEN_WIDTH 320
extern uint8_t screenHeight;

/**
 * @brief Indicates whether the current SH2 is the Master CPU. Set by `sh2_start.S`
 * @return true if the current CPU is the Master CPU, false otherwise.
 */
bool isMaster(void);

/*
 * `FM - - - - - ADEN CART   HEN - - - V H CMD PWM`
 */
extern volatile uint16_t *const interruptMaskRegister;

/* Comm Port seen as a 16 byte array */
extern volatile uint8_t *const commPortAsByte;
/* Comm Port seen as a 8 16-bits words array */
extern volatile uint16_t *const commPortAsWord;
/* Comm Port seen as a 4 32-bits long words array */
extern volatile uint32_t *const commPortAsLong;

/*
 * `PAL - - - - - - -   PRI 240 - - - - M1 M0`
 */
extern volatile uint16_t *const bitmapModeRegister;

/*
 * `VBLK HBLK PEN - - - - -   - - - - - - FEN FS`
 */
extern volatile uint16_t *const frameBufferControlRegister;
extern volatile uint16_t *const palette;

/* ---- Frame buffer --------------------------------------------------- */

void swapFrameBuffer(void);

/* Le frame buffer de dessin commence par la table de lignes : un mot par
     ligne, l'adresse (en mots) de ses pixels. hw_video_init() la remplit
     pour une image de 320 x 224 en mode Packed Pixel, les lignes à la suite
     à partir de LINE_TABLE_OFFSET (en octets). */
#define LINE_TABLE_OFFSET 512

extern volatile uint8_t *const frameBufferAsByte;
extern volatile uint16_t *const frameBufferAsWord;

extern volatile uint8_t *const overwriteAsByte;
extern volatile uint16_t *const overwriteAsWord;

/* Position du pixel (x, y) en octets depuis le début du frame buffer */
uint32_t getPixelAddr(uint16_t frameBufferWidth, int x, int y);

/* ---- Manette ---------------------------------------------------------
     Lue par le 68000 (md68k.s) à chaque VBlank Mega Drive, 1 = appuyé. */

#define HW_PAD_UP 0x01
#define HW_PAD_DOWN 0x02
#define HW_PAD_LEFT 0x04
#define HW_PAD_RIGHT 0x08
#define HW_PAD_B 0x10
#define HW_PAD_C 0x20
#define HW_PAD_A 0x40
#define HW_PAD_START 0x80

#define CACHE_THROUGH(p) ((__typeof__(p))((uintptr_t)(p) | 0x20000000u))

/*
 * `barrier()` est une barrière du compilateur : elle interdit à `gcc` de
 * réordonner les accès mémoire de part et d'autre.
 * @see https://docs.kernel.org/core-api/wrappers/memory-barriers.html
 */
#define barrier() __asm__ volatile("" ::: "memory")

/* ---- Fonctions (hw32x.c) ---------------------------------------------- */

#endif
