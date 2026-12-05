; Extend the XP table in place so the stock death penalty and total XP display can still use it.
; Move CharacterStatsPaletteCycles and repoint the character stats scene to the copy.
; The freed space holds the cost to reach level 52 and a zero threshold so there is no
; death XP penalty at the cap.

.thumb

; New location for the old CharacterStatsPaletteCycles
.align 4
LevelCapCharacterStatsPaletteCycles:
    .incbin "rotk.gba", CharacterStatsPaletteCycles - 0x08000000, 8

; Continue here later
levelCapHookDataEnd:

hookReplace player_awardXp, levelCap_awardXp
hookReplace scene_characterStats_drawValue, levelCap_drawCharacterStatsValue
hookReplace hud_drawXpBar, levelCap_drawXpBar

; Use LevelCapCharacterStatsPaletteCycles instead of CharacterStatsPaletteCycles
.org scene_characterStats_enter + 0x1c4
    .word LevelCapCharacterStatsPaletteCycles

; Extend XpThresholds
.org CharacterStatsPaletteCycles
    .word 132600; Level 52
    .word 0; Sentinel

; Restore current position
.org levelCapHookDataEnd
