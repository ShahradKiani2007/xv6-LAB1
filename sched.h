#define VICE_VERSION 3

struct sched_info {
  int queue;
  int priority;
  int weight;
  int group_id;
  int tickets;
};
