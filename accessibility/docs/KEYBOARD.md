# Endless Sky Accessible 1.0.39 - keyboard reference

This reference lists the game's own keys (unchanged) and the extra accessibility keys.
All game keys are the defaults of Endless Sky 0.11.4. If you have changed a key in
Preferences, Controls, the game uses your key, and the accessibility layer announces
your key, not the default. Preferences, Controls lists the game's keys, with your current
bindings, and the keys that this mod made commands of the game.

No key needs a numeric keypad.

## 1. Accessibility keys (added by this mod)

These work on every screen unless noted. None of them replaces a game function.
They can be changed in the file "accessibility keys.txt" in your Endless Sky
configuration folder (see TROUBLESHOOTING.md). The two brackets, the semicolon, the comma,
the period and the apostrophe are commands of the game: change them in Preferences, Controls.

### Speech and help

- Control+F1: every key that does something at this moment, on every screen and in flight. Down and Up go through them
  one at a time, Escape closes.
- ; (semicolon): the screen and what is chosen. A dialog says its text again.
  In flight: the system and whose it is, a mission or an enemy there, your route with the jumps that your fuel
  is enough for, where there is fuel if you have too little, and which ships get your orders if not all of them do.
- . (period): the values of what is chosen, one at a time, and then what
  else the screen shows, such as a description. When you choose something else, the same
  value of that is said.
- , (comma): back through them, to the whole of what is chosen; then nothing stays.
- ' (apostrophe): what the game explains of the thing or the value that
  was said last. It is silent where the game explains nothing.
- [ (left bracket): repeat what was said last; press it again for what was said before that.
- ] (right bracket): forward again.

### Review cursor

The review cursor reads lists that are built from the game's data for the current
screen. The screens of the game no longer need it. Moving the review cursor never
changes the game by itself.

Every review key has two bindings. Use whichever set you prefer.

- Control+Down or F6 / Control+Up or F5: next / previous item.
- Control+Right or F8 / Control+Left or F7: next / previous list (group).
- Control+Home or Shift+F5: refresh the list and go to the first item.
- Control+End or Shift+F6: last item.
- Control+Space or F4: read the current item in detail.
- Control+Enter or F9: activate the item: the same as clicking it with the mouse (for
  example plan a route to a system). The action happens when you
  release Control, so that the game does not see Control as "buy 20". It acts on the
  item you have just read: after any other key, or once it has been activated, read
  the item again first (Control+Space).

In flight, while Control is held, the keys used by these chords (for example Up)
do not act as flight controls.

### Where the game itself uses Control

The commands of the accessibility layer mean the same on every screen. Where the layer
has no command, the game keeps its own "20 at a time": Control plus plus, minus,
Backspace or Delete in trading and hiring, and Control plus B, S, U, I or C in the shops.

## 2. Game keys (unchanged originals)

These are the keys of the controls profile "Classic (Arrow Keys)". Unless you chose a
profile yourself you have "Screen reader (WASD)", where W, A, S and D steer and F12 is
fast forward: Preferences, Controls lists its keys, and E there chooses another.

### What is around you, in flight (added; with the controls profile "Screen reader (WASD)")

- Down / Up arrow: the next thing of the same kind, the nearest first, or the one before it: what it is, how far, and
  in which direction. What comes meanwhile is added at the end.
- Right / Left arrow: another kind: planets where you can land, exits, enemies, other ships, wrecks, asteroids, boxes,
  your own ships, and the stars and worlds where nobody can land.
- Enter: your ship goes to the thing that you went to last and does there what fits: it lands on a planet, jumps to an exit,
  attacks an enemy, boards a wreck, mines an asteroid and picks up what comes out, flies to a star, picks up a box.
  A friend is hailed. One of your own ships gets your orders to the fleet from then on, alone; Enter once more and the
  whole fleet does. With Shift it is added to those that get them, or taken away. One that lies there disabled is boarded
  instead, to get it going again. On anything else Shift+Enter sends the ships that get your orders there, to do what
  fits. For attacking,
  mining, picking up and flying somewhere "Control ship with orders" has to be on, in the preferences, and to shoot
  "Automatic firing" as well. Both are on in a new installation. For mining your ship needs a weapon that takes no
  ammunition, and one of your ships an asteroid scanner. What is missing Enter says.
  When an attack, mining or picking up is done your ship comes to a stop by itself, and you hear when it lies still.
- O: the ships that get your orders, yours among them, fly to the ship that is your target and scan it.

### The state of your ship and of your target, in flight (added; with the same controls profile)

- Period / comma: the next value or the one before it. First what a fight asks: the shields and the hull of your
  target, and of a target that flies along with you also its energy, heat and fuel; then those of your ship. Then energy, heat, fuel with the jumps that are left, your secondary weapons with
  their ammunition, below which hull your ship is disabled, speed, heading, cargo and passengers; what else your
  scanners tell of the target; and last where your ship goes, the system, the date and your credits. After any other
  key but the brackets it begins with the first again, so in a pause the same keys always say the same values.
- Comma before the first value, or as the first key: your target, with how far it is now and in which direction.
- Apostrophe: what the game explains of the value that you heard last.

### Flight

- Up arrow: forward thrust. Left / Right arrows: turn. Down arrow: reverse thrust,
  or, on most ships (no reverse thrusters), turn to face against your motion. Down is
  not a brake: after turning, Up slows you down. To steer by hand is not needed: Enter
  sends your ship to what the arrows say. The period says your speed and heading.
- Shift+Down: stop the ship (autopilot brakes). You hear "Stopped." when it lies still.
- E (hold): auto steer toward your target.
- A: afterburner.
- Tab: fire primary weapons. Q: fire secondary weapon. W: select the next secondary
  weapon; with Shift the one that the period said last beside the others, or no longer. If nothing comes of firing or scanning you hear why, such as that your target
  is out of range.
- L: land. Press again within a second to switch to the next landable planet.
- J: hyperspace jump (hold to let escorts prepare). Shift+J: fleet jump.
- N: select the next ship. Shift+N: cycle through your own escorts.
  R: nearest hostile ship. V: nearest asteroid.
- B: board the selected disabled ship (press again to cycle). T: hail the selected
  ship or planet. S (hold): scan the selected ship.
- D: deploy or recall fighters. C: cloak.
- P: pause. Caps Lock: fast forward. F11: full screen. F3: performance display.
- Plus / minus: zoom.
- Escort groups (each change is spoken):
  - Shift+N: target your next escort. This also selects it alone, so fleet orders then
    go only to that ship.
  - Enter and Shift+Enter in the list "Your ships" choose who gets the orders, and your target stays what it is.
    The semicolon says who gets them, if not all of your ships do.
  - Control+digit: save the selected escorts as that group (with nothing selected, it
    empties the group).
  - Digit (0 to 9): select that group. Fleet orders then go to its ships.
  - Shift+digit: add a group to the selection, or remove it if all its ships are
    selected already.
  - To empty (disband) a group: give the orders to the whole fleet, then Control and the group's digit.
- Fleet orders: F fight my target, G gather around me, H hold position,
  Y toggle hold fire, U toggle escort ammunition use, Z harvest flotsam.
- Shift+G: formation. Each press puts your selected escorts (or all escorts if none are
  selected) into the next of the 14 formations and says its name and shape. After the
  last one, the next press turns formation flying off. Formations only arrange where the
  escorts fly; they do not change speed, shields or weapons.
- M: map. I: player info. Slash (/): message log. F1: help. Escape: main menu.

### Planet

- Up / Down arrows (added): move through the planet's options; Enter selects the
  option.
- T trading, J job board, B bank, P spaceport, S shipyard, O outfitter,
  H hire crew, I player info, M map, D depart, and L back to the planet from trading, the
  bank, hiring or the spaceport. (Only services that exist on
  the planet are offered; Control+F1 tells you which.)

### Trading

- Up / Down: choose a commodity (announced with price, price level, profit per ton and
  amount held). The free space and your credits are behind the period.
- Plus, Enter or Space: buy one ton. Minus, Backspace or Delete: sell one ton.
  Shift x5, Alt x500, Control with Plus or Minus x20.
- U or Shift+B: buy as much as possible. E or Shift+S: sell all commodities.
- F or Shift+O: sell outfits in cargo. N or Shift+M: sell minerals. R: store outfits.

### Job board and missions map

- Up / Down: the next or previous job; after the last one come your own missions: first the stories, which the game offers
  only once, and then the jobs you took. A job is its name, why you cannot take it, the payment, how far it is and how much
  time there is.
- Page Down / Page Up: to your stories and your jobs, and back to those on offer. Home: the first job.
- . and , (period and comma): the description, the payment, the distance, what it takes along, the time, whether it
  lies on your route and with which of your missions it lies together, and where you have to stop on the way. The value
  stays while you go on.
- A: accept. Shift+A: abort the chosen mission of yours.
- Enter: plan the route there, or to the nearest stop on the way.
- Right: behind the job, to its stops and to the planets and exits of the system that it leads to. Left: back out.
- R: the jobs in the order of the value that was said last: payment, distance, or lying together
  with your missions and your route; the best first, the worst first, and by name again.
- V: which jobs come last: those that you cannot take, and those with a deadline.
- F: find a job or mission by its name.
- ' (apostrophe): on a job, the legend of the map.

### Shipyard and outfitter

- Arrow keys: move through the articles. The kind is said when it changes, then the name, how many are
  installed on your ship, in cargo and in storage.
- Page Down / Page Up: the first article of the next kind, or of the one before, with how many there are.
- V: what the shop shows, a list of checkboxes: for sale, installed, in cargo, in storage, too expensive; in the
  shipyard only the last. Enter or Space switches one, Escape closes. At the next visit all are on again.
- . and , (period and comma): what is about the chosen one, one value at a time, the price among them; then the
  credits, and the buttons. When you move to another one, the same value of that is said.
- Tab: go to your own ships and back. The value stays, so Tab alone lays your ship beside the article.
- ' (apostrophe): what the game explains of the value or the button that was said last, and why a ship of yours cannot fly.
- Maps in the outfitter (such as Local Map) are not installed on a ship. Buying one
  adds the systems it covers to your star map, with their planets and trade prices.
- Shipyard: B buy, S sell, U sell but keep the outfits in storage, R rewire a locked ship.
- Outfitter: B buy and install, S sell, I install from cargo or storage,
  U uninstall, C buy into cargo, R move to storage.
- Q: how many at once. That stays, also after Shift, Control or Alt.
- A: choose all ships that are the same as this one. The apostrophe on a button says for which of the chosen ships it works.
- F: search by name. K: park or unpark escorts. Digits: escort groups.
- L, D or Escape: leave.

### Bank

- Up / Down: choose a debt or the new mortgage row. Enter: pay extra or apply.
  A: pay everything you can.

### Hire crew

- H, plus or Space: hire. F, minus, Backspace or Delete: fire. Up / Down go through these
  buttons and those of the planet, and Enter presses the one that was said last.

### Map

The star map is a tree to walk through: groups of places, the places, and what is inside a system. The arrows only look;
Enter changes the route.

- Up / Down: the next or previous place. The groups: your missions, your route, every system, where jobs lead, governments.
- Page Up / Page Down: the previous or next group.
- Right: into the chosen system, to its missions, planets and exits, and from an exit on into the next one. Left: back out.
- Home or Space: your own system.
- Enter: plan the route there; on a planet your ship also lands there. Shift+Enter: the route goes on to there from its end.
- . and , (period and comma): the values of the chosen system: government, danger, reputation, the price of each good, and more.
  The value stays while you go on. ' (apostrophe): the legend of its colours.
- R: the systems in the order of that value: highest first, lowest first, nearest first again.
- W: one route past all your missions, in few days and so that they are done in time. What there is no time for on it is
  left out, and named; a mission that the game offers only once goes before one that comes again.
- E: send your ships to the chosen place; C takes that back.
- Tab or J: another exit as the end of the route (Shift: one jump more). Backspace or Delete: one jump less.
- F: find a system or planet by name.
- P, T, S, O, I: ports, stars, shipyards, outfitters and missions. The chosen system goes along.
- M, D or Escape: close.

The maps of ships (S) and outfits (O):

- Up / Down: the next or previous article. Page Up / Page Down: the previous or next kind.
- Period: where it is for sale, where you mined it and where you keep it, the nearest first; then its values.
- Right: go through those places, Enter plans the route there; Left: back to the articles. Enter on an article plans the route to
  the nearest place where it is for sale, or else where you mined it or keep it.
- Home or Space: no article. Then these places are every shop, and all that you keep. Among the places: your own system, if it is one of them.
- V: list only what is for sale in the chosen system, only what you keep there, or everything. Among the places it does that for the one where you are.
- C: compare. From then on each value is said with that of the article where you pressed C; once more ends it.
- F: find an article by name.

### Conversations and dialogs

- Up / Down: choose a response. Enter or 1 to 9: select it.
- . and , (period and comma): the text, one paragraph at a time, from the first new one on;
  the comma goes back to what was said before.
- Name entry: type, Tab switches first and last name, Enter confirms.
- Dialogs: Enter or Space presses the selected button. Tab, Left and Right choose a
  button. Escape cancels. Mission offers: A accept, D decline. M shows the map.
- Dialogs and name entry, added by the mod: Up / Down go through the text one paragraph at a
  time; Up from the first one says what is typed so far and the selected button.
- In a text field every sign is typed, also the period, the semicolon and the brackets. What
  you type is said, and Backspace says what it deletes.

### Boarding

- Up / Down, Page Up / Page Down, Home / End: choose loot. T: take it.
- Behind the period: the crew, strength and odds of both sides, before you try to capture.
- C: try to capture the ship. During a capture: A attack, D defend. The number that you
  asked for last is said again after each round.
- X or D: leave.

### Player info and ship info

- Up / Down: select ships. Shift extends the selection, and says how many are chosen.
  Control+Shift+Up/Down move ships in the fleet order, and say where the ship stands now.
  Page Up, Page Down, Home, End: further on in the list. R sorts by the value that you heard last,
  and once more the other way round. S or Enter: ship info. The pilot
  (net worth, time played, combat rating, licenses...) is behind the period.
- Logbook (L): Up / Down choose a month or a category (Factions, People...). The period
  reads its entries, a paragraph at a time, each with where it was written.
- While landed: K (or Shift+P) parks or unparks the selected ships, A all ships and C the
  ships in this system. V saves a sorted order. Parked ships stay behind and do not
  follow you.
- Ship info: Left / Right (or P / N): previous / next ship; the value that was said last
  stays. Up / Down: what is aboard, outfits, weapons and cargo, and after the last the ship
  itself again. All about the ship is behind the period. R rename, Shift+P or K park,
  Shift+D disown, L logbook, M map, I back to player info.
- Ship info, in space: C or J jettisons the chosen cargo or outfit, asking how many; with
  nothing chosen, C jettisons all the ship's cargo. While landed, the game keeps all cargo
  in one fleet hold, so each ship shows the same.
- Ship info, while landed: W on a weapon picks it up, and W on another place of the same
  kind swaps them; W on the same place puts it back. Go back to the ship to call it off.
  Note: in space, viewing an escort in ship info selects it for fleet orders.

### Message log and logbook

- Message log: Up older, Down newer, Home oldest, End newest, Page Up and Page Down from day
  to day. I hides the less important ones, C clear.
- Logbook: Up / Down choose a month or category; the period reads the entries. F: show only the entries with a word in
  them, such as the name of a people, to follow one story; F and Enter shows all of them again.

### Main menu, load panel, new pilot, preferences

- Main menu: Up / Down arrows (added) move through the options and Enter selects one.
  The letter keys also work: E enter ship,
  N new pilot, L or M manage pilots, P preferences, G gamerules, Q quit. (In the
  original game Up and Down only changed the speed of the scrolling credits.)
- Manage pilots: Left pilots, Right saved games, Up / Down choose, Enter (added) or L load,
  N new pilot, A add snapshot, D delete pilot, Shift+R delete snapshot, B back.
  Deleting a pilot starts on Cancel; Right goes to OK. No name has to be typed.
- New pilot: Up / Down choose a scenario, Enter start, G gamerules, B back.
- Preferences: C controls, S settings, P plugins, A audio. Up / Down choose, Left / Right change a setting with a number,
  Enter changes (on Controls, then press the new key), X or Delete clears a key
  or puts a setting back to its default,
  N / R change page, B back.
- Plugins page: Up / Down read each plugin's name and whether it is on; the period
  adds its version and description. Enter turns the selected plugin on or off; the game
  applies it the next time it starts, and says so.
- Audio page (added): Up / Down choose a volume, Left / Right change it by 10 percent.
