# ROM Hack - Changelog

## 2026.12.05 - Vanilla Game Bugfixes

This release focuses on fixing bugs in the vanilla game.
It also contains a few improvements and slight balancing changes that are closely related to the bugfixes.
[The user documentation](./romhack-user.md) has been updated accordingly.
You can also find the new features and fixes below.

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

#### Unique Item and Rune Descriptions

Unique item and rune descriptions are now generated from their stats instead of being hardcoded text.
This change affects all languages.
This fixes mismatches between the descriptions and the actual bonuses provided by some uniques and runes.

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

### Miscellaneous Fixes

- The weapon swap damage glitch where equipping shields and two-handed weapons repeatedly could keep increasing your damage was fixed.
- Leveling the first active skill for each hero no longer erroneously also grants one level of the "Fearless" skill (+1 melee/ranged armor, +6% fear resistance / level).
- It is no longer possible to level past the intended level cap of level 52 (even with the "Ethereal" EXP glitch).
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

## 2026.09.14 - Memory Management Fixes

This version should contain no user-facing changes.

Behind the scenes, the way the ROM hack's functions manage memory was changed.
During that process, I found out that there was a small chance that my earlier way of organizing the ROM and memory might have corrupted base game memory.
However, I'm reasonably sure it only affected scratch buffers and did not cause any issues.
Nonetheless, I wanted to get this version out as it removes this possibility altogether.

## 2026.09.12 - Initial Release

Initial release of the ROM hack.
See [the user documentation](./romhack-user.md) for more information.
