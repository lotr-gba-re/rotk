// Main file for data-table patches. #includes each enabled patch's tables.c so their
// TABLE_ENTRY entries compile into one .tablepatch section; `rotkit hack tablepatch` then splices
// each entry over its live table in the ROM. HACK_<name> are -D defines from the Makefile. To add
// a data-table patch, add a `#if` below (mirrors hack.asm). Compiled only when an enabled
// patch ships a tables.c (HAVE_TABLES), so no anchor is needed.

#if HACK_item_drops
#include "patches/item_drops/tables.c"
#endif

#if HACK_skill_balance
#include "patches/skill_balance/tables.c"
#endif

#if HACK_bugfix_animal_damage
#include "patches/bugfix/animal_damage/tables.c"
#endif

#if HACK_bugfix_unique_weapon
#include "patches/bugfix/unique_weapon/tables.c"
#endif

#if HACK_bugfix_loot_tables
#include "patches/bugfix/loot_tables/tables.c"
#endif

#if HACK_demo_table_patch
#include "patches/demo_table_patch/tables.c"
#endif
