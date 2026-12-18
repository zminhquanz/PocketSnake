# D-pad placement and Android visibility

D-pad uses a separate right-hand area in landscape and lower area in portrait. Native Android enables the choice through touchPlatform. Web enables it for Android user-agent or Client Hints. Other platforms hide the choice and keyboard navigation skips it. A saved Pad preference stays in storage and falls back to Swipe while unsupported.

- [x] Reproduce the visible desktop option and overlap in tests.
- [x] Pass host capability independently of renderer selection.
- [x] Restrict selection, display and effective input consistently.
- [x] Share the reserved geometry between board and D-pad.
- [x] Verify direction mapping, borders, rotations, saved preference, browser Android, browser Windows and touch Windows.
- [x] Apply source and refresh Web, Android and Windows builds.
