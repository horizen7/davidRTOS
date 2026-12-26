#ifndef TCB_H
#define TCB_H
#include <stdint.h>

typedef enum{
    READY,
    RUNNING,
    BLOCKED,
    BLOCKED_MUTEX,
    BLOCKED_SEMAPHORE,
    BLOCKED_QUEUE,
    BLOCKED_EVENT,
    DEAD
} taskState;

typedef enum{
    IDLE_PRIORITY,
    LOW,
    MEDIUM,
    HIGH
} taskPriority;

typedef enum {
    WAIT_ALL,
    WAIT_ANY
} EventWaitMode;

typedef struct TCB{
    void (*task_function)(void);

    struct TCB* prev;
    struct TCB* next;
    struct TCB** list_head;
    
    taskState state;
    taskPriority priority;//1, 2, 3, asending importance
    unsigned int wake_tick;
    char op_name[16];
    unsigned int wait_flags;
    EventWaitMode wait_mode;

    uint32_t stack[256] __attribute__((aligned(8)));//stacks are 1024 bytes, aligned to 8 for convenience
    uint32_t* stack_pointer;
    bool active;
} TCB;

#endif