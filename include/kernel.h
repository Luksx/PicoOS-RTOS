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
    TASK_TERMINATED
} task_state_t;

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
    uint32_t id;
    uint32_t priority;
    uint32_t time_slices;
    uint32_t wake_tick;

} task_t;


void task_init(
    task_t *task,
    uint32_t *stack_bottom,
    size_t stack_size_bytes,
    void *argument,
    task_entry_t entry,
    uint32_t priority
);


extern task_t* volatile  current_task;

void load(task_entry_t entry, void *argument);
void save(uint32_t *sp);

extern void start_first_task(void);

uint32_t *get_PSP();

void context_switch(task_t *old, task_t *new);
void task_init_all();
void scheduler_init_task(task_t *task);
void scheduler_select_next(void);
void start_first_task_kernel();

void tick_init();
// Task sleep for number of ticks.
void task_delay(uint32_t ticks); 
//Task gives up work
void task_yield();

uint32_t get_TICK();
void kernel_init();

#endif