#include <default_sched.h>
#include <ready_list.h>

static struct proc_struct *fifo_pick_next(struct run_queue *rq)
{
    list_entry_t *head = &rq->run_list;
    return list_empty(head) ? NULL : le2proc(list_next(head), run_link);
}

struct sched_class fifo_sched_class = {
    .name = "FIFO_scheduler",
    .init = ready_init,
    .enqueue = ready_append,
    .dequeue = ready_remove,
    .pick_next = fifo_pick_next,
    .proc_tick = nonpreemptive_tick,
};
