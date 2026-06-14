#ifndef SH_H
#define SH_H

#include <stdint.h>

static inline void sh_write0(const char *s){
    register int r0 asm("r0") = 0x04;            /* SYS_WRITE0 */
    register const char *r1 asm("r1") = s;
    asm volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
}
static inline void sh_exit(void){
    register int r0 asm("r0") = 0x18;
    register int r1 asm("r1") = 0x20026;
    asm volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
}    
#endif

static inline void sh_puthex(uint32_t v){
    char buf[11]; buf[0]='0'; buf[1]='x';
    for(int i=0;i<8;i++){ int nib=(v>>((7-i)*4))&0xF; buf[2+i]= nib<10?('0'+nib):('a'+nib-10); }
    buf[10]='\0'; sh_write0(buf);
}

