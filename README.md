# sticky-app-dice

Dice roller for the seed OS on the Seeed reTerminal Sticky. Add any number of
d4, d6, d8, d10, d12 and d20 (tap a button, or draw circles on it: clockwise
adds, counter-clockwise removes), roll with the button, the Action button or a
shake. The dice are drawn face-on at random places and turns; the sum is shown
at the bottom.

Build with [sticky-sdk](https://github.com/fennsorenn/sticky-sdk) next to this
directory: `make` (German) or `make APP_LANG=en`, `make install SLOT=0`,
`make test` for the unit tests. Releases (tags `v*`) carry both language builds
and a `manifest.json` for the device's app installer.
