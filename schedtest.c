#include "types.h"
#include "user.h"

struct sched_event events[TRACE_SIZE];
int pid[6];

struct job {
  int queue, priority, weight, group, tickets;
  int until;
};

void report(int start, int duration, int jobs){
  char *names[] = {"DISPATCH", "AGING", "BOOST_START", "BOOST_END"};
  int cpu[6] = {0}, turns[6] = {0};
  int n = getschedtrace(events, TRACE_SIZE);
  int end = start + duration;
  int parent = getpid();

  printf(1, "[%d,%d) ", start, end);
  for(int i = 0; i < n; i++){
    struct sched_event e = events[i];
    if(e.tick < start || e.tick >= end)
      continue;
    int t = e.tick - start;
    int j;
    for(j = 0; j < jobs && pid[j] != e.pid; j++)
      ;
    if(j == jobs){
      if(e.pid == parent && t > 0)
        printf(1, "%d:parentQ%d ", t, e.from);
      continue;
    }
    if(e.type != DISPATCH){
      printf(1, "%d:P%d %s %d->%d ", t, j+1, names[e.type], e.from, e.to);
      continue;
    }
    int next = i+1;
    while(next < n && events[next].type != DISPATCH)
      next++;
    int stop = next < n ? events[next].tick : end;
    cpu[j] += (stop < end ? stop : end) - e.tick;
    turns[j]++;
    if(t < 16 || (duration == 600 && t >= 298 && t < 306) ||
       (duration == 130 && t >= 109 && t < 116) ||
       (i > 0 && events[i-1].type != DISPATCH))
      printf(1, "%d:P%dQ%d ", t, j+1, e.from);
  }
  printf(1, "\nticks/turns");
  for(int j = 0; j < jobs; j++)
    printf(1, " P%d=%d/%d", j+1, cpu[j], turns[j]);
  printf(1, "\n");
}

void run(char *name, struct job *jobs, int n, int duration){
  int late[2], gate[2], start;
  int delayed = 0, delay = 0;

  if(!strcmp(name, "closed")){
    delayed = 2;
    delay = 110;
  } else if(!strcmp(name, "fifo")){
    delayed = 1;
    delay = 1;
  }
  printf(1, "%s ", name);
  pipe(late);
  pipe(gate);
  for(int i = 0; i < n; i++){
    struct job j = jobs[i];
    int p = fork();
    if(p == 0){
      int input = i < n - delayed ? gate[0] : late[0];
      read(input, &start, sizeof(start));
      if(i == 0 && delayed){
        while(uptime() < start + delay)
          ;
        for(int k = 0; k < delayed; k++)
          write(late[1], &start, sizeof(start));
      }
      int end = start + (j.until ? j.until : duration);
      while(uptime() < end)
        ;
      exit();
    }
    pid[i] = p;
    if(p < 0 || setpriority(p, j.priority) || setweight(p, j.weight) ||
       setgroup(p, j.group) || settickets(p, j.tickets) || setqueue(p, j.queue)){
      printf(1, "setup failed\n");
      exit();
    }
  }
  sleep(2);
  start = uptime();
  for(int i = 0; i < n - delayed; i++)
    write(gate[1], &start, sizeof(start));
  if(!strcmp(name, "interrupt"))
    sleep(1);
  while(wait() != -1)
    ;
  close(gate[0]);
  close(gate[1]);
  close(late[0]);
  close(late[1]);
  report(start, duration, n);
}

int main(void){
  int me = getpid();
  struct sched_info info;
  struct job priority[] = {{0,1,1,0,10,5}, {0,3,1,0,10,10}, {0,5,1,0,10}};
  struct job equal[] = {{0,3,1,0,10}, {0,3,1,0,10}, {0,3,1,0,10}};
  struct job fair[] = {
    {2,5,1,1,10}, {2,5,1,1,10}, {2,5,1,1,10}, {2,5,1,1,10},
    {2,5,1,2,10}, {2,5,1,2,10}
  };
  struct job share[] = {{1,5,1,0,10}, {1,5,2,0,20}, {1,5,3,0,30}};
  struct job order[] = {{0,1,1,0,10,3}, {1,5,1,0,10,7},
                        {2,5,1,0,10,10}, {3,5,1,0,10}};
  struct job pair[] = {{0,1,1,0,10}, {3,1,1,0,10}, {3,5,1,0,10}, {3,5,1,0,10}};

  printf(1, "ViceOS %d\n", VICE_VERSION);
  if(setqueue(me, 4) != -1 || setpriority(me, -1) != -1 ||
     setweight(me, 5) != -1 || setgroup(me, 8) != -1 ||
     settickets(me, 0) != -1 || getschedinfo(-1, &info) != -1 ||
     getschedinfo(me, 0) != -1 || getschedinfo(me, &info) != 0){
    printf(1, "argument check failed\n");
    exit();
  }
  printf(1, "defaults %d %d %d %d %d\n", info.queue, info.priority,
         info.weight, info.group_id, info.tickets);
  setqueue(me, 3);
  setweight(me, 3);
  setgroup(me, 4);
  settickets(me, 42);
  setqueue(me, 1);
  getschedinfo(me, &info);
  printf(1, "moved %d %d %d %d %d\n", info.queue, info.priority,
         info.weight, info.group_id, info.tickets);
  sleep(1);
  int start = uptime();
  while(uptime() < start + 13)
    ;
  setqueue(me, 0);
  setpriority(me, 0);
  pid[0] = me;
  report(start, 13, 1);
  if(VICE_VERSION == 1){
    run("priority", priority, 3, 15);
    run("equal", equal, 3, 15);
    run("weighted", share, 3, 120);
    run("interrupt", share, 3, 24);
    run("fair", fair, 6, 120);
    for(int i = 0; i < 3; i++)
      share[i].queue = 3;
    run("lottery", share, 3, 60);
    for(int i = 0; i < 3; i++)
      run("lottery", share, 3, 1200);
    run("order", order, 4, 14);
  }
  if(VICE_VERSION == 2)
    run("closed", fair, 6, 130);
  if(VICE_VERSION == 3)
    run("fifo", pair, 4, 260);
  run("same", pair, 2, 600);
  pair[1].priority = 5;
  run("lower", pair, 2, 600);
  pair[1].queue = 0;
  run("inside", pair, 2, 600);
  int n = getschedtrace(events, TRACE_SIZE);
  for(int i = 1; i < n; i++)
    if(events[i].tick < events[i-1].tick)
      printf(1, "trace out of order\n");
  printf(1, "history %d events, ticks %d to %d\n",
         n, events[0].tick, events[n-1].tick);
  exit();
}
