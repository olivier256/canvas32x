/* =========================================================================
                                                                 Mini-démo de canvas32x : un plan qui défile, un
     sprite, la manette.

                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 Croix déplace
                 le vaisseau C (maintenu)   plus vite A (maintenu)   arrête le
     défilement B (maintenu)   défilement à l'envers

                                                                 Les deux SH2 dessinent la même image, chacun
     ses lignes : le Master les paires, le Slave les impaires.

                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 Master Slave
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 ------ -----
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 lit la manette,
                 calcule la scène publie la scène, COMM_FRAME = n  --> lit la scène
     dessine les lignes paires            dessine les lignes impaires attend
                 COMM_SLAVE_DONE = n      <--  COMM_SLAVE_DONE = n échange les frame
     buffers (VBlank) image suivante                       attend COMM_FRAME = n +
     1
                                                                 =========================================================================
 */

#include "assets.h" /* généré par img2c depuis assets/assets.txt */
#include "hw32x.h"
#include "plane.h"
#include "sprite.h"

/* Registres COMM utilisés (COMM4 : manette, réservé par le kit) */
/* Master -> Slave : image à dessiner (1, 2...) */
#define COMM_FRAME 1
/* Slave -> Master : dernière image finie */
#define COMM_SLAVE_DONE 2

/*
 * L'image n°0 est une valeur réservée. Elle signifie qu'aucune image n'a été
 * publiée.
 */
#define NO_IMAGE_YET 0

/* Tout ce qu'il faut pour dessiner une image */
typedef struct {
    int16_t scrollX;
    int16_t shipX, shipY;
} Scene;

/*
 * Écrite par le Master, lue par le Slave : toujours par CACHE_THROUGH().
 * Le compilateur place cette variable dans `.bss`, puis l'éditeur de liens
 * lui attribue une adresse.
 * @see https://en.wikipedia.org/wiki/.bss
 */
static Scene sharedScene;

/* 224 or 240 lines; initialized by start_master() before releasing the Slave. */
uint8_t screenHeight;

static void init_screen_height(void) {
    volatile uint16_t *const bmr = (volatile uint16_t *)0x20004100;
    const uint16_t mode = *bmr; // Une seule lecture
    screenHeight = ((mode & 0x8000) != 0 && (mode & 0x0040) != 0) ? 240 : 224;
}

#define M_OK 0x4D5F4F4Bu
#define S_OK 0x535F4F4Bu

void master_main(void);
void slave_main(void);

/*
 * Called by sh2_start.S after the Master has cleared the shared BSS.
 * COMM0 is cleared only after all initialization, releasing both the
 * Slave and the 68000.
 */
void start_master(void) {
    // waitForFMSet. Set by md68k.s
    while ((*interruptMaskRegister & 0x8000u) == 0)
        ;

    // waitForSlaveReady
    while (commPortAsLong[1] != S_OK)
        ;

    init_screen_height();
    BARRIER();
    commPortAsLong[0] = 0;

    master_main();
}

/*
 * Called before the Master clears BSS, so this wait must remain independent
 * of globals. The Master clears COMM0 only after BSS initialization.
 */
void start_slave(void) {
    // waitForMasterReady
    while (commPortAsLong[0] == M_OK)
        ;

    BARRIER();
    commPortAsLong[1] = 0;

    slave_main();
}

/*
 * Gestion du scroll à partir des boutons A (stop) et B (reverse)
 * @return 0 avec le bouton A, -1 avec le bouton B, 1 sinon
 */
static int scrollStep(unsigned pad) {
    if (pad & HW_PAD_A) {
        return 0;
    }
    if (pad & HW_PAD_B) {
        return -1;
    }
    return 1;
}

static void updateSceneFromPad(Scene *s, unsigned pad) {
    const int speed = (pad & HW_PAD_C) ? 4 : 1;

    if (pad & HW_PAD_RIGHT)
        s->shipX += speed;
    if (pad & HW_PAD_LEFT)
        s->shipX -= speed;
    if (pad & HW_PAD_DOWN)
        s->shipY += speed;
    if (pad & HW_PAD_UP)
        s->shipY -= speed;

    /* le vaisseau reste dans l'écran */
    if (s->shipX < 0)
        s->shipX = 0;
    if (s->shipX > SCREEN_WIDTH - asset_vaisseau.width)
        s->shipX = SCREEN_WIDTH - asset_vaisseau.width;
    if (s->shipY < 0)
        s->shipY = 0;
    if (s->shipY > screenHeight - asset_vaisseau.height)
        s->shipY = screenHeight - asset_vaisseau.height;

    s->scrollX += scrollStep(pad);
}

static void draw(const Scene *s, int firstLine) {
    const Lines lines = {.firstLine = firstLine, .lineStep = 2};

    /* Le plan fait 256 lignes ; on en montre les 224 du bas */
    for (int y = lines.firstLine; y < screenHeight; y += lines.lineStep)
        plane_draw_line(y, &asset_fond, &asset_tiles, s->scrollX, y + 32);

    sprite_draw(&lines, &asset_vaisseau, s->shipX, s->shipY);
}

void master_main(void) {
    /*
     * TODO: passer peut-être aussi le lineLength (aka, FRAME_BUFFER_WIDTH)
     * et le screenHeight
     */
    hw_video_init(asset_palette);

    Scene scene = {.scrollX = 0, .shipX = 40, .shipY = 96};
    uint16_t frame = 0;

    for (;;) {
        frame++;
        // On empêche le numéro d'image de prendre une valeur réservée
        if (frame == NO_IMAGE_YET) {
            frame = 1;
        }

        updateSceneFromPad(&scene, commPortAsShort[4]);

        *CACHE_THROUGH(&sharedScene) = scene;
        BARRIER();
        commPortAsShort[1] = frame;

        draw(&scene, 0);

        while (commPortAsShort[2] != frame) {
            ;
        }
        hw_flip();
    }
}

void slave_main(void) {
    uint16_t last = 0;

    for (;;) {
        uint16_t frame;
        while ((frame = commPortAsShort[COMM_FRAME]) == last)
            ;
        BARRIER();
        const Scene scene = *CACHE_THROUGH(&sharedScene);

        draw(&scene, 1);

        BARRIER();
        commPortAsShort[COMM_SLAVE_DONE] = frame;
        last = frame;
    }
}
