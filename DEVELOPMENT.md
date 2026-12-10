# Alaska development plan

A gtkmm-3 **Klondike** for LCOS. The game is Windows 3.1 Solitaire.

Display name: **Alaska**  
Binary / repo / package: `alaska`  
APP_ID: `org.gmgauthier.Alaska`  
License: The Unlicense (`UNLICENSE`)  
Intended repos: https://gitea.scriptorium/gmgauthier/alaska (origin), https://github.com/gmgauthier/alaska

## Status (2026-12-10)

**0.3.0** publishes M3: Deck, the twelve backs, the four timed motions, outline dragging, the bounce, the keyboard, and the remembered window. Closing the window no longer warns about a missing accessibility bus. `v0.2.0` remains M2. `v0.1.0` remains the playable window. `v1.0.0` is the finished game, the M4 tag. The suite copy is [../PRODUCT-BACKLOG.md](../PRODUCT-BACKLOG.md).

The rules below are the Windows 3.1 game. The award table, the pass penalties, the Vegas ante, and the Options behaviour come from that game’s help. The face-up award, the 2-point clock, and the `700000 / seconds` bonus are the same game’s scoring as described with that help. A later program’s extra undo penalty stays out.

## 1. Locked decisions

| Decision | Choice |
|---|---|
| Product | Original. The window is Windows 3.1 Solitaire |
| Name | Alaska. Binary `alaska` |
| Toolkit | C++17, gtkmm-3.0, GTK3 CSS, Meson (`warning_level=2`) |
| Look | One decorated window. Felt table drawn by Cairo. Clearlooks-Phenix draws the menus and dialogs. The window manager draws the title bar |
| Cards | Original faces. Twelve backs. Back 0 is the LCOS mark in brilliant blue `#0037E6`. The other backs are original. Four backs animate, and only while Timed game is on |
| Play | Klondike as section 5. Draw One or Draw Three. One undo |
| Score | Standard, Vegas, or None. Section 6 |
| Files | No saved game. Config `~/.config/alaska/alaska.ini` |
| Init | No systemd |
| Network | None |
| License | The Unlicense |
| Versioning | Semantic (`MAJOR.MINOR.PATCH`). When source exists, `meson.build` is the source of truth. The Debian changelog and git tag `vX.Y.Z` match it. See **Process** |

## 2. Place in the suite

Alaska is a guest beside Kablamo!. Each game is its own repository.

The ISO already includes AisleRiot, and AisleRiot deals Klondike. Alaska is the Windows 3.1 Solitaire window. AisleRiot stays the ISO game. Study its Klondike if a rule is unclear, then write the rule here. AisleRiot is GPL. The house license is the Unlicense. Alaska does not link it, ship its card art, or shell out to it.

Kablamo! is Minesweeper. Alaska does not absorb it, and it does not grow a second solitaire (Spider, FreeCell, or a golf).

Sideboard learns this app when a `.deb` exists. `sideboard.ini` in this repo is the display name `Alaska`. A catalog change is a Sideboard change, made after M4, and only when asked.

## 3. House rules

- Devuan Excalibur / LCOS, XLibre, XFCE, Clearlooks-Phenix
- No systemd, no PackageKit, no custom title bar, no daemon, no online account, no AI
- Local ini only
- Borrow the LCOS palette for chrome. The table is green felt. The LCOS mark is back 0 only. The window icon and About stay clear of it
- Card faces, and the backs after back 0, are drawn for Alaska. Susan Kare’s Solitaire drawings stay in Windows
- Ship `.deb`, source tarball, and AppImage at M4
- Tests headless and offline. Lint covers `src/` only

## 4. Window

The title is `Alaska`. The first launch fits seven columns on the felt, and it is not maximized. The window remembers its size and position.

```
+------------------------------------------------------------------+
| Game   Help                                                      |
+------------------------------------------------------------------+
| [stock] [waste]                     [♥] [♦] [♣] [♠]             |
|                                                                  |
| [1]  [2]  [3]  [4]  [5]  [6]  [7]                                |
+------------------------------------------------------------------+
| Score: 0                                            Time: 0      |
+------------------------------------------------------------------+
```

Cards keep one size. Face-up tableau cards overlap from the top. The overlap tightens so a column fits the window, and the top index of each overlapped card stays visible. An empty slot is a card-shaped frame. An empty stock shows a round recycle mark.

The felt is drawn. Menus, the status bar, and the dialogs are GTK.

### Menus

**Game.** **Help.** Mnemonics: **G**ame, **H**elp. A dialog item ends with `…`.

| Item | What it does |
|---|---|
| Deal | Shuffle and deal section 5. Clears undo |
| Undo | Reverses the one stored action. Gray when there is nothing to reverse |
| Deck… | Pick one of the twelve backs. The back changes immediately. The game continues |
| Options… | Section 7 |
| Exit | Leave the program |

| Item | Keys | What it does |
|---|---|---|
| Rules… | F1 | Moves and scoring, in a dialog. Close |
| About Alaska | | Name, version, one sentence, the Unlicense, Close |

Deal and Undo have no accelerator. Alt+F4 is the window manager. F1 opens Rules. The Help menu is this pair. It is not a WinHelp file, and it has no Search.

### Keyboard

The pointer is the primary play. The keyboard from the 3.1 help also works, once M3 lands.

Tab moves among the stock, the waste, the seven columns, and the four foundations. Left and Right move between piles. On a tableau column, Up moves the selection down the face-up run, toward the buried card. Enter or Space picks up the selection, or drops it on the selected pile. A second Enter or Space on the same card cancels the carry. From the stock, Tab moves the carry toward the foundations and the columns.

A draw is Enter or Space on the stock. A recycle is Enter or Space on the empty stock.

## 5. Rules of play

One standard deck. Four suits. Ranks ace through king. Hearts and diamonds are red. Clubs and spades are black.

**Deal.** Seven columns. Column *n* (counting from 1) receives *n* cards. The last card of each column is face up. The other tableau cards are face down. The remaining 24 cards are the stock, face down. The waste is empty. The four foundations are empty.

**Tableau.** Build down by rank, alternating colour. A face-up run may be picked up from any card in that run, and the cards above it move with it. An empty column takes a king, or a run that starts with a king.

**Foundation.** Build up by suit from ace to king, one card at a time. The slots run hearts, diamonds, clubs, spades from left to right. An empty slot takes the ace of that suit. A run never moves onto a foundation as a group.

**Waste.** The top waste card is the only waste card that can move.

**Draw.** A click on the stock turns cards onto the waste. Draw One turns one card face up. Draw Three turns three, or fewer when the stock has fewer than three. Draw Three shows that group fanned, and only the top card can move. Playing it uncovers the next card of the group. The previous group stays covered. Those cards remain in the waste for a later recycle. When the last card of the visible group is played and cards remain underneath, that next card shows by itself. The waste looks empty only when no cards are left in it.

**Recycle.** A click on the empty stock turns the waste back into the stock. Order is preserved, so the next pass deals the same sequence. Section 6 says when that click scores, and when Vegas ignores it. An empty stock and an empty waste does nothing.

**Double-click.** A double-click sends that card to a foundation when the move is legal. It is the same move as a drag, including score and undo.

**Drag.** Dropping on a legal pile plays the card or the run. Dropping elsewhere puts it back. Outline dragging, when on, draws the outline of the carry and marks a legal target. When off, the card faces follow the pointer.

**Modifier draw.** Holding Ctrl, Alt, and Shift while clicking the stock deals one card when the game is Draw Three. There is no menu for this.

**Win.** The game is won when each foundation holds thirteen cards. The clock stops. Undo clears. The cards then bounce off the foundations and down the felt. Deal starts a new game and stops the animation. A click on the felt does the same.

**Undo.** One slot. It remembers the last draw, the last recycle, or the last move, and the score from before that action. Undo restores both. A second Undo puts that action back. Deal, a new game from Options, and a win clear the slot. Turning a tableau card face up is part of the move that uncovered it.

## 6. Scoring

Options chooses Standard, Vegas, or None. Confirming a change of scoring deals a new game.

The status bar shows score and time. Scoring None leaves the score blank. Timed game off leaves the time blank. Hiding the status bar hides both. Standard score is a number. Vegas score is a dollar figure and may be negative (`-$52`). Time is elapsed seconds.

The clock starts at the first draw or move, not at the deal. It ticks one second at a time. At each multiple of 10 on that clock, Standard loses 2 points. The score stops at 0 rather than going negative.

### Standard

A new game starts at 0. Subtractions stop at 0. Undo restores the saved score, so a later reverse does not recompute the floor.

| Award | For |
|---|---|
| 10 | A card moved to a foundation, from the waste or from the tableau |
| 5 | A card moved from the waste to the tableau |
| 5 | A tableau card turned face up |
| −15 | A card moved from a foundation back to the tableau |
| −20 | A recycle after three completed passes, Draw Three |
| −100 | A recycle after one completed pass, Draw One |
| −2 | Each 10 seconds on the clock, and only while Timed game is on |

A pass is one trip that empties the stock. The deal begins pass 1. The opening pass is free in both draw modes.

Draw Three: the recycle that starts pass 4, and each recycle after it, costs 20. The first two recycles are free.

Draw One: every recycle costs 100.

A recycle of an empty waste costs nothing and is not a pass. Tableau-to-tableau moves score nothing by themselves. A waste card moved straight to a foundation scores 10, and it does not also score the 5.

**Timed bonus.** When the game is won, Timed game is on, and scoring is Standard, add `700000 / seconds` using integer division. A win while the clock still reads 0 adds nothing. Vegas and None have no bonus. The clock does not run during the bounce.

### Vegas

The ante is $52. A new game with Keep score off starts at `-$52`. Keep score on subtracts another $52 from the running total. Leaving Vegas, by confirming None or Standard, drops the remembered total. The next Vegas game starts at `-$52` again. That is the reset: there is no separate reset command.

| Award | For |
|---|---|
| $5 | A card moved to a foundation |
| −$5 | A card moved from a foundation back to the tableau |

There is no clock penalty and no win bonus. A foundation reversal does not push a single game below `-$52`. A remembered total from earlier games is left alone by that floor: the reversal only removes the $5 for that card.

**Passes.** Draw Three allows three passes: the deal and two recycles. A further click on the empty stock does nothing. Draw One allows the deal only. The empty-stock click does nothing. A refused click does not change the waste, the score, the undo slot, or the pass count. Scoring None recycles without a limit and without points.

## 7. Options, deck, and saved settings

**Options.**

```
Draw
 ( ) One    (•) Three

Scoring
 (•) Standard   ( ) Vegas   ( ) None
 [ ] Keep score

[•] Timed game
[•] Status bar
[ ] Outline dragging

 OK     Cancel
```

Keep score is sensitive only while Vegas is selected.

Confirming a change of Draw, Timed game, or Scoring deals a new game. Confirming a change of Status bar, Keep score, or Outline dragging leaves the cards where they are. Cancel leaves the game and the settings.

**Defaults.** Draw Three. Standard. Timed game on. Status bar on. Outline dragging off. Keep score off. Back 0.

**Deck.** Twelve backs in a grid. The chosen back is marked. OK applies it to every face-down card, including a card already on the table. Cancel leaves the previous back.

**Back 0.** `brand/backs/lcos.png`. The LCOS mark, white, centered on brilliant blue `#0037E6`. That blue starts from the neon in `LCOS-wallpaper1.jpg` and is darkened and pulled toward pure blue. The card is 500×700, a poker proportion, with an ice outer line and a deep inner line.

| Back | Drawing | Motion |
|---|---|---|
| 0 | LCOS seal on `#0037E6` | Still |
| 1 | Ice lattice | Still |
| 2 | Salmon | Still |
| 3 | Birch | Still |
| 4 | Compass | Still |
| 5 | Peaks | Still |
| 6 | Lantern | Still |
| 7 | Spruce | Still |
| 8 | Ranger, a figure with a lamp and an arm | Parts move, continuous |
| 9 | Aurora over a night ridge | The ribbon moves, continuous |
| 10 | Denali | A puff of snow and a raven, two seconds, every 30 seconds |
| 11 | A hand of cards | The center card turns over, one and a half seconds, every 15 seconds |

Four backs animate, and only while Timed game is on, and only on a face-down card that is sitting still:

| Back | Motion | Cadence |
|---|---|---|
| A figure with moving parts | Parts move | Continuous |
| A night scene | A small motion in the scene | Continuous |
| A landscape | One short gag | Every 30 seconds |
| A hand of cards | One short gag | Every 15 seconds |

The other eight backs are still pictures. The drawings are Alaska’s. The cadences match the 3.1 timed backs.

**Ini.** `~/.config/alaska/alaska.ini`

```
[alaska]
draw=3
scoring=standard
timed=true
status_bar=true
keep_score=false
outline_dragging=false
back=0
vegas_score=
width=
height=
x=
y=
```

`scoring` is `standard`, `vegas`, or `none`. `back` is 0 through 11. `vegas_score` is the remembered total while Keep score is on, and empty otherwise. `width` and `height` are the window size, and `x` and `y` are its position. Empty means the default 760×540 and the window manager's placement. A missing file is the defaults. A broken value falls back to the default for that key. Size counts only when both width and height are usable. Position counts only when both x and y are usable.

## 8. Architecture

`Game` holds the deck, the seven columns, the stock, the waste, the four foundations, the score, the pass count, and the one undo slot. It knows nothing about GTK. Moves, draws, recycles, and scoring are functions on `Game`. Tests drive `Game` directly.

`Table` is one `Gtk::DrawingArea`. It hit-tests, drags, and paints. It is not 52 buttons.

`Clock` is a one-second tick owned by the window. It starts when `Game` reports the first action, and it stops on a win or a deal.

Card faces and backs are Cairo drawings in the source tree, installed under the data directory. There is no deck bitmap taken from Windows.

Theme: if `GTK_THEME` is already set, leave it. Otherwise Clearlooks-Phenix, then Clearlooks, then Adwaita:light. Force the X11 backend when `GDK_BACKEND` is unset, the same way Kablamo! does.

## 9. Milestones

### M0 — Window

Scaffold. Meson, `scripts/lint.sh`, the desktop file, the felt, seven columns, stock, waste, four foundations, status bar, Game and Help. About and a Rules dialog with the sentences from sections 5 and 6. Deal redraws the empty frames. Clicks do nothing to a game yet.

### M1 — Playable

In tree. `Game` deals, draws, recycles, and moves, including double-click and the one undo slot. Draw Three is the hardcoded deal until Options exists. The waste fans three. A legal drag plays. An illegal drop puts the cards back. A win is detected and the table stops accepting moves. Headless tests cover the deal, a legal run, a king onto an empty column, a refused non-king, draw three, a recycle, undo of a move, and undo of a draw.

### M2 — Scoring and options

In tree. The Options dialog, `~/.config/alaska/alaska.ini`, Standard, Vegas, and None, the clock, the status bar, Keep score, and the pass rules in section 6. Tests cover each award, the standard floor at 0, the Draw Three penalty on the recycle into pass 4, the Draw One penalty on every recycle, the Vegas three-pass and one-pass stops, a refused Vegas click, the ante, Keep score across two deals, and a saved Vegas total. Changing Draw, Timed game, or Scoring deals again.

### M3 — Table finish

In tree. The Deck dialog and backs 1–11. Back 0 stays `brand/backs/lcos.png`. Ranger and the aurora move while Timed game is on. Denali and the hand of cards each play one short gag on their timer, and only while Timed game is on. Outline dragging draws the carry and marks a legal pile. A win bounces the cards down the felt, and the clock stays stopped. Tab, the arrows, and Enter or Space play the hand in section 4. The Ctrl+Alt+Shift draw was already in the playable window. The window writes `width`, `height`, `x`, and `y`.

### M4 — Package

`debian/`, `scripts/release.sh`, and `INSTALL.md` ship with 0.1.0 so the playable window has a `.deb`, a source tarball, and an AppImage. 0.2.0 is the M2 release. 0.3.0 is the M3 release. The finished tag is `v1.0.0`. README already carries **Vended by Grok Build**.

## 10. Parked

These are later Windows Solitaire features, or other solitaires. They are not 1.0.

- Right-click sending a card to a foundation
- Auto-finish when every tableau card is face up
- A win count or a best score
- Saving a half-played game
- A choice of face style, or a choice of felt colour
- An undo list longer than one action
- Sound
- Spider, FreeCell, or any second game
- A menu item for the modifier draw

## 11. Traps

- Fifty-two `Gtk::Button`s, or one button per pile
- Copying Microsoft’s card bitmaps, or Kare’s robot, castle, beach, and sleeve
- Linking AisleRiot, or reading `cards.dll`
- A custom title bar
- Setting `GTK_THEME` when it is already set
- The LCOS mark on the window icon or About. It is back 0
- A Standard score below 0
- Charging a recycle of an empty waste
- Counting a refused Vegas click as a pass
- Subtracting points for Undo itself
- A 30-second gate on the win bonus
- Starting the clock at deal, before a draw or a move

## Process

Do not commit to `master`. Every change lands through a pull request.

### Branches

- `feature/<short-name>` — new user-visible work
- `fix/<short-name>` — bugs, packaging nits, regressions

Open a pull request into `master`. Merge only after review.

### Gates

A pull request must pass **lint** before merge. CI runs `./scripts/lint.sh` (no `--fix`). Locally:

- `./scripts/lint.sh --fix` — clang-format rewrites `src/`
- `./scripts/lint.sh` — SPDX headers, no tabs, clang-format `--dry-run --Werror`, cppcheck (`warning`) on `src/`
- `meson compile` with this tree’s `warning_level=2` is clean

Do not pass `--fix` in CI. Do not merge a red PR.

**Tests** are part of the gate (`meson test -C build`). Each phase has a headless program, and it does not open a window:

| Program | Phase | What it locks |
|---|---|---|
| `tests/test_m0_layout.cpp` | M0 | Seven columns, four foundations, stock left of the waste, card size, the 760-wide numbers |
| `tests/test_m1_play.cpp` | M1 | Deal shape, a legal run, a king on an empty column, a refused non-king, draw three, recycle order, undo of a move, undo of a draw, double-click, a win that stops play, uncovering the card under a finished waste fan, undo of that uncover, a later draw covering it, and a recycle that returns the buried cards |
| `tests/test_m2_score.cpp` | M2 | Each award, the standard floor at 0, the Draw Three penalty on the recycle into pass 4, the Draw One penalty on every recycle, the Vegas pass stops, a refused Vegas click, the ante, Keep score, a saved Vegas total, options applied without an immediate deal, the clock, the timed bonus |
| `tests/test_m2_settings.cpp` | M2 | `alaska.ini` round trip, including None, broken values falling back per key, a partial file, a missing file, and the window size and position |
| `tests/test_m3_options.cpp` | M3 | Ctrl+Alt+Shift draws one, a back change does not redeal, backs clamp to 0–11, outline / status / keep do not redeal |
| `tests/test_m3_finish.cpp` | M3 | Which backs move, the gag timing, the bounce leaving the foundations and resting, and `can_move` leaving the hand untouched |
| `tests/test_m4_tree.cpp` | M4 | `VERSION` matches this tree, and the files already in it (including back 0). `debian/changelog` is checked only once that file exists |

M0 still wants a look at the window. The M4 program passes before the packaging files exist.

### Semantic versioning

Every **shipped** pull request — merged to `master` and tagged as a release — bumps the version. `meson.build` is the source of truth. Keep these in lockstep in the same PR:

- `meson.build` `version:`
- `debian/changelog` (new stanza)
- git tag `vMAJOR.MINOR.PATCH` after merge

Then `./scripts/release.sh` produces `.deb`, tarball, and AppImage.

| Bump | When |
|---|---|
| **PATCH** (`x.y.Z`) | Bug fix or packaging. No new user-facing feature. |
| **MINOR** (`x.Y.0`) | New backward-compatible feature. |
| **MAJOR** (`X.0.0`) | Breaking change: dropped ini keys, or removed play the release already taught. |

`v0.1.0` is the playable window (M0 and M1). `v0.2.0` is M2. `v0.3.0` is M3. `v1.0.0` is the finished game. While a version is `0.y.z`, a shipped patch or feature still bumps PATCH or MINOR this way. The Debian revision (`-1`, `-2`) is only for rebuilding the same upstream version with no source change.

Do not push, open a pull request, tag, or install a deb unless asked.
