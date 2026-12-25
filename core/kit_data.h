/* h1 - KIT's hits. Written by tools/samples/drums.py: do not edit. */
#pragma once
#include <stdint.h>

enum {
    VZ_KICK,       /* a drum kit's kick, beater click and all */
    VZ_SNAP,       /* a modern snare drum */
    VZ_DUSTY,      /* the same snare, squashed, in a small room */
    VZ_CROSS,      /* the same drum's cross-stick */
    VZ_TOM,        /* a floor tom, sticks */
    VZ_RACK,       /* a rack tom, sticks */
    VZ_OPEN,       /* a hi-hat, open */
    VZ_CRISP,      /* a hi-hat, closed, only its top, driven */
    VZ_AIR,        /* a hi-hat, open, only its top, driven */
    VZ_NINE,       /* a house snare */
    VZ_CRACK,      /* an electronic snare */
    VZ_BURST,      /* an electronic clap, and the room after it */
    VZ_TICK,       /* an electronic hat */
    VZ_SIZZLE,     /* an electronic open hat */
    VZ_RIMSHOT,    /* an electronic rim */
    VZ_BLOCK,      /* an electronic cowbell */
    VZ_TUMBA,      /* a tumba, the low conga */
    VZ_QUINTO,     /* a quinto, the high conga */
    VZ_BONGO,      /* a bongo */
    VZ_CAJON,      /* a cajon */
    VZ_CLAP,       /* hands clapping */
    VZ_CABASA,     /* a cabasa */
    VZ_CLAVE,      /* claves */
    VZ_COWBELL,    /* a cowbell */
    VZ_TAMB,       /* a tambourine */
    VZ_SHAKER,     /* a shaker */
    VZ_TIMP,       /* a kettledrum */
    VZ_BASSDRUM,   /* a concert bass drum */
    VZ_SNARE,      /* a rope-tension snare drum */
    VZ_STICK,      /* the same drum's rim */
    VZ_CYMBAL,     /* a suspended cymbal */
    VZ_TRIANGLE,   /* a triangle */
    VZ_WOODBLOCK,  /* a woodblock */
    VZ_SLAP,       /* a slapstick */
    VZ_BRAKE,      /* a brake drum, hammered */
    VZ_ANVIL,      /* an anvil */
    VZ_HAT,        /* a hi-hat, closed */
    VZ_N
};

typedef struct KitZone {
    uint32_t off;                /* into kit_data: two samples to a byte, the low four bits first */
    uint16_t len, loop;          /* samples; a ringing hit goes round from loop to the end, another has loop == len */
    uint16_t rate;               /* Hz it is stored at */
    int16_t lpred;               /* the decoder as it was at loop, to go round with */
    uint8_t idx0, lidx;          /* its step at the start, and at loop */
    float tau;                   /* seconds: how it dies away, which was taken out of what is stored */
    float gain;                  /* makes every hit as loud as the next */
} KitZone;

extern const KitZone kit_zones[VZ_N];
extern const uint8_t kit_data[];
extern const uint16_t kit_steps[89];
