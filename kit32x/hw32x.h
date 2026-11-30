#ifndef HW32X_H
#define HW32X_H

/* =========================================================================
     kit32x : accès au matériel 32X depuis le C des SH2.

     Adresses vues du SH2 (32X Hardware Manual). Toutes celles-ci sont
     « cache-through » (bit 29 à 1) : jamais de copie en cache.

         2000 4000h  registres système (FM, interruptions, COMM)
         2000 4100h  registres du VDP 32X (mode, FBCR...)
         2000 4200h  palette, 256 mots
         2200 0000h  la ROM de la cartouche (lecture seule)
         2400 0000h  frame buffer de dessin (DRAM)
         2402 0000h  le même, en zone overwrite (octets nuls ignorés)
         0600 0000h  SDRAM (256 Ko), avec cache ; 2600 0000h sans cache

     Règles du VDP 32X :
     - frame buffer et palette : accès 16 bits (ou 32) ; jamais de memcpy
         ni de memset (qui écrivent octet par octet) ;
     - palette : en mode Blank, ou pendant les blanks ;
     - l'échange de frame buffer (FS) n'est pris en compte qu'au VBlank :
         swapFrameBuffer() s'en occupe.
     ========================================================================= */

#include <stdint.h>

/*
 * `FM - - - - - ADEN CART   HEN - - - V H CMD PWM`
 */
extern volatile uint16_t *const interruptMaskRegister;

extern volatile uint8_t *const commPortAsByte;

/* Comm Port seen as a 16-bits word */
extern volatile uint16_t *const commPortAsWord;
/* Comm Port seen as a 32-bits long word */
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

#define SCREEN_WIDTH 320
extern uint8_t screenHeight;

void swapFrameBuffer(void);

/* Le frame buffer de dessin commence par la table de lignes : un mot par
     ligne, l'adresse (en mots) de ses pixels. hw_video_init() la remplit
     pour une image de 320 x 224 en mode Packed Pixel, les lignes à la suite
     à partir de HW_FB_LINES (en octets). */
#define HW_FB_LINES 512

#define HW_FB ((volatile uint8_t *)0x24000000)
extern volatile uint16_t *const frameBuffer;

#define HW_FB_OVERWRITE ((volatile uint8_t *)0x24020000)
extern volatile uint16_t *const overwrite;

/* Position du pixel (x, y) en octets depuis le début du frame buffer */
static inline uint32_t hw_fb_offset(int x, int y) {
    // TODO: on confond SCREEN_WIDTH et FRAME_BUFFER_WIDTH
    return (uint32_t)(HW_FB_LINES + y * SCREEN_WIDTH + x);
}

/* Pointeurs sur le pixel (x, y), pour des écritures 16 bits (x pair) */
static inline volatile uint16_t *hw_fb16(int x, int y) {
    return (volatile uint16_t *)(HW_FB + hw_fb_offset(x, y));
}
static inline volatile uint16_t *hw_fb16_overwrite(int x, int y) {
    return (volatile uint16_t *)(HW_FB_OVERWRITE + hw_fb_offset(x, y));
}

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

/* À appeler par le Master seul, au démarrage : table de lignes dans les
     deux frame buffers, palette (256 couleurs 0bbbbbgggggrrrrr), puis mode
     Packed Pixel. */
void hw_video_init(const uint16_t *palette);

/* Échange les frame buffers et attend que ce soit fait (au VBlank) :
     au plus un échange par image, 60 images/s au mieux. Master seul. */
void swapFrameBuffer(void);

#endif
