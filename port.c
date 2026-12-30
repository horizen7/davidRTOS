#include "port.h"
#include "scheduler.h"
#include "list.h"


//attribute used tells compiler that the function is acutally used
__attribute__((used)) uint32_t* pendsv_helper(uint32_t* sp){ //arm's aapcs establishes r0 as first argument, and as first return value
    //sp comes in through r0 because of the abi
    //r0 is currently the psp after storing r4-r11, want to now update current tcb sp
    uint32_t key=enter_critical();
    TCB* current = get_current();
    current->stack_pointer = sp;
    if(current->state==RUNNING){
        current->state=READY;
        insert_ready(current);
    }
    //get next task
    current = pop_ready_queue();
    current->state=RUNNING;
    set_current(current);
    exit_critical(key);

    return current->stack_pointer;
}

//naked tells compiler not to treat as normal function
__attribute__((naked)) void PendSV_Handler(void){ //context switching
    __asm volatile(
        "MRS R0, PSP\n" //move special register psp into r0
        "STMDB R0!, {R4-R11}\n" //store multiple, decrement before into r0(writeback) values in r4-r11
        "PUSH {R3, LR}\n" //need to preserve lr from bl, r3 pushed for alignment
        "BL pendsv_helper\n" //switch to next task
        "POP {R3, LR}\n"
        "LDMIA R0!, {R4-R11}\n" //load new tasks stuff
        "MSR PSP, R0\n" //after everything update psp
        "BX LR\n" //return using lr
    );
}

void SysTick_Handler(void){ //hardware timer
    uint32_t key=enter_critical();
    tick();
    //request pendsv handler if current task is lower priority than newly unblocked task
    TCB* head = peek_ready_head();
    TCB* current = get_current();
    if(head != NULL && (current == NULL || current->priority <= head->priority)){
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
    }
    exit_critical(key);
    return;
}

uint32_t enter_critical(void){
    uint32_t state;//return value to avoid conflict during nested calls
    uint32_t disable = 1;//used so compiler can pick general register

    __asm volatile(
        "MRS %0, PRIMASK\n"
        "MSR PRIMASK, %1\n"
        :"=&r"(state)//=&r because the compiler could pick the same general register
        :"r"(disable)
        :"memory"
    );
    return state;
}

void exit_critical(uint32_t state){//restore last state
    __asm volatile(
        "MSR PRIMASK, %0\n"
        :
        :"r"(state)
        :"memory"
    );
}