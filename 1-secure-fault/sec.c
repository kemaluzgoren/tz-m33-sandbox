#include "sh.h"
extern void ns_main(void);

#define SAU_CTRL  (*(volatile uint32_t*)0xE000EDD0)
#define SAU_RNR   (*(volatile uint32_t*)0xE000EDD8)
#define SAU_RBAR  (*(volatile uint32_t*)0xE000EDDC)
#define SAU_RLAR  (*(volatile uint32_t*)0xE000EDE0)
#define SHCSR     (*(volatile uint32_t*)0xE000ED24)

/* MPC: ssram-1 (bank where NS code resides) - secure register alias */
#define MPC1       0x58008000u
#define MPC1_CTRL   (*(volatile uint32_t*)(MPC1+0x00))
#define MPC1_BLKMAX (*(volatile uint32_t*)(MPC1+0x10))
#define MPC1_BLKIDX (*(volatile uint32_t*)(MPC1+0x18))
#define MPC1_BLKLUT (*(volatile uint32_t*)(MPC1+0x1C))

static inline void dsb_isb(void){ asm volatile("dsb; isb" ::: "memory"); }

void SecureFault_Handler(void){
    sh_write0("[S] *** SecureFault! NS attempted to access a secure address -> hardware blocked the access ***\n");
    sh_exit();
    for(;;){}
}

int main(void){
    sh_write0("[S] Booted in the Secure world (Secure state)\n");

    /* 1) SAU: mark 0x00000000-0x2FFFFFFF range as Non-secure */
    SAU_RNR = 0;
    SAU_RBAR = 0x00000000u;
    SAU_RLAR = (0x2FFFFFE0u) | 1u;
    SAU_CTRL = 1u;
    dsb_isb();

    sh_write0("[S] SAU configured: 0x00-0x2FFFFFFF -> NS (secure aliases remain Secure via IDAU)\n");

    /* 2) MPC (ssram-1): allow NS access to the physical bank where NS code resides */
    uint32_t blkmax = MPC1_BLKMAX;
    for(uint32_t w = 0; w <= (blkmax / 32u); w++){
        MPC1_BLKIDX = w;
        MPC1_BLKLUT = 0xFFFFFFFFu;
    }
    dsb_isb();

    sh_write0("[S] MPC (ssram-1): all blocks configured as Non-secure\n");

    /* 3) Enable SecureFault (SHCSR.SECUREFAULTENA = bit 19) */
    SHCSR |= (1u << 19);
    dsb_isb();

    /* 4) Non-secure stack pointer (located in ssram-1) */
    asm volatile("msr MSP_NS, %0" :: "r"(0x28180000u) : "memory");
    dsb_isb();

    /* 5) Switch to Non-secure state (BXNS, bit0 cleared => NS transition) */
    sh_write0("[S] Switching to the Non-secure world (BXNS)...\n");

    uint32_t ns_entry = ((uint32_t)&ns_main) & ~1u;
    asm volatile("bxns %0" :: "r"(ns_entry));

    for(;;){}
}