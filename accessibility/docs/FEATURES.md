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
- What other ships say to nobody in particular is off, and can be switched on in the preferences.
- Announcement when the game window regains focus.

## Every screen

- Opening a screen announces its name, what is selected and its options with their keys
  (taken from the game's interface definitions, so they match exactly what is drawn).
- Control+F1 says every key that does something at this moment. The semicolon says the screen and what is chosen, the period and the comma go through the values one at a time, and the apostrophe says what the game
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

- Dialogs: the text, what is typed in the field, and the button that Enter presses. A button that becomes available
  while you type, or stops being so, is said.
- Conversations: new text is read automatically, followed by the chosen response; Up and Down
  go through the responses and say if one is unavailable; the period and the comma go through
  the text one paragraph at a time, from the first new one.
- Hails: the ship or planet's reply is read whenever it changes, and the arrows go through what you can do.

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
- Job board: the jobs and your own missions, with why you cannot take one, the payment, how far it is, the time that is
  left, what it takes along, and whether it lies on your route or together with one of your missions; in four
  orders. Your stories stand apart from the jobs you took.

## Shipyard and outfitter

- The articles and your own ships as two lists: the kind, the name, how many are installed, in cargo and in storage.
- Every value that the screen shows of the chosen one, with the price that is really asked; the same value of your own
  ship with one key.
- What buying, selling, installing, uninstalling and storing changes, and why one cannot.

## Star map

- The places as a tree: missions, the route, every system, where jobs lead and governments; inside a system its missions, planets
  and exits. Each with how many jumps away it is, in which direction, and what a mission asks there.
- In words what the map is coloured by: government, danger, reputation, prices, visited; and your ships and stored outfits there.
- The route: where it goes, how many jumps, how far your fuel is enough, and a mission on the way.
- Of every ship and outfit where it is for sale, where you mined it and where you keep it, with the route there; its values, also beside
  those of another one.
- Unexplored systems are never named or described beyond what the map shows.

## Flight

Automatic announcements:
- New target (ship, landing target, asteroid, hyperspace destination) with bearing and
  distance.
- That your ship is hit, and what is left: "Hit, shields 92%"; the shields and the hull again below half, a quarter,
  10 percent and when nothing is left. That it is disabled, burning, ionized and so on, or has too little fuel for a jump.
- What the game shows of the others: a ship that you fight is disabled or destroyed, your target cloaks or jumps away, one of
  your own ships is disabled, cannot jump, or keeps the fleet waiting.
- Ships that start attacking you, those that come shortly after each other together; missiles that are locked on you, with
  how many and where, dangerous ones and nuclear ones by name.
- Why nothing comes of firing or scanning: no weapon or scanner for it, no ammunition, no target, or one that is out of range.
- Secondary weapon changes and running out of ammunition; pause; fast forward.
- On arrival the game pauses where something asks for you, and says what: a mission here, enemies, a ship that a mission
  is about. It also pauses where your ship does not go on by itself. The semicolon says where you are, your route and
  how far the fuel goes along it.
- That an asteroid you mine breaks, and that your ship has stopped. It stops by itself when an order is done: the enemy is
  disabled or gone, or there is nothing more that it can pick up.
- Every message that the game shows (landing, jumping, autopilot, scans, fines, hails...), each time.

The arrows go through what is around you: planets, exits, enemies, other ships, wrecks, asteroids, boxes and your own
ships, each with distance and direction.
The period goes through the state of your target and of your ship, one value at a time, the shields and the hull of both first.

Directions are those of the compass, and a distance has two digits that count: "700 north-east".

## Combat, fleet, mining, boarding

- Combat information through the period and automatic alerts.
  Enter on an enemy gives your ship the game's own order to attack: it flies, aims and
  fires by itself. The key "Fleet: Scan my target", O, sends it to a ship that you chose, to scan its cargo and outfits.
- Fleet: the arrows go through your ships, also those in another system or in the bay of another ship. Of each you hear
  what is not full of its shields, hull and fuel, that it is disabled or cannot jump, what it does on your orders, its
  formation, and where it is. Enter chooses who gets your orders; the game's fleet keys give them, and the game's
  messages confirm them.
- Formations: Shift+G cycles the escort formations; each change is spoken with the
  formation's name and shape.
- Mining: the arrows go through the asteroids that are in sight or within your scanner, and Enter sends your ship to
  mine the one that you heard last and to pick up what comes out. V selects the nearest one within your scanner.
- Boarding: the ship, each item of loot (value, size, whether you can take it and why
  not), capture odds for attacking and defending, and every result message.

## Information screens

- Player info: the ships with their condition, fuel and crew, which one is your flagship,
  disabled or not with you; the pilot (net worth, combat rating, licenses, salaries...)
  behind the period.
- Ship info: every value of a ship, and from ship to ship the same one; its outfits,
  weapons with their place on the ship, and cargo, one by one. Weapons can be moved and
  cargo jettisoned.
- Message log: read message by message with the arrow keys.
- Logbook: selected month or category, and its entries, or only those with a word in them.
