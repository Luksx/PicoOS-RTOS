#include <hardware/gpio.h>

#include <pico/time.h>
#include <pico/types.h>
#include <stdint.h>
#include <stdio.h>

// KERNEL
#include "include/kernel.h"

int main()
{
    kernel_init();
    tick_init();
    start_first_task_kernel();
    while (true) {
        printf("ERORR main loop\n");
    }
}