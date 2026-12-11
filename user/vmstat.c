#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

int
main(void)
{
  struct vmstat stats;

  if (vmstat(&stats) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("Size: %d\n", (int)stats.sz);
  printf("Resident pages: %d\n", (int)stats.resident);
  printf("Lazy pages: %d\n", (int)stats.lazy);
  printf("Page table pages: %d\n", (int)stats.ptpages);
  printf("Free pages: %d\n", (int)stats.freepages);

  exit(0);
}