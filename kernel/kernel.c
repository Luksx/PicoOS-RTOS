#include "include/kernel.h"
#include "user/tasks_api.h"
#include <hardware/regs/m0plus.h>
#include <hardware/exception.h>
#include <stdio.h>

#define RTOS_PENDSV_PRIORITY  PICO_LOWEST_EXCEPTION_PRIORITY  // 0xff ->  0xc0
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
static size_t task_count = 0;

task_t * volatile  current_task;
static uint32_t next_task_id = 0;

size_t setup_var = 0;


/*
 ==================== IDLE TASK ==================== 



 
*/

void IDLE_TASK()
{
    while(1){
        __wfi();
    }
}

task_t IDLE_block;
uint32_t IDLE_stack[TASK_STACK_WORDS];

/*
 ==================== QUEUE ==================== 


    printf queue for tasks... so prints are not interrupted
    == message buffer

    TO DO
 
*/

void msg_load()
{

}

void msg_print()
{
    
}




/*
 ==================== SCHEDULER ==================== 

 předělat na FIFO
 zajistit správný přepínání pro periodický úlohy

 
*/
void scheduler_select_next()
{
    //Current task je TASK_RUNNING
    if (current_task != NULL &&
    current_task != &IDLE_block &&
    current_task->task_state == TASK_RUNNING) {
    current_task->task_state = TASK_READY;
    }


    // Nějaký prep tasku? Pokud mají tasky volný rozhraní treba
    //Dočasný řešení pro task C a nějaký příklad
    if(setup_var == 0)
    {
        task_A_block.task_state = TASK_WAITING;
        task_B_block.task_state = TASK_WAITING;
    }
    else if(setup_var == 1) {
        task_A_block.task_state = TASK_READY;
        task_B_block.task_state = TASK_READY;
        setup_var = 2;
    }

    // Testovací vyber - nahodí se první ready

    task_t *winner = NULL;

        for(size_t i = 1; i<task_count; i++)
    {
        task_t *check = task_list[i];
        if(check->task_state == TASK_READY)
        {
            winner = check;
        }
    }
    
    current_task = winner;


    if(winner == NULL)
    {
        current_task = task_list[0];
    }

    
    current_task->task_state = TASK_RUNNING;
    current_task->time_slices = DEFAULT_TIME_SLICE;


    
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

    scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
    __dsb();
    __isb();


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

uint32_t * create_hw_frame(task_t *task, void * argument)
{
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

    return hw;
}

uint32_t * create_sw_frame(uint32_t * hw)
{
    uint32_t *sw = hw - 8;
    for(size_t i = 0; i < 8; i++)
    {
        sw[i] = 0;
    }
    return sw;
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
    task->task_entry = entry;
    task->stack_bottom = stack_bottom;
    task-> time_slices = DEFAULT_TIME_SLICE;
    task->task_state = TASK_READY;
    task->task_type = TASK_REGULAR;

    uint32_t * hw = create_hw_frame(task, argument);
    uint32_t * sw = create_sw_frame(hw);
    task->stack_pointer = sw;

    scheduler_init_task(task);
    
};


void task_init_periodic(    
    task_t *task,
    uint32_t *stack_bottom,
    size_t stack_size_bytes,
    void *argument,
    task_entry_t entry,
    uint32_t priority,
    uint64_t task_period
)
{
         if (task == NULL || stack_bottom == NULL) {
        return;
    }
    task->stack_size_bytes = stack_size_bytes;
    task->id = next_task_id++;

    task->priority = priority;
    task->task_entry = entry;
    task->stack_bottom = stack_bottom;
    task->time_slices = DEFAULT_TIME_SLICE;
    task->task_state = TASK_READY;

    task->task_type = TASK_PERIODIC;
    task->task_period = task_period;
    task->last_period = 0;
    task->time_req = 0;


    uint32_t * hw = create_hw_frame(task, argument);
    uint32_t * sw = create_sw_frame(hw);
    task->stack_pointer = sw;

    scheduler_init_task(task);
}


/*
 ==================== TICKS ==================== 



 
*/

void task_yield()
{
    current_task->task_state = TASK_READY;
        scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
    __dsb();
    __isb();
}

void task_terminate()
{
    current_task->task_state = TASK_TERMINATED;
        scb_hw->icsr = M0PLUS_ICSR_PENDSVSET_BITS;
    __dsb();
    __isb();
}

void task_sleep(uint32_t ticks)
{
    current_task->task_state=TASK_SLEEP;
    current_task->wake_tick = system_tick + ticks;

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
    task_init(
        &IDLE_block,
        IDLE_stack,
        sizeof(IDLE_stack),
        NULL,
        IDLE_TASK,
        0
    );
       
    // init for all user defined task
    init_all_tasks();

}

/*
 ==================== SOME APIs ==================== 



 
*/




uint64_t get_TICK()
{
    return system_tick;
}