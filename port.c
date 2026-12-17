#include "isr.h"
#include "scheduler.h"


void PendSV_Handler(void){ //context switching

}

void SysTick_Handler(void){ //hardware timer
    tick();
    //request pendsv handler if current task is lower priority than newly unblocked task
    if(get_current()->priority < )
}