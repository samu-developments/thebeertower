# 19. Drinking games

Pick a drinking game on the stats page (`http://<tower>/stats.htm`), or make your own. The tower plays the game's
sounds through the speaker in the column, blinks the halo in the rule's colour and writes what happened on the page.
Made by the `drink_games` WLED usermod in [`firmware/usermods/drink_games`](../firmware/usermods/drink_games), with
the `tap_pour` usermod's speaker ([sound](11-sound.md)).

## Rules

A game has a name and up to 6 rules. Mix them as you like.

| Rule | What it does | Settings |
|---|---|---|
| Random chance on a pour | Each counted pour has a chance to set it off: its sound plays, the halo blinks, the message shows with the pourer's name. | `%` chance, only for one person (pad name, empty = anyone, `Guest` = pours without a pad), sound, message, colour |
| Sound every so often | Goes off on a timer, e.g. "everyone takes a sip" every minute. Give a range (120 to 600 s) for surprise timing, or the same number twice for a fixed time. The page counts down to the next one. | from / to seconds (5 s at least), sound, message, colour |
| Pour exactly x ml | Every pour is checked against a target. The leeway is the ± ml you set, but never less than 10% of the target either way (200 ml: 180 to 220 counts as a hit). A hit plays the hit sound and blinks the halo in the rule's colour, a miss plays the miss sound and blinks red. Hits, tries and the closest pour are kept per person while the game runs. The message names the target, e.g. "Guest poured 50 ml, target 200±20 (-150)". | ml, ± ml, hit sound, miss sound, message on a miss, colour |

The pour amount comes from `tap_pour` (weighed by the scale when it has one, else timed), and the person from the
[glass pads](17-glass-pads.md). Pour rules go off once the pour is counted, a few seconds after the tap closes.

Starter games made on first boot: **Sip every minute**, **Surprise sips** (every 2 to 10 minutes), **Tap roulette**
(1 in 6 pours: down your glass) and **Perfect 200 ml** (±15 ml).

## On the page

- The game buttons pick the game (or **No game**). Anyone can pick one; no PIN needed.
- Under them: which game is on, a countdown to the next timer, what happened (newest first) and the pour scores.
- **Make a new game / Edit**: name, then add rules with the three buttons. **Save and play** (saving a game also starts it,
  so the game you just edited is the one that scores), **Delete game** and
  **Upload** need WLED's settings PIN unlocked.
- **Add a sound** uploads a WAV straight to the tower. Sound fields suggest the WAV files already on it.

## Sounds

WAV files in WLED's file system, PCM 8 or 16 bit, mono or stereo, file names up to 19 characters plus `.wav`.
Starters in [`firmware/sounds`](../firmware/sounds), all generated, 16 kHz 8 bit (small):

| File | Used by |
|---|---|
| `sip.wav` | timer games |
| `boom.wav` | Tap roulette |
| `win.wav`, `fail.wav` | Perfect pour hit and miss |
| `startup.wav` | played when the tower is switched on (`tap_pour` → `startSound`) |
| `low.wav` | beer running low (`beer_level` → `lowSound`) |
| `full.wav` | refilled to full (`beer_level` → `fullSound`) |

Upload them at `http://<tower>/edit` or with **Add a sound** on the stats page. A missing file plays nothing for a
game rule (the halo still blinks).

## API

| Call | What it does |
|---|---|
| `GET /api/games` | `games` (each `{id, name, rules}`), `active` id, `nextS` (seconds to the next timer), `events` (`{t, text}`, newest first), `scores` (`{who, hits, tries, best}`), `sounds` (WAV files on flash) |
| `POST /api/games` `action=select&id=..` | Starts a game (empty id = none). Clears the scores. |
| `POST /api/games` `action=save&game=<json>` | Adds or replaces a game and makes it the active one: `{id, name, rules: [{type: chance\|timer\|target, ...}]}`. Empty id = new. PIN. |
| `POST /api/games` `action=delete&id=..` | Deletes a game. PIN. |
| `POST /api/games` `action=scores` | Clears the scores. |

Games are kept in `/games.json`. Settings (Config → Usermods → DrinkGames): `enabled`, `flashMs` (how long the
halo blinks).

## Not tried yet

Compiles in the beer tower build, but not run on the tower. The halo blink is drawn over the halo like the pad
greeting and the beer gauge, so whichever usermod draws last wins if two happen at once.
