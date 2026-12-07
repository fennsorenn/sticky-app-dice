/* UI strings, language chosen at build time (make APP_LANG=de|en). */
#ifndef DICE_STRINGS_H
#define DICE_STRINGS_H

#ifdef APP_LANG_DE
#define S_APP_NAME "Würfel"
#define S_PREFIX "W"
#define S_ROLL "Würfeln"
#define S_CLEAR "Leeren"
#define S_SUM "Summe"
#define S_EMPTY_N 5
static const char* const S_EMPTY[S_EMPTY_N] = {"Oben Würfel hinzufügen; ein Kreis",
                                               "vom Knopf aus: rechtsrum mehr, linksrum weniger.",
                                               "Würfeln mit dem Knopf unten,",
                                               "der Aktionstaste oder Schütteln.",
                                               "Antippen entfernt einen Würfel."};
#else
#define S_APP_NAME "Dice"
#define S_PREFIX "d"
#define S_ROLL "Roll"
#define S_CLEAR "Clear"
#define S_SUM "Sum"
#define S_EMPTY_N 5
static const char* const S_EMPTY[S_EMPTY_N] = {"Add dice above; a circle drawn",
                                               "from a button: clockwise adds, back removes.",
                                               "Roll with the button below,",
                                               "the Action button or a shake.",
                                               "Tap a die to remove it."};
#endif

#endif
