#include <stdint.h>

/*
 * `* * * * * * EMPT FULL   F SOVR C ODD VB HB DMA PAL`
 * VB 1: During V blanking
 */
volatile uint16_t *const vdpControlAsWord = (volatile uint16_t *)0x00C00004;
volatile uint32_t *const vdpControlAsLong = (volatile uint32_t *)0x00C00004;
volatile uint16_t *const vdpData = (volatile uint16_t *)0x00C00000;

/*
 * `FM - - - - - - -   REN - - - - - RES ADEN`
 * VB 1: During V blanking
 */
volatile uint16_t *const adapterControlRegister = (volatile uint16_t *)0x00A15100;

/* Comm Port seen as a 16 byte array */
static volatile uint8_t *const commPortAsByte = (volatile uint8_t *)0x00A15120;
/* Comm Port seen as a 8 16-bits words array */
static volatile uint16_t *const commPortAsWord = (volatile uint16_t *)0x00A15120;
/* Comm Port seen as a 4 32-bits long words array */
static volatile uint32_t *const commPortAsLong = (volatile uint32_t *)0x00A15120;

extern void init_pad(void);
extern uint16_t read_pad(void);

void genesis_main(void);

void start_genesis(void) {

    init_pad();

    *vdpControlAsWord = 0x8004;       // No H_INT
    *vdpControlAsWord = 0x8144;       // Dispplay enable, mode 5, No V_INT
    *vdpControlAsWord = 0x8700;       // Backdrop color 0
    *vdpControlAsWord = 0x8C81;       // H40
    *vdpControlAsWord = 0x8F02;       // Auto-increment 2
    *vdpControlAsLong = 0xC0000000UL; // Write CRAM 0
    *vdpData = 0x0000;                // Black

    while (commPortAsLong[0] != 0x4D5F4F4BUL) {
        // Wait for Master ready (M_OK)
    }

    *adapterControlRegister |= 0x8000;

    while (commPortAsLong[0] == 0x4D5F4F4BUL) {
        // Wait for Master started (!M_OK)
    }

    genesis_main();
}

void genesis_main(void) {

    for (;;) {
        while ((*vdpControlAsWord & 0x0008) != 0) {
            // Wait for Display
        }
        while ((*vdpControlAsWord & 0x0008) == 0) {
            // Wait for VBlank
        }

#ifdef AUTOPAD
        commPortAsWord[4] = AUTOPAD;
#else
        commPortAsWord[4] = read_pad();
#endif
    }
}
