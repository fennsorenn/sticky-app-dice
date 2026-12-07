/* UI strings, language chosen at build time (make APP_LANG=de|en). */
#ifndef DICE_STRINGS_H
#define DICE_STRINGS_H

#ifdef APP_LANG_DE
#define S_APP_NAME "Würfel"
#define S_PREFIX "W"
#define S_ROLL "Würfeln"
#define S_CLEAR "Leeren"
#define S_SUM "Summe"
static const char* const S_EMPTY[4] = {"Oben Würfel hinzufügen.", "Würfeln mit dem Knopf unten,",
                                       "der Aktionstaste oder Schütteln.", "Antippen entfernt einen Würfel."};
#else
#define S_APP_NAME "Dice"
#define S_PREFIX "d"
#define S_ROLL "Roll"
#define S_CLEAR "Clear"
#define S_SUM "Sum"
static const char* const S_EMPTY[4] = {"Add dice above.", "Roll with the button below,", "the Action button or a shake.",
                                       "Tap a die to remove it."};
#endif

#endif
