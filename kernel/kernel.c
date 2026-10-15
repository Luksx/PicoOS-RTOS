#include "include/kernel.h"
#include "user/tasks_api.h"
#include <hardware/regs/m0plus.h>
#include <hardware/exception.h>
#include <stdio.h>

#define RTOS_PENDSV_PRIORITY  PICO_LOWEST_EXCEPTION_PRIORITY  // 0xff -> effective 0xc0
#define RTOS_SYSTICK_PRIORITY 0x80

#include <hardware/structs/scb.h>
#include <hardware/timer.h>
#include <pico/types.h>
#include <stddef.h>
#include <stdint.h>

#define TICK_US 1000u
#define TICK_ALARM_NUM 0

#define DEFAULT_TIME_SLICE 10


static uint64_t next_tick;
static volatile uint64_t system_tick;
static task_t * task_list[MAX_TASKS];
static uint32_t task_count = 0;

task_t * volatile  current_task;
static uint32_t next_task_id = 0;






/*
 ==================== SCHEDULER ==================== 



 
*/

void context_switch(task_t *old, task_t *new)
{
    //Find Old stack pointer
    uint32_t *sp = get_PSP();
    //Save R4-R11
    save(sp);
    //Set old pointer to stack pointer
    old->stack_pointer = sp;
    //Load new task
    load(new->task_entry, NULL);
    current_task = new;
};

void scheduler_select_next()
{
    //Round robin
    task_t *winner = NULL;
    for(size_t i = 0; i<task_count; i++)
    {
        task_t *check = task_list[i];
        if(check==task_list[0]) continue;
        if(check->task_state == TASK_READY)
        {
            winner = check;
            if(winner != NULL)
            break;
        }
    }
    if(winner == NULL)
    {
        current_task = task_list[0];
    }

    current_task = winner;
    current_task->task_state = TASK_RUNNING;
    current_task->time_slices = DEFAULT_TIME_SLICE;
    /*
    //====== some priority thingy idk ====
    task_t *highest_priority = NULL;
    for(size_t i = 0; i<ready_count; i++)
    {
        task_t *check = ready_tasks[i];
        if(check->task_state == TASK_READY)
        {
            if(highest_priority == NULL || check->priority > highest_priority->priority)
                highest_priority = check;
        }
    }
    if(highest_priority != NULL)
        current_task = highest_priority;
    */
}

void start_first_task_kernel(){
    //Manually loads IDLE task
    current_task=task_list[0];
    start_first_task();

    __builtin_unreachable();
    
}

void task_exit(void)
{
    current_task->task_state = TASK_TERMINATED;
    load(task_list[0]->task_entry, NULL);
    while(1){
        printf("IDLE TASK FAILED");
    }
}

/*
 ==================== INIT ==================== 




*/

//Adds task_t pointer into task lists
void scheduler_init_task(task_t *task)
{
    if(task_count>=MAX_TASKS || task==NULL)  
    {return;} 
    task->task_state = TASK_READY;
    task_list[task_count] = task;
    task_count++;
}

//Task inicialization
void task_init(
    task_t *task,
    uint32_t *stack_bottom,
    size_t stack_size_bytes,
    void *argument,
    task_entry_t entry,
    uint32_t priority
)
{
     if (task == NULL || stack_bottom == NULL) {
        return;
    }
    task->stack_size_bytes = stack_size_bytes;
    task->id = next_task_id++;

    task->priority = priority;
    task->task_entry = available_tasks[task->id];
    task->stack_bottom = stack_bottom;
    task-> time_slices = DEFAULT_TIME_SLICE;
    task->task_state = TASK_READY;


    uint32_t *stack_top = task->stack_bottom + task->stack_size_bytes / 4;

    uint32_t *hw = stack_top - 8; //R0-R4 reserved space
    
    //Save arguments to R0-R3
    hw[0] = (uintptr_t)argument; //R0
    hw[1] = 0;   //R1
    hw[2] = 0;   //R2
    hw[3] = 0;   //R3
    
    hw[4] = 0;   //R12
    hw[5] = (uintptr_t)task_exit | 1u; //LR - function exit pointer

    hw[6] = (uintptr_t)task->task_entry | 1u; //PC - function entry pointer
    hw[7] = XPSR_THUMB_BIT; // XPSR - thumb bit


    //R4-R11
    uint32_t *sw = hw - 8;
    for(size_t i = 0; i < 8; i++)
    {
        sw[i] = 0;
    }
    task->stack_pointer = sw;

    scheduler_init_task(task);
    
};

/*
 ==================== TICKS ==================== 



 
*/

void task_delay(uint32_t ticks)
{
    current_task->task_state=TASK_SLEEP;
    current_task->wake_tick = system_tick + ticks;

    scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
    __dsb();
    __isb();

}

void reset_task()
{

}

void task_yield()
{
    current_task->task_state = TASK_TERMINATED;
        scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
    __dsb();
    __isb();
}


void rtos_tick()
{
    


    for(size_t i = 0; i<task_count; i++)
    {
        task_t * task = task_list[i];
        if (task->task_state==TASK_SLEEP && task->wake_tick <= system_tick) {
            task->task_state=TASK_READY;
        }
    }


    //Interrupt if a switch
    if(current_task->time_slices > 0)
    current_task->time_slices--;
    else
    {
        scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
        __dsb();
        __isb();
    }

    //Context switch should be checked and done now
    /*
    
    IDK do some work here
    
    */
    //Setup next alarm
    next_tick += TICK_US;
    system_tick++;
    //printf("NEXT TICK: %llu", next_tick);
    hardware_alarm_set_target(TICK_ALARM_NUM, from_us_since_boot(next_tick));
    
}

/*
 ==================== TIMER INIIT ==================== 



 
*/


static void timer_callback(uint alarm_num)
{
    (void)alarm_num;
    
    //do a tick
    rtos_tick();
}




void tick_init(void)
{
    system_tick = 0;
    //claims the hardware timer
    hardware_alarm_claim(TICK_ALARM_NUM);
    hardware_alarm_set_callback(TICK_ALARM_NUM, timer_callback);
    
    //Setup first alarm
    next_tick += time_us_64() + TICK_US;
    hardware_alarm_set_target(TICK_ALARM_NUM, from_us_since_boot(next_tick));

}



//Sets up the kernel and scheduler system
void kernel_init()
{
    
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    
    stdio_init_all();


        bool ok = exception_set_priority(
        PENDSV_EXCEPTION,
        RTOS_PENDSV_PRIORITY
    );

    (void)ok;

    
    exception_set_priority(
        SYSTICK_EXCEPTION,
        RTOS_SYSTICK_PRIORITY
    );
    // init for all user defined task
    task_init_all();

}

/*
 ==================== SOME APIs ==================== 



 
*/




uint32_t get_TICK()
{
    return system_tick;
}