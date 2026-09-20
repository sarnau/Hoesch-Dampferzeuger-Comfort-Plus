/* crt0.c - put the stack where the original puts it.
 *
 * The firmware's globals occupy IRAM 0x08-0x7C and are declared __at, so they
 * are absolute. SDCC does not count absolute variables when it places the
 * stack, so left alone it emits MOV SP,#0x20 and the stack grows straight
 * through them. The program then overwrites its own variables and restarts:
 * it links without a warning and fails only when run.
 *
 * Keil's ?C_START does MOV SP,#0x7C, putting the stack in the indirect half
 * at 0x7D..0xFF. This does the same thing.
 *
 * __sdcc_external_startup is SDCC's documented hook: the startup calls it
 * right after setting SP and before clearing RAM, and skips the clear if it
 * returns non-zero. Returning zero keeps SDCC's initialisation, which matches
 * the original - ?C_START also zeroes IDATA before running the init table.
 *
 * The LCALL that got us here pushed a return address at the OLD stack, so it
 * has to be moved across before SP changes meaning.
 */

unsigned char __sdcc_external_startup(void)
{
    __asm
        pop     0x07            ; high byte of the return address
        pop     0x06            ; low byte
        mov     sp, #0x7c       ; stack now runs 0x7D..0xFF, as the original
        push    0x06
        push    0x07
    __endasm;

    return 0;                   /* 0 = let SDCC clear RAM and run gsinit */
}
