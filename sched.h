#define VICE_VERSION 3
#define TRACE_SIZE 4096

struct sched_info {
  int queue;
  int priority;
  int weight;
  int group_id;
  int tickets;
};

enum event_type { DISPATCH, AGING, BOOST_START, BOOST_END };

struct sched_event {
  int tick;
  int pid;
  enum event_type type;
  int from;
  int to;
};
