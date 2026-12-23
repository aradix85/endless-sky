# Features

Everything below uses the game's own data and rules. The mod reads what a sighted
player can see on screen and never decides anything for you.

## Architecture in one paragraph

All output goes through one part (source/layer/Voice), which hands it to NVDA's own
client, remembers it and writes a log. Each game screen has a reader (menus, dialogs, conversations,
planet services, shops, map, missions, information screens, boarding, flight) that
announces the screen when it opens, reacts to the game's own keys, and fills the review
cursor. A flight monitor runs inside the game's main step while the physics thread is
idle, so it can safely read ship positions.

## Speech

- NVDA, in speech and in braille the same.
- A key stops what is being said; everything else waits its turn.
- What was said before ([), and forward again (]).
- Three verbosity levels (Control+F11).
- Announcement when the game window regains focus.

## Every screen

- Opening a screen announces its name, what is selected and its options with their keys
  (taken from the game's interface definitions, so they match exactly what is drawn).
- F2 describes the screen; each further press reads one of its keys, Shift+F2 goes back.
  In the menus, the preferences, the gamerules and on a planet the semicolon says it all at once, the period and
  the comma go through the values one at a time, and the apostrophe says what the game
  explains of what was said last.
- The review cursor lists the screen's items; the default for any screen is the text the
  game draws (from the game's text renderer, not OCR) plus its buttons, so even screens
  without a dedicated reader can be read and their buttons pressed.

## Main menu, pilots, preferences

- Main menu: the pilot and the first option; the arrows go through the others. The period goes
  through the ship, location, credits, date and play time, and then the credits of the game.
- Manage pilots: pilots and saved games by name, and whether a pilot is locked; the period goes
  through name, ship, location, credits, date and play time. The apostrophe says when it was saved.
- New pilot scenarios by name; the period reads the description, and then where and with how much
  money it begins. Name entry with letter-by-letter echo.
- Preferences: controls (with current key and conflicts), settings with their current
  values, plugins, and keyboard volume control on the audio page.
- Gamerules: rules and presets with their values.

## Dialogs and conversations

- Dialog text, text fields (with typing echo), buttons and the selected button.
- Mission offers announce accept and decline keys.
- Conversations: new text is read automatically, followed by the responses; Up and Down
  read each response and say if it is unavailable; Page Up and Page Down re-read
  paragraphs; the review cursor holds the latest text line by line, the whole
  conversation and the responses.
- Mission helper plugins: their pages of mission conditions, written in data-file syntax,
  are put into plain words, one line per condition.
- Hails: the ship or planet's reply is read whenever it changes.

## Planets and services

- Landing says the name of the planet, its description and the first of its services; the
  arrows go through the others. The period goes through the description again, the system, the
  date and your credits.
- Spaceport description and news.
- Trading: price, price level, profit or loss per ton, amount held; each purchase or sale
  says what changed: the amount held, the free space, your credits. A key that does nothing
  says so.
- Bank: each debt with interest, term and payment, crew salaries, your own income, the total
  per day, credit score, what you can borrow, and what a payment changed.
- Hire crew: bunks, required and extra crew, passengers and salaries, of your own ship and of
  the whole fleet, and what hiring or firing changed.
- Job board: available and accepted missions with destination, deadline, cargo,
  passengers, payment, description, and whether you have the space to accept.

## Shipyard and outfitter

- The selected item with price; for outfits also the number installed on the selected
  ship, in cargo and in storage, its category and any license cost.
- The selected ship of yours with free outfit, weapon and engine space.
- Results of buying, selling, installing, uninstalling, storing.
- Review lists: every category of the store, your ships here, and the full
  specifications of the selection (all attributes, energy and heat table, outfits,
  sale value, description).

## Galaxy map

- Selected system: name, government, visited or not, jumps away, direction, missions
  there, planets and their services (only what the map shows you), restrictions.
- Route: jumps, destination, fuel needed against fuel available.
- Review lists: the route, reachable systems nearest first, mission destinations, all
  known systems alphabetically, and the map's own text. Control+Enter plans a route
  exactly as clicking the system does.
- Commodity colouring and planet card selection announced.
- Unexplored systems are never named or described beyond what the map shows.

## Flight

Automatic announcements:
- New target (ship, landing target, asteroid, hyperspace destination) with bearing and
  distance.
- Shields at half, 25 percent and critical; hull at half, 25 percent and critical;
  flagship disabled; low fuel for a jump; entering hyperspace.
- Hostile ships that start attacking you (grouped, rate limited) and incoming guided
  missiles.
- Target in or out of weapons range (with a sound).
- Target disabled or destroyed; your escorts disabled or destroyed.
- Secondary weapon changes and running out of ammunition; pause; fast forward.
- Every game message (landing, jumping, autopilot, scans, fines, hails...) according
  to the verbosity level.

Commands: location, status, target, destination, nearby objects, hostiles, fleet,
missions, cargo, weapons, motion, messages, beacon (see KEYBOARD.md).

Review lists: planets and stations, hostile ships, other ships, disabled ships, your
fleet, minable asteroids, flotsam, hyperspace links, each with live bearing and distance.
Control+Enter selects the object the same way a left click does (planets must be
landable, asteroids need an asteroid scanner, exactly as with the mouse).

Bearings are relative to your ship's nose: "dead ahead", "15 degrees right",
"at 4 o'clock", "directly behind". Ship distances are exact if you have a range
finder (as on the game's display) and rounded otherwise.

Audio cues (synthesised, played through the game's own audio): beacon, shield hit,
hull hit, target in range, end of a list, and aim cues (a tick toward the side to turn,
a chirp when the guns are lined up on an enemy target, leading it).

## Combat, fleet, mining, boarding

- Combat information through Control+T, Control+H, Control+G and automatic alerts.
  The game's "Automatic firing" preference and auto steer (E) are the original aiming
  aids. The mod's aim cues (Control+Shift+B) tell you by sound which way to turn and
  when to fire; the mod does not aim or fire for you.
- Fleet: Control+F lists your ships; the game's fleet keys issue orders and the game's
  messages confirm them; escorts can be selected from the "Your fleet" review list.
- Formations: Shift+G cycles the escort formations; each change is spoken with the
  formation's name and shape, and Control+F says each escort's formation.
- Mining: V selects the nearest asteroid; the "Minable asteroids" list gives the 20
  nearest; collection messages are spoken.
- Boarding: the ship, each item of loot (value, size, whether you can take it and why
  not), capture odds for attacking and defending, and every result message.

## Information screens

- Player info: pilot, credits, net worth, ships with condition; full screen text in the
  review cursor (combat rating, licenses, salaries...).
- Ship info: each ship's condition, cargo and outfit space; review lists of attributes,
  energy and heat, installed outfits and cargo.
- Message log: read message by message with the arrow keys.
- Logbook: selected date or category and its entries.
