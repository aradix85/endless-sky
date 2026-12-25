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

- F2: describe the current screen and the selected item, and say how many keys it has.
  Press F2 again to hear the keys one at a time ("3 of 12: B buys the selected ship").
  After the last key, F2 starts again from the description.
- Shift+F2: go back to the previous key.
- ; (semicolon): in the menus, the preferences, the gamerules, on a planet, in the shops, the player and ship info, the logbook, the message log, at boarding, in dialogs, hails and conversations, in
  place of F2: the screen, what is chosen, and what you can do there. A dialog says its text again.
- . (period): on the same screens, the values of what is chosen, one at a time, and then what
  else the screen shows, such as a description. When you choose something else, the same
  value of that is said.
- , (comma): back through them, to the whole of what is chosen; then nothing stays.
- ' (apostrophe): on the same screens, what the game explains of the thing or the value that
  was said last. It is silent where the game explains nothing.
- [ (left bracket): repeat what was said last; press it again for what was said before that.
- ] (right bracket): forward again.
- Control+F11: verbosity: minimal (alerts and important events only), normal, verbose
  (all game messages including chatter).
- Control+F10: audio cues on or off (beacon and damage sounds).
- Control+P: pause on arrival on or off. When on (the default), the game pauses each time
  you arrive in a new system; P continues.
- Control+F9: ship chatter on or off (messages from other ships; they stay in the message log).
- Control+Shift+P: stop at mission systems on or off (on by default). On a route, when
  you arrive in a system with one of your mission planets, a three-note chime plays at
  once and the jump autopilot stops, so the ship does not jump past it. The arrival
  hint then says "Mission stop" and what to do: L to land, or J to go on with the route.
  Off: the chime still plays but the autopilot goes on.
- Control+Shift+O: motion announcements on or off. When on (the default), the compass
  direction is spoken while you turn with Left, Right or Down, the exact heading when you
  let go, "Full speed" when the ship reaches its top speed and "Stopped" when it stops.

F2 is an unmodified key. If you bind F2 to a game command in Preferences, the game
command wins and the accessibility help is disabled (you are told about this when the
game starts). Change the help key in "accessibility keys.txt" in that case.

### Information

- Control+L: location: system, government, date, planet you are landed on, or the
  nearest object with its bearing and distance.
- Control+S: flagship status, short: shields, hull, fuel (number of jumps), energy,
  heat and speed. Crew only when it is too low. The ship's name is in Control+F.
- Control+T: current target: name, type, government, attitude, bearing, distance,
  shields and hull, and every value the game's own target display shows (crew, energy,
  fuel, heat and weapon ranges only if you have the scanners the game requires),
  closing speed, whether it is in your weapons range, and whether it can be boarded.
- Control+Shift+S: storage. Says how many outfits you have stored and on how many
  planets (nearest first), and how many ships are parked or waiting in other systems.
  Control+Down then reads the parked and waiting ships (name, model, where, how many
  jumps away), then each planet's stored outfits, nearest planet first. Works landed and
  in space. In the outfitter map (M, then O), choosing an outfit also names the planets
  where you have it in storage; in the shipyard map (S), where you have one parked.
- Control+Shift+R: reputations. Says how many governments are hostile, friendly and
  neutral to you, and loads the list into the review: Control+Down reads each
  government with its reputation number, hostile ones first (lowest first), then
  friendly (highest first), then neutral. It lists the governments of every system you
  have seen on the map and of the planets in them. Works landed and in space.
- Control+D: destination: landing target, planned route with your progress ("Route to
  Sol: 2 of 5 jumps done, 3 left") and the next mission stop on it ("next mission stop:
  Relic in Sirius, in 4 jumps"), next jump and its direction, fuel needed for the
  rest of the route. Works for any route planned on the map, with or without missions.
  On arrival in each system the progress is spoken too, and "End of your route" when
  you reach the last system.
- Control+F: your fleet (condition, position and formation of each ship), and other
  friendly ships in sight.
- Control+M: your active missions. Press again for the next mission.
- Control+K: credits, cargo, passengers and free bunks.
- Control+G: weapons, ammunition, selected secondary weapon, weapon ranges, energy,
  heat and turret mode.
- Control+O: speed first ("speed 120 of 369", "full speed" or "stopped"), then the
  direction of movement compared with where the nose points (forward, backward,
  drifting left or right) and the compass direction of travel, then where the ship
  faces: compass direction and heading in degrees (0 is north, 90 east).
- Control+B: audio beacon on or off. The beacon pings from the direction of your
  target ship, landing target, asteroid or hyperspace destination. It is panned left
  or right relative to your ship's nose, and its pitch is high when the object is
  ahead and low when it is behind. It pings faster when you are close or lined up.
- Control+Shift+B: aim cues on or off (on by default; they need audio cues on). With an
  enemy ship targeted within about one and a half times your gun range, a short tick
  sounds from the side you must turn toward, faster as you line up, and a bright
  two-note chirp sounds while your forward guns are lined up, leading a moving target.
  Fire on the chirp. While aim cues are playing, the beacon is quiet for that target.

### Review cursor

The review cursor reads lists that are built from the game's data for the current
screen: systems on the map, missions and so on. Moving the review cursor never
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

In flight, while Control is held, the keys used by these chords (for example Up or L)
do not act as flight controls, so Control+L never makes you land.

### Where the game itself uses Control

The commands of the accessibility layer mean the same on every screen, so Control+S
in a shop says the status of your ship and sells nothing. Where the layer has no
command, the game keeps its own "20 at a time": Control plus plus, minus, Backspace or
Delete in trading and hiring, and Control plus U, I or C in the shops.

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
  A friend is hailed, and one of your own ships gets your orders to the fleet from then on. For attacking,
  mining, picking up and flying somewhere "Control ship with orders" has to be on, in the preferences, and to shoot
  "Automatic firing" as well. Both are on in a new installation. For mining your ship needs a weapon that takes no
  ammunition, and one of your ships an asteroid scanner. What is missing Enter says.

### Flight

- Up arrow: forward thrust. Left / Right arrows: turn. Down arrow: reverse thrust,
  or, on most ships (no reverse thrusters), turn to face against your motion. Down is
  not a brake: after turning, Up slows you down. The mod explains this the first time.
- Shift+Down: stop the ship (autopilot brakes).
- E (hold): auto steer toward your target.
- A: afterburner.
- Tab: fire primary weapons. Q: fire secondary weapon. W: select the next secondary
  weapon.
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
    go only to that ship. Control+Shift+A clears the selection again.
  - Control+Shift+N (mod key): add the escort you targeted to the selection, or remove
    it if it is already there. Repeat Shift+N and Control+Shift+N to select several.
  - Control+digit: save the selected escorts as that group (with nothing selected, it
    empties the group).
  - Digit (0 to 9): select that group. Fleet orders then go to its ships.
  - Shift+digit: add a group to the selection, or remove it if all its ships are
    selected already.
  - Control+Shift+A (mod key): select no escorts, so orders go to the whole fleet.
  - To empty (disband) a group: Control+Shift+A, then Control and the group's digit.
  - Control+F says which groups each ship is in and which ships are selected.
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
  the planet are offered; the semicolon tells you which.)

### Trading

- Up / Down: choose a commodity (announced with price, price level, profit per ton and
  amount held). The free space and your credits are behind the period.
- Plus, Enter or Space: buy one ton. Minus, Backspace or Delete: sell one ton.
  Shift x5, Alt x500, Control with Plus or Minus x20.
- U or Shift+B: buy as much as possible. E or Shift+S: sell all commodities.
- F or Shift+O: sell outfits in cargo. N or Shift+M: sell minerals. R: store outfits.

### Job board and missions map

- Left arrow: available jobs. Right arrow: your accepted missions.
- Up / Down: choose a mission (announced with destination, deadline, cargo,
  passengers, payment and description).
- A: accept. Shift+A: abort the selected accepted mission.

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
- F: search by name. K: park or unpark escorts. Digits: escort groups.
- L, D or Escape: leave.

### Bank

- Up / Down: choose a debt or the new mortgage row. Enter: pay extra or apply.
  A: pay everything you can.

### Hire crew

- H, plus or Space: hire. F, minus, Backspace or Delete: fire. Up / Down go through these
  buttons and those of the planet, and Enter presses the one that was said last.

### Map

- Left / Right: choose a destination. Your mission destinations come first, then the
  systems you can reach, nearest first. The list does not wrap around: at the ends you
  hear "First destination" or "Last destination".
- Enter: plan the route to the chosen destination. Then close the map (M) and press J.

- Tab or J: add the next hyperspace link to the route (Shift extends the route).
  Backspace or Delete: remove the last jump.
- F: find a system or planet by name (a text dialog; letters are echoed as you type).
- Up / Down: choose a trade good (Food, Clothing, Medical...). You hear its price here.
  After that, Left and Right also say its price in each system you know, to find where
  to buy cheap and sell high. (With a planet card selected, Up / Down move between the
  planets instead.)
- Map cursor (mod keys): Shift+Left / Right / Up / Down move a cursor from system to
  system along the hyperspace links, in that direction (Up is north). Each system is
  read with its government, prices, planets and their services, its place on your
  route, and its links with their directions. Shift+Home puts the cursor back on your
  system. Page Up / Page Down move it along your planned route. Enter plans a route to
  the system under the cursor; Shift+Enter adds it as one more stop. Left / Right go
  back to the destination list.
- Mission destinations come first in the Left / Right list, nearest first. One that
  lies on the way to another mission's system says so ("on the way to Sirius").
- Shift+Enter (mod key): add the chosen destination as one more stop after the end of
  the planned route (the game's waypoints). The route and its stops are read, for
  example "Route with 2 stops: Arcturus, then Menkent. 3 jumps...". Enter on its own
  plans a new route to one system, as before.
- W (mod key): plan one route through all your mission destinations, each time on to
  the nearest one not visited yet. Destinations with no known route are named.
- R (mod key, after choosing a trade good): sort the destinations by its price. First
  press: cheapest first; second: most expensive first; third: back to nearest first.
  Sorted by price, Left and Right go only through systems whose price you know (visited
  or mapped, with a market), with equal prices nearest first. Choosing another trade
  good keeps the sort order and sorts by the new good.
- C: send escorts to the selected system.
- P, T, S, O, I: ports, stars, shipyards, outfitters and missions modes.
- In the outfitter (O) and shipyard (S) maps: Up / Down choose an outfit or ship model
  and say its price and the known systems that sell it, nearest first (and where you
  have one stored or parked). Left / Right then go only through the systems that sell
  it and that you can plan a route to, nearest first; Enter plans the route there. R
  switches between nearest first and farthest first.
- M, D or Escape: close.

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
  Page Up, Page Down, Home, End: further on in the list. S or Enter: ship info. The pilot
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
- Logbook: Up / Down choose a month or category; the period reads the entries.

### Main menu, load panel, new pilot, preferences

- Main menu: Up / Down arrows (added) move through the options and Enter selects one.
  The letter keys also work: E enter ship,
  N new pilot, L or M manage pilots, P preferences, G gamerules, Q quit. (In the
  original game Up and Down only changed the speed of the scrolling credits.)
- Manage pilots: Left pilots, Right saved games, Up / Down choose, Enter (added) or L load,
  N new pilot, A add snapshot, D delete pilot, Shift+R delete snapshot, B back.
  Deleting a pilot starts on Cancel; Right goes to OK. No name has to be typed.
- New pilot: Up / Down choose a scenario, Enter start, G gamerules, B back.
- Preferences: C controls, S settings, P plugins, A audio. Up / Down choose,
  Enter changes (on Controls, then press the new key), X or Delete clears a key
  or puts a setting back to its default,
  N / R change page, B back.
- Plugins page: Up / Down read each plugin's name and whether it is on; the period
  adds its version and description. Enter turns the selected plugin on or off; the game
  applies it the next time it starts, and says so.
- Audio page (added): Up / Down choose a volume, Left / Right change it by 10 percent.
