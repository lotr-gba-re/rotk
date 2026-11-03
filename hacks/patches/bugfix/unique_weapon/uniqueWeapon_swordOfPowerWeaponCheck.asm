.thumb

uniqueWeapon_weaponCheckSite equ actor_player_tick + 0x1a1e
uniqueWeapon_weaponCheckResume equ actor_player_tick + 0x1a28
uniqueWeapon_weaponCheckReject equ actor_player_tick + 0x1a64
uniqueWeapon_nextStateStackOffset equ 0x24

; Displaced instructions:
;   ldr r2, [sp, #0x28]  ; mainhand item type
;   cmp r2, #1
;   bhi uniqueWeapon_weaponCheckReject
;   mov r3, #0x47
;   str r3, [sp, #0x24]  ; next action state

; r7 is the player actor. The surrounding function has already saved LR.
; Its SP is 4 mod 8, so saving five words aligns the C call.
uniqueWeapon_swordOfPowerWeaponCheck_hook:
    push {r0-r3,lr}
    mov r0, r7
    bl uniqueWeapon_hasSword
    cmp r0, #0
    beq @@reject

    ; Resume with nextState and the saved r3 both set to 0x47.
    mov r0, #0x47
    str r0, [sp, #(20 + uniqueWeapon_nextStateStackOffset)]
    str r0, [sp, #12]
    ldr r0, =uniqueWeapon_weaponCheckResume|1
    b @@return

@@reject:
    ldr r0, =uniqueWeapon_weaponCheckReject|1

@@return:
    str r0, [sp, #16]
    pop {r0-r3,pc}
    .pool
