#ifndef TASK_H
#define TASK_H

#include "tcb.h"
#include "synch.h"

void task_delay(int);
void task_yield(void);
void task_create(void (*function)(void), taskPriority priority, char[]);
void delay(void);
void task_exit(void);
void reap_dead(void);

// CUSTOM TASKS


extern TCB* master_list[];
extern unsigned int taskCount;
extern Mutex test_mutex;
extern Semaphore test_sema;

#endif