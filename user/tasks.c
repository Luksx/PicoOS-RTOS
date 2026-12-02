#include "include/kernel.h"
#include "user/tasks_api.h"
#include <hardware/gpio.h>
#include <stdint.h>
#include <stdio.h>


// MUSIM TOHLE PŘEDĚLAT PO PERIODICKYCH TASKACH...
// ZPRAVY (PRINTF) MUSI JIT DO BUFFERU

void task_a()
{
    while(1){

        printf("TASK A IN PROGRESS\n==================\n");
        printf("LED ON\n");
        gpio_put(LED_PIN,1);
        printf("TASK A time slices %i\n", current_task->time_slices);
        task_sleep(10000); // 1000 ticks == 1 sec
        gpio_put(LED_PIN,0);
        printf("LED OFF\n");
        printf("TASK A WAKE TICK %llu\n", current_task->wake_tick);
        printf("SYSTEM TICK %llu\n", get_TICK());
        task_terminate();
    }
}

void task_b()
{
    while (1) {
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
        printf("Tick counter : %llu",get_TICK());
        task_sleep(1000);
    }
}


void task_c()
{
    printf("Example init task, runs once for runtime \n");
    printf("Setting up A, B");
    setup_var = 1; //Dočasné řešení... pak asi nějaký semafor
    task_terminate();
}
/*
void task_c() //periodic task
{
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
    printf("Tick counter : %llu",get_TICK());
    task_yield();
}
*/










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

        /*
        task_init_periodic(
            &task_C_block,
            task_C_stack,
            sizeof(task_C_stack),
            NULL,
            task_c,
            0,
            1000
        );
        */
}
