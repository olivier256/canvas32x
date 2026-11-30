/* =========================================================================
     kit32x : les quelques fonctions qui ne tiennent pas dans hw32x.h.
     ========================================================================= */

#include "hw32x.h"

volatile uint16_t *const interruptMaskRegister = (volatile uint16_t *)0x20004000;
volatile uint8_t *const commPortAsByte = (volatile uint8_t *)0x20004020;
volatile uint16_t *const commPortAsShort = (volatile uint16_t *)0x20004020;
volatile uint32_t *const commPortAsLong = (volatile uint32_t *)0x20004020;
volatile uint16_t *const bitmapModeRegister = (volatile uint16_t *)0x20004100;

/* Remplit la table de lignes du frame buffer de dessin */
static void initLineTable(void) {
    volatile uint16_t *table = (volatile uint16_t *)HW_FB;
    for (int y = 0; y < screenHeight; y++)
        /*
         * TODO: pas sûr qu'on ait besoin de calculer l'adresse d'un pixel
         * qui dépend de la line table pour déterminer l'adresse de cette
         * ligne
         */
        table[y] = (uint16_t)(hw_fb_offset(0, y) / 2);
}

/* Appelé par main.c */
void hw_video_init(const uint16_t *palette) {
    /* Mode Blank : palette accessible à tout moment */
    // TODO: passer par le vrai bitmapModeRegister ($2000_4100)
    HW_BITMAP_MODE = (uint16_t)((HW_BITMAP_MODE & ~3u) | HW_MODE_BLANK);

    /*
     * Une table de lignes dans chacun des deux frame buffers. Même en mode
     * Blank, l'échange n'est pas garanti immédiat : hw_flip() attend.
     */
    initLineTable();
    hw_flip();
    initLineTable();
    hw_flip();

    for (int i = 0; i < 256; i++)
        HW_PALETTE[i] = palette[i];

    HW_BITMAP_MODE = (uint16_t)((HW_BITMAP_MODE & ~3u) | HW_MODE_PACKED);
}

/* Une demande d'échange faite pendant le VBlank prend effet aussitôt.
     Si l'image a été dessinée en moins d'un VBlank, deux échanges auraient
     lieu dans le même : on attend donc la fin du VBlank, on demande
     l'échange (fait au VBlank suivant), puis on attend qu'il soit fait. */
void hw_flip(void) {
    while (HW_FBCR & HW_FBCR_VBLK)
        ;
    const uint16_t wanted = (uint16_t)((HW_FBCR ^ HW_FBCR_FS) & HW_FBCR_FS);
    HW_FBCR = wanted;
    while ((HW_FBCR & HW_FBCR_FS) != wanted)
        ;
}
