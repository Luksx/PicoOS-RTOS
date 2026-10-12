.syntax unified
.cpu cortex-m0plus
.thumb

.text




.global load
.type load, %function
.thumb_func

load:
        movs r2, r0
        mov r0, r1
        blx r2
        bl task_exit

.size load, .-load


.global save
.type save, %function
.thumb_func

save:
        msr psp, r0
        bx lr
.size save, .-save


.global get_PSP
.type get_PSP, %function
.thumb_func

get_PSP:
        mrs r0, psp
        bx lr
.size get_PSP, .-get_PSP


.global start_first_task
.type start_first_task, %function
.thumb_func

start_first_task:
        svc     #0

1:
        b       1b

.size start_first_task, . - start_first_task

.global isr_svcall
.type isr_svcall, %function
.thumb_func

isr_svcall:

        ldr     r1, =current_task
        ldr     r1, [r1]
        ldr     r0, [r1, #0]

        adds    r0, #32
        msr     psp, r0


        //potrebuju thread mode
        ldr     r1, =0xfffffffD
        mov     lr, r1
        bx      lr

.size isr_svcall, . - isr_svcall










.global isr_pendsv
.type isr_pendsv, %function
.thumb_func

isr_pendsv:
        //Loads the psp from interrupted stack onto r0 (address)
        mrs r0, psp
        subs r0, #32
        // Loads r4 into r0 - 4 bytes
        str r4, [r0, #0]
        str r5, [r0, #4]
        str r6, [r0, #8]
        str r7, [r0, #12]
        //Stored R4-R7
        //Higher addresses needs to go lower
        mov r1, r8
        str r1, [r0, #16]
        mov r1, r9
        str r1, [r0, #20]
        mov r1, r10
        str r1, [r0, #24]
        mov r1, r11
        str r1, [r0, #28]
        /* ======================= SAVING PART DONE ======================
        
                Now loads
        */

        //Stores PSP into task structure - stack_pointer
        ldr r1, =current_task
        ldr r2, [r1]
        str r0, [r2, #0]


        //Calls for next, while preserving lr
        push    {r4, lr}
        bl      scheduler_select_next
        pop     {r4, r7}
        mov     lr, r7

        ldr r1, =current_task
        ldr r2, [r1]
        ldr r0, [r2, #0]

        //Loads new task
        ldr     r4, [r0, #0]
        ldr     r5, [r0, #4]
        ldr     r6, [r0, #8]
        ldr     r7, [r0, #12]

        ldr     r1, [r0, #16]
        mov     r8, r1

        ldr     r1, [r0, #20]
        mov     r9, r1

        ldr     r1, [r0, #24]
        mov     r10, r1

        ldr     r1, [r0, #28]
        mov     r11, r1

        adds r0, #32
        msr psp, r0

        bx      lr

.size isr_pendsv, . - isr_pendsv
