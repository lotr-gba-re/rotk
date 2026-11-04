# ROM Hack - End User Documentation

If you encounter issues with the ROM hack or have suggestions, feel free to open an issue or a discussion on this repository or visit the [**LOTR GBA Discord community**](https://discord.gg/yjHm8uf49e).

See the [changelog](./romhack-changelog.md) for more information about what changed between ROM hack releases.

## Patching Instructions

You need a ROM dump of the EU/US version of the game (SHA1: `ec3d126d37ea6e2ad7030d8a99cf87c6e46c03fd`) to patch it successfully.
The Japanese version is unsupported.
Using an otherwise patched ROM as the base is also unsupported.

- Get the latest BPS file from the [latest GitHub release](https://github.com/lotr-gba-re/rotk/releases/latest)
- Go to [https://www.marcrobledo.com/RomPatcher.js/](https://www.marcrobledo.com/RomPatcher.js/)
- Select the original ROM and the BPS file
- Click "Apply patch" and save the patched ROM

If you run into save game issues, read the [save game information](#save-game-information) in this document.

> [!warning]
> **Make sure to save in-game and then delete all your emulator save states (which are different from your in-game save) before you install or update this mod.**
> Also make sure your emulator does a fresh game startup instead of resuming an automatic save state after you install or update this mod.
>
> Emulator save states include volatile RAM state.
> RAM data layout is not stable between vanilla, other mods, or even different versions of this mod.
> If you use save states with different ROMs, you _will_ run into issues.
>
> After you have successfully installed/updated this mod, you can use emulator save states as much as you want until you update again.
> However, in general I recommend treating emulator save states as temporary saves and primarily using in-game saves instead.

## Features

The overall goal of my patches and changes is to provide a "Vanilla+"-style experience of the original game paired with modern quality of life features.

I currently do not intend to have settings for balancing purposes.
If you think that, for example, the chapter select feature is cheaty, then I ask you to simply not use that feature.

Non-balance features such as the loot filter or gem auto-pickup are configurable.
See the sections below for more information.

### Additional Save Slots

This patch expands the existing 4 save slots to 18 pages of save slots, leading to a total of 72 save slots.
This should be more than enough for your character builds.
This large number of slots was kept to allow compatibility with the original SavSlotPages mod by SuperSaiyajinStackZ.

Behind the scenes this patch was heavily inspired by the original mod, although it's adapted to use my way of creating patches and to use the SRAM backend.

![Save/Load menu with 18 save slot pages](./img/additional_save_slots_2x.png)

### Ranger Hollow Pages

The Ranger Hollow is expanded from one page to 99 pages.
Pages can be changed one at a time using the L/R buttons.
Holding Start while pressing L/R skips 10 pages at a time.

> [!warning]
> **The Ranger Hollow now saves changes on every page flip or when leaving the screen**.
> This means you can **lose items** if you take them out of the Ranger Hollow and don't save your character.
> While this can also be used to trivially clone items, you were always able to do that by copying your save.
>
> Currently this is done for ease of implementation.
> Depending on feedback I may consider changing it, but I think it's easy to work around it as a player once you know how it works.

![Ranger Hollow with 99 pages. Page 20 is open.](./img/ranger_hollow_pages_2x.png)

### Mod Options

Mod options can be reached using the new menu entry in the options menu.
For now, only the loot quality of life mod has mod settings, but more could come in the future.

![Mod options entry in the options menu](./img/mod_options_entry_2x.png)

### Chapter Select

Chapter select allows you to play other hero's paths as bonus maps once you have beaten the game as the respective hero once.
For the Aragorn/Legolas/Gimli path it's sufficient to beat the game with one of them.
As this re-uses the bonus map mechanism, you won't change your character's current chapter when saving.

You can change between the paths by using the L/R buttons.
You can not only choose the chapter, but also the specific mission/map to start on.
This also applies to bonus maps, so you can now start directly with the second part of Helm's Deep for example.

Side areas or secret areas are not included in the selectable chapters.
Have fun finding those on your own!

> [!warning]
> In missions where you have companions, you will get different companions depending on your hero.
>
> Similarly, you will switch to Sam if you play as Frodo, use chapter select, and encounter the switch point.
> However, if you jump into Sam's maps at a later point as Frodo you will stay Frodo.
>
> Until now I haven't been bothered enough by these issues to fix them.

![Chapter select menu allowing to choose from any path, in this case Aragorn's path](./img/chapter_select_aragorns_path_2x.png)

### Loot Quality of Life

Loot quality of life options can be configured from the mod menu:

![Loot quality of life options menu with loot filter and gem auto-pickup settings](./img/loot_qol_options_2x.png)

#### Auto-Collect Gems

If turned on, gem piles will be automatically picked up if you walk over them, even if they are obstructed by other loot.

#### Loot Filter

The loot filter will prevent certain items from being dropped.
It does not affect the loot rolls and calculations.
It only prevents filtered out items from dropping at the end.
Drop probabilities of non-filtered items are therefore unaffected.
There is no compensation of any sort for filtered items.

###### Require Affix

The following table shows which items can drop (✅) or are filtered out and cannot drop (❌) with specific settings:

| Setting | No prefix or suffix (grey item) | Only prefix (green item) | Only suffix (red item) | Both prefix and suffix (red item) | Unique item (blue) |
| ------- | ------------------------------- | ------------------------ | ---------------------- | --------------------------------- | ------------------ |
| Off     | ✅                              | ✅                       | ✅                     | ✅                                | ✅                 |
| Any     | ❌                              | ✅                       | ✅                     | ✅                                | ✅                 |
| Prefix  | ❌                              | ✅                       | ❌                     | ✅                                | ✅                 |
| Suffix  | ❌                              | ❌                       | ✅                     | ✅                                | ✅                 |
| Both    | ❌                              | ❌                       | ❌                     | ✅                                | ✅                 |

##### Suppress Arrows

| Setting                 | Behavior                         |
| ----------------------- | -------------------------------- |
| Suppress Arrows **Off** | Arrows will be dropped as normal |
| Suppress Arrows **On**  | Arrows will **not** be dropped   |

### Unique Items

#### Passive Unique Items

The vanilla game contains 16 passive backpack items, two of which are the well-known Orc Head and Orc Drum.
The other 14 passive backpack items are unique items which are not obtainable in the vanilla game because of (what I assume to be) a bug.
With this fix, these items can now drop normally.
Their rarity values and required rolls are unchanged.

I could list the items here (and you can certainly find them in the source code), but it is much more fun to discover them yourself.
Have fun farming them!

The stats for these are currently unchanged from vanilla.
If required, I might do a balancing pass on them in the future.

#### Repeat Unique Item Drops

In the vanilla game, you can only loot some specific unique items once per character.
This restriction has been removed and you can now find duplicates of all unique items.

The affected uniques are:

- Sting
- Symbolblade
- Glamdring
- Orcrist
- Narsil
- Hadhafang
- Silveraxe
- Staff of Five Mages
- Starfall Bow
- Nightfell Bow

Any time you would have rolled a repeat of these in the loot generator, they would have been replaced with an Orc Head, an Orc Drum, or a pile of gems.
Considering that item duplication is trivial anyway, I don't consider this mechanic fun or interesting.
Finding Orc Heads or Orc Drums feels dull and uninteresting.
While finding duplicate uniques might sometimes be frustrating, at least you can see that you have rolled a unique and don't feel like you never find them anyway.

Interestingly, this duplication check is also what was bugged for the passive unique items (see above).
Instead of disabling duplicate drops, it was bugged to essentially only allow you to find the unique passives you had already found before.
That is, of course, a catch-22 situation and permanently locked you out of finding the unique passives.

In this patch, the duplication check has been removed for _all_ uniques, including the unique backpack items.

#### Unique Item Descriptions

Unique item descriptions are now generated from their stats instead of being hardcoded text.
This change affects all languages.
This fixes mismatches between the descriptions and the actual bonuses provided by some uniques.

The gameplay values were not changed.
Where the descriptions disagreed with the stats, I treated the gameplay values as the "truth".

#### Unique Weapon Fixes

Several active and passive skills incorrectly checked for weapon types, which essentially caused unique swords not to count as swords, unique bows not to count as bows, ...
You get the idea.
Vanilla arrow colors and particle effects for unique bows have also been restored.

The following issues have been fixed:

- Passive damage bonuses to weapon types (swords, axes, bows, ...) now also apply to unique weapons of the corresponding type in either hand.
- Gandalf can now use Lightstrike with unique staves.
- Gandalf can now use Sword of Power with unique swords.
- Legolas can now use his overdraw (hold B) with unique bows.
- Unique bows now display their intrinsic arrow colors and particle effects when firing without equipped arrows.
  Equipped arrows retain their existing visual priority.
- Gimli can no longer equip King Aldazar's Longsword.
  This was allowed in error and Gimli couldn't attack with it anyway.

### Combat

#### Damage to Animals

The "damage to animals" stat now applies to everything you would reasonably consider an animal, including:

- Spiders (including Shelob)
- Fly swarms
- Mumakil
- Wargs
- Crebain
- Bats

### Skills

#### Skill Description Fixes

The text of lots of skills has been changed to properly reflect the gameplay values that are applied.
English should be pretty accurate now, the other languages are provided on a best-effort basis.

#### Skill Changes

- **Woodsman** (Frodo, Sam, Legolas): The Woodsman skill was bugged in vanilla and granted a stat that had absolutely no effect.
  It now grants damage against animals (which has been reworked, see the combat section).
  Its bonus values are unchanged.
- **Dwarven Rage** (Gimli): Dwarven Rage was bugged and used to only give the appearance of always landing critical hits without dealing critical damage.
  It now grants proper guaranteed crits.
- **Spirit of Middle-earth** (Sam, Gandalf): Now grants +1/2/3/4/5 Spirit per regeneration tick.
  This replaces the vanilla +20/40/60/80/100% bonus, which was broken and granted 0 spirit regen on levels 1-4 and 1 flat spirit regen on level 5.
- **Galadriel's Cloak** (Frodo, Sam): Duration now matches the +2 seconds per level from the description.
  In the original ROM, the 5th level gives +3 seconds for Frodo and + 0.5 seconds for Sam.

### Fast Fade

The fast fade patch speeds up scene transitions a bit so flipping between, for example, the game and inventory scene doesn't feel as slow anymore.

### Intro Logo Skip

This patch is mostly in here because the intro logos nearly drove me nuts during debugging.
In this version, the game skips the intro logos and directly launches to the main menu.

### Miscellaneous Fixes

- The weapon swap damage glitch where equipping shields and two-handed weapons repeatedly could keep increasing your damage was fixed.
- Leveling the first active skill for each hero no longer erroneously also grants one level of the "Fearless" skill (+1 melee/ranged armor, +6% fear resistance / level).
- It is no longer possible to level past the intended level cap of level 51 (even with the "Ethereal" EXP glitch).
- Corruption effects now update correctly when a large gain or reduction crosses multiple thresholds at once.
- "Cheap" and "Valuable" modifiers now apply consistently to item sale prices and cancel each other out properly when both are present.
- Fixed the bugged armor and shield prefix drop range for the Corsair Flagship region.
  It now uses the same range as Anduin River and the Docks
- Fixed memory safety bugs that could theoretically corrupt data or access invalid memory (but probably never did in the retail ROM).
- "Fragile" modifier now works for all fragile items (including the "Obsidian" prefix).
  This means that these items can now break.
  The bug where they could instead break the item in your top-left backpack slot was fixed.
- Fixed some minor text rendering bugs involving long lines and empty template arguments.
    - Long or truncated lines no longer overrun buffers
    - Item name truncation now works properly for ellipsis
- The text for stacks of arrows in non-English languages now doesn't erroneously use multiple field separators (e.g. `:` in German)

### Intentionally Unfixed Bugs

- The EXP gain underflow bug caused by "Ethereal" items is intentionally unfixed as it seems to be popular in the community for quickly reaching the level cap.
  It is also hard to trigger accidentally, so leaving it in should be fine.

### Possible Future Features

- Revisit the level 51 level cap (after the bugfix) and maybe allow level 52 (after confirming that you can then get max skills and max stats)
- More bugfixes
    - Look further into how negative armor behaves and fix any underflow issues.
    - Fix skills triggering at 1% lower or higher rate than intended
        - Defender's Fury (Eowyn)
        - The Precious (Frodo)
        - Rage of the North (Aragorn)
        - Others?
- Display capped values and original values in stat screen
- Change the GCN link feature to a toggle for Sam and the ancient items

## Save Game Information

This mod changes the save backend from EEPROM (512B or 8KiB) to SRAM (32KiB).
This allows expanding the save game contents beyond vanilla (512B) and the original SavSlotPages mod by SuperSaiyajinStackZ (8KiB).

Because of this, you might need to configure your emulator or flashcart to use SRAM saves.
While the patched ROM is changed to replace the EEPROM marker with the `SRAM_V113` marker (allowing some emulators to correctly auto-detect SRAM save type), some emulators or devices might not detect that.
The ROM tries to check on startup if the SRAM save backend is available.
However, this check is performed on a best-effort basis.
If you have saving issues, start by looking at your emulator/flashcart configuration.

You can use your existing save games from the following ROMs:

- Vanilla RotK
- SavSlotPages mod by SuperSaiyajinStackZ

If one of these save types is detected on startup, the save will be converted to the new format (which I'll call `ROTKRCM` format) automatically.
This works for EEPROM saves in both the block-reversed "VBA-compatible" format and the non-reversed format.
If you use any other mod that does not change the save header, the save type may be misdetected.

> [!warning]
> **Make a backup of your existing save before converting it!**
>
> Saves converted to this mod are **incompatible** with vanilla or SavSlotPages ROMs as well as other ROM hacks.
> **Incompatible** in this case means that the magic bytes in the header are changed and other ROMs will interpret the save as corrupted data and immediately wipe it.
>
> Furthermore, the conversion feature may cause data loss depending on your emulator or a flashcart.
> Please make backups.

The conversion screen looks like this:

![Save migration screen for migrating a SavSlotPages save](./img/save_migration_savslotpages_2x.png)
