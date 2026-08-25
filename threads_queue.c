#include "thread_queue.h"
#include "print.c"

/* Student's code goes here (Cooperative Threads). */
/* Define the TCB and helper functions (if needed) for multi-threading. */
SLIST_HEAD(TCB, thread) TCB;
struct thread *current_thread;
int queue_size;

void clean_threads() {
  struct thread *t,*tmp;
  
  SLIST_FOREACH_SAFE(t, &TCB, next, tmp) {
    if (t->status == THREAD_ZOMBIE && t != current_thread) {
      SLIST_REMOVE(&TCB, t, thread, next);
      if (t->id != 0){ 
        free(t->stack_base);
        free(t);
      }
    }
  }
}

const char *status_to_string(enum thread_status status) {
  switch (status) {
    case THREAD_UNUSED:
      return "THREAD_UNUSED";
    case THREAD_RUNNING:
      return "THREAD_RUNNING";
    case THREAD_READY:
      return "THREAD_READY";
    case THREAD_ZOMBIE:
      return "THREAD_ZOMBIE";
    case THREAD_WAITING:
      return "THREAD_WAITING";
    default:
      return "UNKNOWN";
  }
}

void print_queue() {
  struct thread * iter;
  SLIST_FOREACH(iter, &TCB, next) printf("thread %d, status: %s % ->\n", iter->id, status_to_string(iter->status));
}

/* Student's code ends here. */

void thread_init() {
  SLIST_INIT(&TCB);

  struct thread *main = malloc(sizeof(struct thread));
  main->id = 0;
  main->sp = NULL;
  main->stack_base = NULL;
  main->entry_func = NULL;
  main->entry_args = NULL;
  main->status = THREAD_RUNNING;

  SLIST_INSERT_HEAD(&TCB, main, next);
  queue_size++;
  current_thread = main;
}

void ctx_entry() {
  current_thread->status = THREAD_RUNNING;
  current_thread->entry_func(current_thread->entry_args);
  thread_exit();
}

void thread_create(void (*entry)(void*arg), void *arg) {
  struct thread* caller_thread = current_thread; 

  struct thread *child_thread = malloc(sizeof(struct thread));
  char* child_stack = malloc(STACK_SIZE);
  child_thread->id = queue_size;
  child_thread->sp = child_stack + STACK_SIZE;
  child_thread->stack_base = child_stack;
  child_thread->entry_func = entry;
  child_thread->entry_args = arg;
  SLIST_INSERT_HEAD(&TCB, child_thread, next);
  queue_size++;


  caller_thread->status = THREAD_READY;
  current_thread = child_thread;
  ctx_start(&caller_thread->sp, child_thread->sp);

  current_thread = caller_thread;
  current_thread->status = THREAD_RUNNING;

  clean_threads();
  return;
}

void thread_yield() {
  struct thread* iter = NULL;
  struct thread* thread_switch = NULL;
  struct thread* caller_thread = current_thread;

  SLIST_FOREACH(iter, &TCB, next) {
    if (iter->status == THREAD_READY) {
      thread_switch = iter;
      break;
    }
  }

  if (!thread_switch && (current_thread->status != THREAD_ZOMBIE && current_thread->status != THREAD_WAITING)) return; 
  else if (!thread_switch && (current_thread->status == THREAD_ZOMBIE || current_thread->status == THREAD_WAITING)) _end();

  if (caller_thread->status == THREAD_RUNNING)
    caller_thread->status = THREAD_READY;

  thread_switch->status = THREAD_RUNNING;
  ctx_switch(&caller_thread->sp, thread_switch->sp);

  if (caller_thread->status != THREAD_WAITING) {
    current_thread = caller_thread;
    current_thread->status = THREAD_RUNNING;
  }
  else {
    thread_yield();
  }
  clean_threads();
  return;
}

void thread_exit() {
  current_thread->status = THREAD_ZOMBIE;
  
  struct thread* iter = NULL;
  struct thread* thread_switch = NULL;
  struct thread* caller_thread = current_thread;

  SLIST_FOREACH(iter, &TCB, next) {
    if (iter->status == THREAD_READY) {
      thread_switch = iter;
      break;
    }
  }

  if (!thread_switch) _end();
  
  thread_switch->status = THREAD_RUNNING;
  current_thread = thread_switch;

  clean_threads();
  ctx_switch(&caller_thread->sp, current_thread->sp);
}

void cv_init(struct cv *condition) {
  TAILQ_INIT(&condition->cv_queue);
}

void cv_wait(struct cv *condition) {
  current_thread->status = THREAD_WAITING;
  SLIST_REMOVE(&TCB, current_thread, thread, next);
  TAILQ_INSERT_TAIL(&condition->cv_queue, current_thread, cv_next);
  thread_yield();

}

void cv_signal(struct cv *condition) {
  if (TAILQ_EMPTY(&condition->cv_queue))
    return;

  struct thread *t = TAILQ_FIRST(&condition->cv_queue);
  TAILQ_REMOVE(&condition->cv_queue, t, cv_next);
  t->status = THREAD_READY;
  SLIST_INSERT_HEAD(&TCB, t, next);
}

void child(void* arg) {
    for (int i = 0; i < 10; i++) {
        printf("%s is in for loop i=%d\n\r", arg, i);
        thread_yield();
    }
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

 int main() {
     thread_init();
     cv_init(&nonempty);
     cv_init(&nonfull);
     int size = 500;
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


// int main() {
//     thread_init();
//     thread_create(child, "Child thread");
//     for (int i = 0; i < 10; i++) {
//         printf("Main thread is in for loop i=%d\n\r", i);
//         thread_yield();
//     }
//     thread_exit();
// }