#include "kernel/types.h"
#include "user/user.h"

void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
int thread_join(int tid);
int thread_self(void);

struct mutex {
  int locked;
};

void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

struct mutex test_mutex;
int counter = 0;

void
worker(void *arg)
{
  int id = (int)(uint64)arg;

  for (int i = 0; i < 3; i++) {
    printf("Thread %d: iteration %d\n", id, i);
    thread_yield();
  }
}

void
mutex_worker(void *arg)
{
  for (int i = 0; i < 100; i++) {
    mutex_lock(&test_mutex);
    counter++;
    mutex_unlock(&test_mutex);
    thread_yield();
  }
}

int
main(void)
{
  thread_init();

  int t1 = thread_create(worker, (void *)1);
  int t2 = thread_create(worker, (void *)2);

  thread_join(t1);
  thread_join(t2);

  int t3 = thread_create(worker, (void *)3);
  printf("New thread ID: %d\n", t3);

  printf("Invalid join: %d\n", thread_join(7));
  thread_join(t3);

  int m1 = thread_create(mutex_worker, 0);
  int m2 = thread_create(mutex_worker, 0);

  thread_join(m1);
  thread_join(m2);

  printf("Counter: %d\n", counter);

  printf("All threads finished\n");
  exit(0);
}