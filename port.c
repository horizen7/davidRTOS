#include "port.h"
#include "scheduler.h"
#include "list.h"

__attribute__((used)) uint32_t* pendsv_helper(uint32_t* sp){ //arm's aapcs establishes r0 as first argument, and as first return value
    //sp comes in through r0 because of the abi
    //r0 is currently the psp after storing r4-r11, want to now update current tcb sp
    TCB* current = get_current();
    current->stack_pointer = sp;

    //get next task
    current = pop_ready_queue();
    set_current(current);
    return current->stack_pointer;
}

__attribute__((naked)) void PendSV_Handler(void){ //context switching
    __asm volatile(
        "MRS R0, PSP \n" //move special register psp into r0
        "STMDB R0!, {R4-R11} \n" //store multiple, decrement before into r0(writeback) values in r4-r11
        "PUSH {R3, LR} \n" //need to preserve lr from bl, r3 pushed for alignment
        "BL pendsv_helper \n" //switch to next task
        "POP {R3, LR} \n"
        "LDMIA R0!, {R4-R11} \n" //load new tasks stuff
        "MSR PSP, R0 \n" //after everything update psp
        "BX LR \n" //return using lr
    );
}

void SysTick_Handler(void){ //hardware timer
    tick();
    //request pendsv handler if current task is lower priority than newly unblocked task
    TCB* head = peek_ready_head();
    TCB* current = get_current();
    if(head != NULL && (current == NULL || current->priority < head->priority)){
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
    }

    return;
}