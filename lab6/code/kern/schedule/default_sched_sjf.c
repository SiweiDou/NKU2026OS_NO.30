#include <default_sched.h>
#include <ready_list.h>

static struct proc_struct *sjf_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    list_entry_t *head = &rq->run_list;
    for (list_entry_t *e = list_next(head); e != head; e = list_next(e))
    {
        struct proc_struct *p = le2proc(e, run_link);
        // Keep the earliest arrival on ties, including two unknown estimates.
        if (best == NULL || (p->expected_ticks &&
            (!best->expected_ticks || p->expected_ticks < best->expected_ticks)))
        {
            best = p;
        }
    }
    return best;
}

struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = ready_init,
    .enqueue = ready_append,
    .dequeue = ready_remove,
    .pick_next = sjf_pick_next,
    .proc_tick = nonpreemptive_tick,
};
