/*
 * (C) 2026, Cornell University
 * All rights reserved.
 *
 * Description: cooperative multithreading and synchronization
 */

#include <sys/queue.h>
#include "print.c"
#include "thread.h"

/* Student's code goes here (Cooperative Threads). */
/* Define the TCB and helper functions (if needed) for multi-threading. */
struct thread TCB[TCB_SIZE];
int current_idx;

/* Student's code ends here. */

void thread_init() {
    /* Student's code goes here (Cooperative Threads). */
    for (int i = 0; i < TCB_SIZE; i++) {
        TCB[i].id = i;
        TCB[i].sp = NULL;
        TCB[i].stack_base = NULL;
        TCB[i].status = THREAD_UNUSED;
        TCB[i].entry_func = NULL;
        TCB[i].entry_args = NULL;
    }
    TCB[0].status = THREAD_RUNNING;
    current_idx = 0;
    /* Student's code ends here. */
}

void ctx_entry() {
    /* Student's code goes here (Cooperative Threads). */
    TCB[current_idx].status = THREAD_RUNNING;
    TCB[current_idx].entry_func(TCB[current_idx].entry_args);
    thread_exit();
    /* Student's code ends here. */
}

void thread_create(void (*entry)(void *arg), void *arg) {
    /* Student's code goes here (Cooperative Threads). */
    int switch_idx = 0;
    int flag = 0;
    while (!flag && switch_idx < TCB_SIZE) {
        if (TCB[switch_idx].status == THREAD_UNUSED) {
            flag = 1;
            break;
        }
        switch_idx++;
    }
    if (!flag) return;

    char* child_stack = malloc(STACK_SIZE);
    TCB[switch_idx].stack_base = child_stack;
    TCB[switch_idx].status = THREAD_READY;
    TCB[switch_idx].sp = child_stack + STACK_SIZE;
    TCB[switch_idx].entry_func = entry;
    TCB[switch_idx].entry_args = arg;

    int caller_id = current_idx;
    TCB[caller_id].status = THREAD_READY;
    current_idx = switch_idx;
    ctx_start(&TCB[caller_id].sp, TCB[switch_idx].sp);

    current_idx = caller_id;
    TCB[current_idx].status = THREAD_RUNNING;

    for (int i = 0; i < TCB_SIZE; i++) {
        if (TCB[i].status == THREAD_ZOMBIE) {
            TCB[i].status = THREAD_UNUSED;
            if (TCB[i].stack_base != NULL) {
                free(TCB[i].stack_base);
                TCB[i].stack_base = NULL;
            }
        }
    }
    return;
    /* Student's code ends here. */
}

void thread_yield() {
    /* Student's code goes here (Cooperative Threads). */
    int i = 0;
    int flag = 0;
    int caller_id = current_idx;
    int next = (caller_id + 1) % TCB_SIZE;

    while (!flag && i < TCB_SIZE) {
        if (TCB[next].status == THREAD_READY) {
            flag = 1;
            break;
        }
        next = (next + 1) % TCB_SIZE;
        i ++;
    }
    if (!flag) return;

    if (TCB[caller_id].status == THREAD_RUNNING) {
        TCB[caller_id].status = THREAD_READY;
    }
    //if caller thread is yielding from a cv_wait, don't update status

    TCB[next].status = THREAD_RUNNING;
    current_idx = next;

    ctx_switch(&TCB[caller_id].sp,TCB[current_idx].sp);
    $current_idx = caller_id;

    for (int i = 0; i < TCB_SIZE; i++) {
        if (i != current_idx && TCB[i].status == THREAD_ZOMBIE) {
            TCB[i].status = THREAD_UNUSED;
            if (TCB[i].stack_base != NULL) {
                free(TCB[i].stack_base);
                TCB[i].stack_base = NULL;
            }
        }
    }

    // if (TCB[cur_id].status == THREAD_WAITING) {
    //     free(TCB[caller_id].stack_base);
    //     TCB[cur_id].status = THREAD_UNUSED;
    // }
    /* Student's code ends here. */
}

void thread_exit() {
    /* Student's code goes here (Cooperative Threads). */
    int i = 0;
    int flag = 0;
    TCB[current_idx].status = THREAD_ZOMBIE;
    while (!flag && i < TCB_SIZE) {
        if (TCB[i].status == THREAD_READY || TCB[i].status == THREAD_RUNNING) {
            flag = 1;
            break;
        }
        i++;
    }
    if (!flag) _end();

    //thread_yield()
    TCB[i].status = THREAD_RUNNING;
    int switch_idx = current_idx;
    current_idx = i;

    // sweep zombies before switching away: ctx_switch below never returns
    // (nothing switches back into a THREAD_ZOMBIE slot), so this must run
    // first; exclude switch_idx since this thread still needs its own
    // stack to finish the ctx_switch call.
    for (int i = 0; i < TCB_SIZE; i++) {
        if (i != switch_idx && TCB[i].status == THREAD_ZOMBIE) {
            TCB[i].status = THREAD_UNUSED;
            if (TCB[i].stack_base != NULL) {
                free(TCB[i].stack_base);
                TCB[i].stack_base = NULL;
            }
        }
    }

    ctx_switch(&TCB[switch_idx].sp,TCB[current_idx].sp);
    /* Student's code ends here. */
}

/* Student's code goes here (Cooperative Threads). */
/* Define helper functions (if needed) for conditional variables. */

/* Student's code ends here. */

void cv_init(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    for (int i = 0; i < TCB_SIZE; i++) {
        condition->CVB[i].id = i;
        condition->CVB[i].sp = NULL;
        condition->CVB[i].status = THREAD_UNUSED;
        condition->CVB[i].entry_func = NULL;
        condition->CVB[i].entry_args = NULL;
    }
    
    condition->cond = 0;
    condition->tail = 0;
    /* Student's code ends here. */
}

void cv_wait(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    // enqueue at the tail so cv_signal wakes waiters in FIFO (arrival) order,
    // instead of always the lowest CVB index
    int slot = condition->tail;
    condition->CVB[slot] = TCB[current_idx];
    condition->CVB[slot].status = THREAD_WAITING;
    condition->tail = (condition->tail + 1) % TCB_SIZE;

    TCB[current_idx].status = THREAD_WAITING;
    thread_yield();
    /* Student's code ends here. */
}

void cv_signal(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    // dequeue from the head: wakes the longest-waiting thread
    int slot = condition->cond;
    if (condition->CVB[slot].status != THREAD_WAITING) return;

    int original_idx = condition->CVB[slot].id;
    TCB[original_idx].status = THREAD_READY;
    condition->CVB[slot].status = THREAD_UNUSED;
    condition->cond = (condition->cond + 1) % TCB_SIZE;
    /* Student's code ends here. */
}

#define BUF_SIZE 3
void* buffer[BUF_SIZE];
int count = 0;
int head = 0, tail = 0;
struct cv nonempty, nonfull;

void produce(void* arg) {
    for (int i = 0; i < 10; i++) {
        while (count == BUF_SIZE) cv_wait(&nonfull);
        /* At this point, the buffer is not full. */

        /* Student's code goes here (Cooperative Threads). */
        /* Print out the producer ID with the arg pointer. */
        printf("Producer ID %d \n\r", *(int *) arg);
        /* Student's code ends here. */

        buffer[tail] = arg;
        tail = (tail + 1) % BUF_SIZE;
        count += 1;
        cv_signal(&nonempty);
    }
}

void consume(void *arg) {
    while (1) {
        while (count == 0) cv_wait(&nonempty);
        /* At this point, the buffer is not empty. */

        /* Student's code goes here (Cooperative Threads). */
        /* Print out the consumer ID with the arg pointer. */
        printf("Consumer ID %d \n\r", *(int *) arg);
        /* Student's code ends here. */

        void* result = buffer[head];
        head = (head + 1) % BUF_SIZE;
        count -= 1;
        cv_signal(&nonfull);
    }
}

void child(void* arg) {
    for (int i = 0; i < 10; i++) {
        printf("%s is in for loop i=%d\n\r", arg, i);
        thread_yield();
    }
}

// int main() {
//     thread_init();
//     thread_create(child, "Child thread");
//     for (int i = 0; i < 10; i++) {
//         printf("Main thread is in for loop i=%d\n\r", i);
//         thread_yield();
//     }
//     thread_exit();
// }

 int main() {
     thread_init();
     int size = 10;
     int ID[size];
     for (int i = 0; i < size; i++) ID[i] = i;

     for (int i = 0; i < size; i++)
         thread_create(consume, ID + i);

     for (int i = 0; i < size; i++)
         thread_create(produce, ID + i);

     printf("main thread exits\n\r");
     thread_exit();

    /* The control flow should NEVER get here. If the main thread is the last to
     * call thread_exit(), thread_exit() should terminate the program by calling
     * the _end() in thread.s.
     * If the main thread is not the last, thread_exit() will switch the context
     * to another thread. Later, when all the threads have called thread_exit(),
     * the last one calling it should then call _end() within thread_exit(). */
}
