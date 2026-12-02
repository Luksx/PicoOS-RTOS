#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stddef.h>

#define XPSR_THUMB_BIT (1u << 24) //macro for the bit
#define TASK_STACK_WORDS 256

// TASK Setup

typedef enum{
    TASK_READY,
    TASK_RUNNING,
    TASK_SLEEP,
    TASK_TERMINATED,
    TASK_WAITING
} task_state_t;

typedef enum{
    TASK_REGULAR,
    TASK_PERIODIC
} task_type_t;


typedef struct task_arguments{
    task_type_t task_type;
    uint32_t task_period;
} task_arguments_t;

typedef void (*task_entry_t)(void *argument);

__attribute__((noreturn))
void task_exit(void);


typedef struct task{
    
    uint32_t *stack_pointer;
    uint32_t *stack_bottom;
    size_t stack_size_bytes;

    void *argument;

    task_entry_t task_entry;
    task_state_t task_state;
    uint8_t id;
    uint8_t priority;
    uint32_t time_slices;
    uint64_t wake_tick;
    task_type_t task_type;
    uint64_t task_period;
    uint64_t last_period;
    uint64_t time_req;
    
} task_t;


void task_init(
    task_t *task,
    uint32_t *stack_bottom,
    size_t stack_size_bytes,
    void *argument,
    task_entry_t entry,
    uint32_t priority
);

void task_init_periodic(    
    task_t *task,
    uint32_t *stack_bottom,
    size_t stack_size_bytes,
    void *argument,
    task_entry_t entry,
    uint32_t priority,
    uint64_t task_period
);


extern task_t* volatile  current_task;

extern size_t setup_var;
extern void start_first_task(void);

void scheduler_init_task(task_t *task);
void scheduler_select_next(void);
void start_first_task_kernel();

void tick_init();
// Task sleep for number of ticks.
void task_sleep(uint32_t ticks); 
//Task gives up work
void task_yield();
//Task to be terminated - done for runtime
void task_terminate();

uint64_t get_TICK();
void kernel_init();

#endif