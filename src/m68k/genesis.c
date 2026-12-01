#include <stdint.h>

static volatile uint16_t *const vdpControlAsWord = (volatile uint16_t *)0x00C00004;
static volatile uint32_t *const vdpControlAsLong = (volatile uint32_t *)0x00C00004;
static volatile uint16_t *const vdpData = (volatile uint16_t *)0x00C00000;
static volatile uint16_t *const commPortAsWord = (volatile uint16_t *)0x00A15120;

extern uint16_t read_pad(int pad);

void genesis_main(void) {
    *vdpControlAsWord = 0x8004;       // No H_INT
    *vdpControlAsWord = 0x8144;       // Display enable, mode 5, no V_INT
    *vdpControlAsWord = 0x8700;       // Backdrop color 0
    *vdpControlAsWord = 0x8C81;       // H40
    *vdpControlAsWord = 0x8F02;       // Auto-increment 2
    *vdpControlAsLong = 0xC0000000UL; // Write CRAM 0
    *vdpData = 0x0000;                // Black

    for (;;) {
        while ((*vdpControlAsWord & 0x0008) != 0) {
            // Wait for display.
        }
        while ((*vdpControlAsWord & 0x0008) == 0) {
            // Wait for VBlank.
        }

#ifdef AUTOPAD
        commPortAsWord[4] = AUTOPAD;
        commPortAsWord[5] = 0;
#else
        commPortAsWord[4] = read_pad(0);
        commPortAsWord[5] = read_pad(1);
#endif
    }
}
