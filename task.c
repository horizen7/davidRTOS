#include "scheduler.h"
#include "task.h"
#include "config.h"
#include "list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "synch.h"
#include "port.h"


TCB master_list[MAX_TASKS];//allocates pool for 8 tcbs


void task_create(void (*function)(void), taskPriority priority, char name[]){
    uint32_t key=enter_critical();

    for(unsigned int i = 0; i < MAX_TASKS; i++){
        if(!master_list[i].active){
            TCB* new_tcb = &master_list[i];
            *new_tcb = (TCB){
                .task_function = function,
                .state = READY,
                .priority = priority,
                .wake_tick = 0,
                .next = NULL,
                .prev = NULL,
                .wait_flags = 0,
                .wait_mode = WAIT_ANY,
                .list_head = NULL,
                .active = true
            };
            exit_critical(key);
            snprintf(new_tcb->op_name, sizeof(new_tcb->op_name), "%s", name);

            //set initial context then sp
            uint32_t* sp = &new_tcb->stack[256];
            *(--sp) = 0x01000000; //xpsr bit 24 set for thumb state
            *(--sp) = (uint32_t)function & ~1u; //pc starts at the beginning of the function, clear bit 0 for safety
            *(--sp) = (uint32_t)task_exit;
            for(unsigned int j=0;j<13;j++){//combining both r0-r3 and r4-r11
                *(--sp)=0;
            }
            new_tcb->stack_pointer = sp;

            key=enter_critical();
            insert_ready(new_tcb);
            exit_critical(key);

            return;
        }
    }
    exit_critical(key);
}

void task_delay(int wait){
    if(get_current() == NULL||wait<=0){
        return;
    }
    uint32_t key=enter_critical();

    TCB* task = get_current();
    task->wake_tick = get_global_tick() + wait;
    task->state = BLOCKED;
    remove_from_list(task);
    insert_blocked(task);
    
    exit_critical(key);

    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

void task_yield(void){
    if(get_current() == NULL){
        return;
    }
    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

void task_exit(void){
    TCB* curr = get_current();

    uint32_t key = enter_critical();
    curr->state = DEAD;
    mutex_cleanup(curr);

    if(curr->list_head != NULL){
        remove_from_list(curr);
    }
    exit_critical(key);

    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;

    while(1)__WFI();
}

void reap_dead(void){
    uint32_t key=enter_critical();

    for(unsigned int i=0;i<MAX_TASKS;i++){
        if(master_list[i].state==DEAD){
            master_list[i].active=false;
        }
    }
    exit_critical(key);
}

//CUSTOM TASKS

void high_task(void){
    printf("high: hello\n\n");
}
void delay_task(void){
    printf("delay: sleeping for 3 ticks\n\n");
    task_delay(4);
}
void yield_task(void){
    printf("yield: yielding\n\n");
    //task_yield();
}
void mutex_locker(void){
    printf("mutex_locker: locking mutex\n\n");
    mutex_lock(&test_mutex);
}
void mutex_unlocker(void){
    printf("mutex_unlocker: unlocking\n\n");
    mutex_unlock(&test_mutex);
}
void mutex_waiter(void){
    printf("mutex_waiter: trying mutex\n\n");
    mutex_lock(&test_mutex);

    //printf("acquired mutex\n\n");
    //mutex_unlock(&test_mutex);
}
void sema_waiter(void){
    sema_wait(&test_sema);
    printf("sema_waiter: waiting for token, count = %d\n\n", sema_count(&test_sema));
}
void sema_poster(void){
    sema_post(&test_sema);
    printf("sema_poster: posting semaphore, count = %d\n\n", sema_count(&test_sema));
}
void quick_task(void){
    printf("quick: done, terminating\n\n");
}