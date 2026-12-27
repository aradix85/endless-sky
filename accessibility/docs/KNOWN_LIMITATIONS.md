# Known limitations

Verification
- The Windows build has been compiled but never run on Windows.
- Wine could not run in the build environment, so not even a Windows smoke test was
  possible.

Version
- The build matches Endless Sky 0.11.4 data. Other data versions may produce errors.

Flight
- Nothing helps to steer or aim by hand: your ship flies and fights on the orders of the
  game, and for that "Control ship with orders" and "Automatic firing" have to be on.
- Ship distances are rounded unless you have a range finder (the game shows exact ranges
  only with one).

Screens
- The description of a planet is read when you land; any key stops it, and the period reads it
  again. That of a spaceport waits behind the period when
  there is news, which is read first.
- The game's first-time help dialogs mention the mouse; keyboard equivalents exist and
  are said by the semicolon.
- In the shipyard, outfitter, trading and hiring screens, some Control combinations belong
  to the game (quantity x20), so the matching accessibility commands are unavailable there.
- Plugin screens that add new panel types are read with the generic screen-text reader.

Text input
- Typing echo announces each character. Pasting with Control+V announces the new text.
