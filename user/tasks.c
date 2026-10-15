#include "user/tasks_api.h"
#include <hardware/gpio.h>
#include <stdint.h>
#include <stdio.h>




void task_a(void *argument)
{
    while(1){

        printf("TASK A IN PROGRESS\n==================\n");
        printf("LED ON\n");
        gpio_put(LED_PIN,1);
        printf("TASK A time slices %i\n", current_task->time_slices);
        task_delay(10000); // 1000 ticks == 1 sec
        gpio_put(LED_PIN,0);
        printf("LED OFF\n");
        printf("TASK A WAKE TICK %i\n", current_task->wake_tick);
        printf("SYSTEM TICK %i\n", get_TICK());
        task_yield();
    }
}

void task_b(void *argument)
{
        printf("TASK B IN PROGRESS\n==================\n");
        printf("System Clock Frequency is %d Hz\n", clock_get_hz(clk_sys));
        printf("USB Clock Frequency is %d Hz\n", clock_get_hz(clk_usb));
        
        
        uint32_t uptime_us = time_us_64();
        uint32_t uptime_ms = (uint32_t)(uptime_us / 1000u);
        uint32_t clock_khz = clock_get_hz(clk_sys) / 1000u;
        uint32_t core = get_core_num();

        printf("\n--- RP2040 STATUS ---\n");
        printf("Uptime      : %lu ms\n", (unsigned long)uptime_ms);
        printf("Core        : %lu\n", (unsigned long)core);
        printf("CPU clock   : %lu kHz\n", (unsigned long)clock_khz);
        printf("Tick counter : %i",get_TICK());
        task_yield();
}

void task_c(void *argument) //periodic task
{
    
}




void IDLE_TASK(void * argument)
{
    while(1){
        __wfi();
    }
}

task_t IDLE_block;
uint32_t IDLE_stack[TASK_STACK_WORDS];





task_t task_A_block;
uint32_t task_A_stack[TASK_STACK_WORDS];

task_t task_B_block;
uint32_t task_B_stack[TASK_STACK_WORDS];

task_t task_C_block;
uint32_t task_C_stack[TASK_STACK_WORDS];


/*
    FOR EACH TASK CALL INITIALIZATION
*/


void init_all_tasks()
{
    task_init(
        &IDLE_block,
        IDLE_stack,
        sizeof(IDLE_stack),
        NULL,
        IDLE_TASK,
        0);

    //TASK INIT
    task_init(
        &task_A_block,
        task_A_stack,
        sizeof(task_A_stack),
        NULL,
        task_a,
        0);

    task_init(
        &task_B_block,
        task_B_stack,
        sizeof(task_B_stack),
        NULL,
        task_b,
        0);
    
    task_init(
        &task_C_block,
        task_C_stack,
        sizeof(task_C_stack),
        NULL,
        task_c,
        0);
}
