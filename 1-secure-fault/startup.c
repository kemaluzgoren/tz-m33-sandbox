#include <stdint.h> 

extern uint32_t _estack; 

int main(void);
void SecureFault_Handler(void);
void Reset_Handler(void) {main(); for(;;){} };
void Default_Handler(void){ for(;;){} };
__attribute__((section(".vectors"), used))
void (* const g_vectors[])(void) = {
(void(*)(void))(uintptr_t)&_estack, /* 0  initial SP */
  Reset_Handler,        /* 1  Reset */
  Default_Handler,      /* 2  NMI */
  Default_Handler,      /* 3  HardFault */
  Default_Handler,      /* 4  MemManage */
  Default_Handler,      /* 5  BusFault */
  Default_Handler,      /* 6  UsageFault */
  SecureFault_Handler,  /* 7  SecureFault */
};
