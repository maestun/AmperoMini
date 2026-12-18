#ifndef SKY_LABELS_H
#define SKY_LABELS_H
#include "../Shared/generated/selection.h"
/* The desktop and MCU present the same discrete controls. */
static inline const char *sky_choice(unsigned model, unsigned param, unsigned value) {
    static const char *const vowels[] = {"AAHHOO","AAHH","AAHHOH","OH","OOOHOH","OOOO","Random"};
    static const char *const reso[] = {"Mild","Medium","High"};
    static const char *const modes[] = {"Input","Regen","In+Reg"};
    static const char *const shifts[] = {
        "Off","-Oct","-11","-10","-9","-8","-7","-6","-5","-4","-3","-2","-1",
        "-10 ct","+10 ct","+1","+2","+3","+4","+5","+6","+7","+8","+9","+10","+11",
        "+Oct","+19","+2 Oct"
    };
    if (model == MODEL_SKY_CHORALE && param == 3 && value < 7) return vowels[value];
    if (model == MODEL_SKY_CHORALE && param == 4 && value < 3) return reso[value];
    if (model == MODEL_SKY_SHIMMER && param == 3 && value < 28) return shifts[value+1];
    if (model == MODEL_SKY_SHIMMER && param == 4 && value < 29) return shifts[value];
    if (model == MODEL_SKY_SHIMMER && param == 6 && value < 3) return modes[value];
    if (model >= REVB_NATIVE_SKY_FIRST && model <= REVB_NATIVE_SKY_LAST &&
        model != MODEL_SKY_BLOOM && model != MODEL_SKY_CHORALE &&
        model != MODEL_SKY_SHIMMER && model != MODEL_SKY_SWELL) {
        if (param == 2) return value ? "On" : "Off";
        static const char *const db[] = {"-24","-23","-22","-21","-20","-19","-18","-17","-16","-15","-14","-13","-12","-11","-10","-9","-8","-7","-6","-5","-4","-3","-2","-1","0","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16","17","18"};
        if (param == 4 && value <= 42) return db[value];
    }
    return 0;
}
#endif
