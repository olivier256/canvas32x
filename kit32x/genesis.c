static void main_loop(void);
extern void init_pad(void);

void start_genesis(void)
{
    volatile unsigned short *const vdpControl =
        (volatile unsigned short *)0x00C00004UL;
    volatile unsigned long *const vdpControlLong =
        (volatile unsigned long *)0x00C00004UL;
    volatile unsigned short *const vdpData =
        (volatile unsigned short *)0x00C00000UL;
    volatile unsigned long *const comm0 =
        (volatile unsigned long *)0x00A15120UL;
    volatile unsigned char *const adapterControl =
        (volatile unsigned char *)0x00A15100UL;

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

    main_loop();
}

static void main_loop(void)
{
    volatile unsigned char *const vdpStatus =
        (volatile unsigned char *)0x00C00005UL;
    volatile unsigned short *const comm4 =
        (volatile unsigned short *)0x00A15128UL;

#ifndef AUTOPAD
    extern unsigned short read_pad(void);
#endif

    for (;;) {
        while ((*vdpStatus & 0x08) != 0) {
        }
        while ((*vdpStatus & 0x08) == 0) {
        }

#ifdef AUTOPAD
        *comm4 = AUTOPAD;
#else
        *comm4 = read_pad();
#endif
    }
}
