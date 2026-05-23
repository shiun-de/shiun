#ifndef SHIUN_EXTI_H
#define SHIUN_EXTI_H

#include <stdint.h>

/* port: 0=A, 1=B, 2=C, 3=D. line: 0..15. */
void exti_configure_falling(uint32_t line, uint32_t port);
int  exti_pending(uint32_t line);
void exti_clear(uint32_t line);

#endif
