#include "kernel/types.h"
#include "user/user.h"

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

void thread_exit(void) __attribute__((noreturn));
void thread_yield(void);
extern void thread_switch(struct context *, struct context *);

#define MAX_THREADS 8
#define STACK_SIZE  8192

struct thread {
  struct context context;
  char stack[STACK_SIZE] __attribute__((aligned(16)));
  int state;
  void (*fn)(void *);
  void *arg;
};

struct mutex {
  int locked;
};

enum thread_state { FREE, RUNNING, RUNNABLE, EXITED };

struct thread threads[MAX_THREADS];
struct thread *current_thread;

static void thread_start(void);

void
thread_init(void)
{
  for (int i = 0; i < MAX_THREADS; i++)
    threads[i].state = FREE;

  current_thread = &threads[0];
  current_thread->state = RUNNING;
}

int
thread_create(void (*fn)(void *), void *arg)
{
  for (int i = 1; i < MAX_THREADS; i++) {
    if (threads[i].state == FREE) {
      threads[i].context = (struct context){0};
      threads[i].fn = fn;
      threads[i].arg = arg;
      threads[i].state = RUNNABLE;

      threads[i].context.sp = (uint64)&threads[i].stack[STACK_SIZE];
      threads[i].context.ra = (uint64)thread_start;

      return i;
    }
  }

  return -1;
}

static void
thread_start(void)
{
  current_thread->fn(current_thread->arg);
  thread_exit();
}

void
thread_yield(void)
{
  int current = current_thread - threads;

  for (int i = 1; i < MAX_THREADS; i++) {
    int next = (current + i) % MAX_THREADS;

    if (threads[next].state == RUNNABLE) {
      struct thread *previous = current_thread;

      if (current_thread->state == RUNNING)
        current_thread->state = RUNNABLE;

      current_thread = &threads[next];
      current_thread->state = RUNNING;

      thread_switch(&previous->context, &current_thread->context);
      return;
    }
  }
}

void
thread_exit(void)
{
  current_thread->state = EXITED;
  thread_yield();

  while (1)
    ;
}

int
thread_join(int tid)
{
  if (tid <= 0 || tid >= MAX_THREADS || tid == current_thread - threads)
    return -1;

  if (threads[tid].state == FREE)
    return -1;

  while (threads[tid].state != EXITED)
    thread_yield();

  threads[tid].state = FREE;
  return 0;
}

int
thread_self(void)
{
  return current_thread - threads;
}

void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1) != 0)
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}