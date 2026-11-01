// Typed replacements for whole table entries or individual fields.
// Untouched entries and fields stay as base ROM.
//
//     TABLE_ENTRY(ItemStatRecord, CloakPrefixes, 0) = { .nameId = 0x04f4, ... };
//     TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SPIDER, family) = ENEMY_FAMILY_ANIMALS;
//
// `type` is the array element type and `table` names a config/data.cfg array.
// `index` is an integer literal or enum constant and `field` is one member of `type`.
#pragma once

#include <stddef.h>

#include "types.h"

// A self-relocation lets the extractor require retained relocation records.
__attribute__((section(".tablepatch"), used)) static const void *const TablePatchRelocationCheck =
    &TablePatchRelocationCheck;

// Destination of a compiled table patch.
typedef struct TablePatchMeta
{
    // Element index in the destination table.
    u32 index;
    // Size of one table element in bytes.
    u32 stride;
    // Byte offset within the element.
    u32 offset;
} TablePatchMeta;

// Replace one whole element.
#define TABLE_ENTRY(type, table, index)                                                            \
    __attribute__((section(".tablepatch"), used))                                                  \
    const TablePatchMeta __tpm_##table##__##index = {(index), sizeof(type), 0};                    \
    __attribute__((section(".tablepatch"), used)) const type __tp_##table##__##index

// Replace one field of one element.
#define TABLE_FIELD(type, table, index, field)                                                     \
    __attribute__((section(".tablepatch"), used))                                                  \
    const TablePatchMeta __tpm_##table##__##index##__##field = {(index), sizeof(type),             \
                                                                offsetof(type, field)};            \
    __attribute__((section(".tablepatch"), used))                                                  \
    const typeof(((type *)0)->field) __tp_##table##__##index##__##field
