# mod-armory

AzerothCore module that saves the full character sheet values to the
`armory_character_stats` table in the characters database, so the
[WoW-Armory](https://github.com/DesconCore/WoW-Armory) website can show
the exact in-game values.

Stock AzerothCore only saves base attack power in `character_stats`
(`UNIT_FIELD_ATTACK_POWER` / `UNIT_FIELD_RANGED_ATTACK_POWER`), without
equipment, talent, aspect or ammo contributions, and it does not save
weapon damage, attack speed or combat ratings at all. This module saves
all of them on logout and on every player save:

- Health, mana, attributes and armor
- Melee, off-hand and ranged damage min/max and attack speed (haste included)
- Total attack power and ranged attack power (mods and multiplier included)
- Spell power and healing power
- Hit, crit, haste, expertise, armor penetration, resilience and defense ratings
- Crit, dodge, parry and block percentages

It also records every rated arena match to the `armory_arena_history`
table (bracket, map, duration, winner/loser teams and their ratings
before and after the match), so the website can show the match
history graph, opposing teams list and single match reports. Stock
AzerothCore does not store per-match history at all.

## Installation

1. Copy this folder to `modules/mod-armory` in your AzerothCore source tree.
2. Re-run CMake and rebuild the worldserver. No `CMakeLists.txt` is needed:
   current AzerothCore detects `src/` automatically and loads the module
   through `Addmod_armoryScripts()` in `src/armory_loader.cpp`.
3. Import the SQL files in `data/sql/db-characters/base/` into your
   characters database, or let the database updater apply them on
   worldserver start (the files follow the standard module SQL layout).
   On existing installs, import
   `data/sql/db-characters/base/mod_armory_arena_history.sql` once to
   create the arena history table; it uses `CREATE TABLE IF NOT EXISTS`,
   so importing it again is harmless.
4. Copy `conf/mod_armory.conf.dist` to your server config folder as
   `mod_armory.conf` and adjust if needed. All options default to enabled.
5. Start the worldserver, log in with a character and log out once.
   A row appears in `armory_character_stats`. Play a rated arena match
   and a row appears in `armory_arena_history`.

## Website side

The WoW-Armory site prefers `armory_character_stats` when a row exists
for the character and falls back to `character_stats` plus equipment
estimates when it does not, so the site keeps working without this module.
The arena match history, opposing teams and match report pages read
`armory_arena_history` when it exists and has matches for the team, and
show a notice with the team's current record otherwise.

## Configuration

| Option | Default | Description |
| --- | --- | --- |
| `Armory.Enabled` | `1` | Enable or disable the module |
| `Armory.MinLevel` | `1` | Minimum character level to save stats |
| `Armory.SaveOnPlayerSave` | `1` | Also save on every player save, not only on logout |
| `Armory.ArenaHistory` | `1` | Record rated arena matches to `armory_arena_history` |

## Notes

- Values are a snapshot from the last save/logout, including temporary
  buffs active at that moment, exactly like the in-game character sheet.
- Feed events (loot, boss kills) are not covered yet.
- Only matches played while the module is enabled are recorded; there
  is no way to recover matches from before it was installed.
- A time-limit draw is stored with `isDraw = 1`; the winner columns
  hold the horde team and the loser columns the alliance team.
