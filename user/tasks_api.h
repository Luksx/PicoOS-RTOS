#ifndef TASKS_H
#define TASKS_H

#define LED_PIN 25

// stdlib
#include "pico/stdlib.h"


// hardware APIs
#include "hardware/clocks.h"
#include <hardware/sync.h>

#include <stdint.h>
#include <stdio.h>

#include "include/kernel.h"

#define MAX_TASKS 8

extern task_t task_A_block;
extern uint32_t task_A_stack[TASK_STACK_WORDS];
extern task_t task_B_block;
extern uint32_t task_B_stack[TASK_STACK_WORDS];
extern task_t IDLE_block;
extern uint32_t IDLE_stack[TASK_STACK_WORDS];

void task_a(void *argument);
void task_b(void *argument);
void task_c(void *argument);
void IDLE_TASK(void * argument);

typedef void (*task_function_t)(void *);

extern task_function_t const available_tasks[];


#endif
