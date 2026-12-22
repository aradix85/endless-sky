# What this fork changes

A fork of [hasajaza/endless-sky](https://github.com/hasajaza/endless-sky), branch `access`, on top of his version 1.0.39
(028d1c99). Newest first. Each entry is a commit that can be taken by itself: `git cherry-pick <commit>`. Take the merge with the
game's master (7f04dfa1) first; everything else was made and tested on it. The work is done with the help of an AI assistant, as
in the original.

Kind: **mod** mends or changes the accessibility layer, **game** mends a fault of the game itself, **tool** changes nothing for a player.

## 22 December 2026

- **mod, f47a3ccf: deadlines, routes, accepted jobs and cargo as they are.** A deadline was counted a day too kindly, so a job failed that
  was said to be in time; it now says in how many days it is, counts the day a take-off takes, and says when it is too late. A failed
  mission no longer counts as a destination, and the planet named is the one the land key goes to. With a route planned, a system without
  a known way no longer gets the old route read as its own. Accepting a job says which. Cargo in flight was always 0: it now adds up the
  holds of the ships. `AccessFlight`, `AccessFormat`, `ReadersMap.cpp`; one unit test.
- **game, bf850462: the player's own ship fires at the asteroid it is ordered to mine.** Only with "Control ship with orders", which the
  game has since December 2026. It flew there and aimed, but only escorts fired. `AI.cpp`, 3 lines.
- **mod, 263202f0: the layer's keys mean the same on every screen, and choose only what was just read.** In shops, trading and hiring
  Control with a key of the layer also went to the game: Control+S sold an outfit, Control+Enter bought the good selected on the screen
  instead of the one read. The exceptions per screen are gone; the price is that Control with B, S or R no longer buys or sells twenty in
  the shops. Control+Enter only acts on the item that was read last: pressed twice it answered the next question of a conversation unread,
  and on the last ship just sold it stopped the game. `Accessibility.cpp`, `AccessReader.h`, `ReadersPlanet.cpp`, `ReadersShop.cpp`; four
  integration tests that fail without it.
- **mod, 6036afaf: deleting a pilot starts on Cancel.** The layer fills in the name that the game asks for as a safeguard, so one Enter
  deleted the pilot with all saves. `ReadersDialog.cpp`, `AccessInspector.h`.
- **mod, 3dc7d386: two compiler warnings.**
- **mod, 1e45d20a: the dialog with a list is read.** New in the game since v0.11.4; it chooses a set of keys and was silent. A third
  button that does not work is called unavailable. `ReadersDialog.cpp`, `AccessInspector.h`, `ListDialogPanel.h`.
- **game and mod, 6adb8668: X resets the setting chosen with the arrows,** not only the one under the mouse. `PreferencesPanel.cpp`.
- **mod, ac30a0ec: text in scroll areas is caught for as long as it is on the screen.** The messages of dialogs and the lists of salaries,
  tribute and licences were lost after one frame. `AccessCapture`, `RenderBuffer.cpp`; one unit test.
- **game, be0c661a: three faults.** The default number of escorts was set only when the default crew was missing; pasting a pilot's name
  kept the characters that are not allowed and threw away the others; clicking in a list dialog used the number of the wrong row.
  `PlayerInfo.cpp`, `ConversationPanel.cpp`, `ListDialogPanel.cpp`, one line each.
- **tool, bde1f242, ef6eeba8, e88d8f11: the bridge.** A program on the same machine can ask the running game what is drawn, what is
  near and what the world looks like, and press keys, so that the mod can be tested without a person at the keyboard. Shut unless the
  environment variable `ES_BRIDGE` names a port. The first also repairs the brightness of caught text, which was always 0. `source/bridge`.
- **7f04dfa1: the game's master of 22 December 2026 (a7adf423) merged in,** 120 commits after v0.11.4. Seven small conflicts, and six
  places adapted: keys held by their place on the keyboard, the preference for escort ammunition, mortgage types, jump costs. All
  tests of the game and of the mod pass.
