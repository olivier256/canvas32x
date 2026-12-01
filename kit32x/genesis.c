#include <stdint.h>

volatile uint16_t *const vdpControl = (volatile uint16_t *)0x00C00004UL;
volatile uint32_t *const vdpControlLong = (volatile uint32_t *)0x00C00004UL;
volatile uint16_t *const vdpData = (volatile uint16_t *)0x00C00000UL;
volatile uint32_t *const comm0 = (volatile uint32_t *)0x00A15120UL;
volatile uint8_t *const adapterControl = (volatile uint8_t *)0x00A15100UL;

extern void init_pad(void);
extern uint16_t read_pad(void);

void genesis_main(void);

void start_genesis(void) {

    init_pad();

    *vdpControl = 0x8004;
    *vdpControl = 0x8144;
    *vdpControl = 0x8700;
    *vdpControl = 0x8C81;
    *vdpControl = 0x8F02;
    *vdpControlLong = 0xC0000000UL;
    *vdpData = 0;

    while (*comm0 != 0x4D5F4F4BUL) {
    }

    *adapterControl |= 0x80;

    while (*comm0 == 0x4D5F4F4BUL) {
    }

    genesis_main();
}

void genesis_main(void) {
    volatile uint16_t *const comm4 = (volatile uint16_t *)0x00A15128UL;

    for (;;) {
        while ((*vdpControl & 0x0008) != 0) {
        }
        while ((*vdpControl & 0x0008) == 0) {
        }

#ifdef AUTOPAD
        *comm4 = AUTOPAD;
#else
        *comm4 = read_pad();
#endif
    }
}
