#include "sh.h"

/* NS strings are placed in a separate NS data section (.ns_rodata) so that
   they do not end up in secure .rodata. (Code and data cannot share the same
   section name.) */
__attribute__((section(".ns_rodata"))) static const char M1[] =
    "[NS] I am now running in the Non-secure state (entered via BXNS)\n";

__attribute__((section(".ns_rodata"))) static const char M2[] =
    "[NS] Attempting to read from a secure address (0x10000000)...\n";

__attribute__((section(".ns_rodata"))) static const char M3[] =
    "[NS] ERROR: execution should never have reached this point!\n";

__attribute__((section(".ns_code"), used, noinline))
void ns_main(void){
    sh_write0(M1);
    sh_write0(M2);

    volatile uint32_t v = *(volatile uint32_t *)0x10000000; /* ILLEGAL: NS -> S */
    (void)v;

    sh_write0(M3);
    for(;;){}
}