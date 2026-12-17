#include "types.h"
#include "user.h"

struct sched_event events[TRACE_SIZE];

int main(int argc, char **argv){
  char *names[] = {"DISPATCH", "AGING", "BOOST_START", "BOOST_END"};
  int n = getschedtrace(events, argc > 1 ? atoi(argv[1]) : 20);

  for(int i = 0; i < n; i++){
    struct sched_event e = events[i];
    printf(1, "[%d] PID %d | %s | Q%d", e.tick, e.pid, names[e.type], e.from);
    if(e.type != DISPATCH)
      printf(1, " -> Q%d", e.to);
    printf(1, "\n");
  }
  exit();
}
