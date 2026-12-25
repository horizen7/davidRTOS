#ifndef PORT_H
#define PORT_H


void PendSV_Handler(void);
void SysTick_Handler(void);

uint32_t enter_critical(void);
void exit_critical(uint32_t);


#endif