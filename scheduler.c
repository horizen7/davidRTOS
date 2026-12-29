#include "scheduler.h"
#include "tcb.h"
#include "task.h"
#include "list.h"
#include <stdio.h>
#include <stdlib.h>
#include "synch.h"


volatile unsigned int global_tick;
static TCB* current_tcb;
static uint32_t boot_stack[32]__attribute__((aligned(8)));//boot stack so thread mode can safetly switch from msp to psp


static void idle_function(void){
    while(1){
        reap_dead();//clearing up dead tcb in memory
        __WFI();//wait for interrupt
    }
}

void scheduler_init(void){
    global_tick = 0;
    current_tcb = NULL;

    task_create(idle_function, IDLE_PRIORITY, "idle_task");
}

static void scheduler_print(void){
    printf("### global_tick: %d\n\n", global_tick);
    printf("RUNNING: %s, %d\n", current_tcb->op_name, current_tcb->priority);
    print_queues();
}

TCB* get_current(void){
    return current_tcb; 
}

void set_current(TCB* setter){
    current_tcb = setter;
}

unsigned int get_global_tick(){
    return global_tick;
}

void tick(void){
    global_tick++;
    queue_tick_blocked(global_tick);
}

void scheduler_run(void){
    __disable_irq();
    SysTick_Config(SystemCoreClock / 1000);
    NVIC_SetPriority(SysTick_IRQn, (1U << __NVIC_PRIO_BITS) - 2U);
    NVIC_SetPriority(PendSV_IRQn, (1U << __NVIC_PRIO_BITS) - 1U);//set systick one priority higher than pendsv
    __set_PSP((uint32_t)&boot_stack[32]);
    __set_CONTROL(__get_CONTROL()|2);//set psp for thread mode
    __ISB();//instruction synch barrier, tldr update processor state
    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
    __enable_irq();
    while(1);
}
