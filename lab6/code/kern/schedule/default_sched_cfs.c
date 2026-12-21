#include <default_sched.h>
#include <ready_list.h>

static void cfs_init(struct run_queue *rq)
{
    ready_init(rq);
    rq->min_vruntime = 0;
}

static void cfs_enqueue(struct run_queue *rq, struct proc_struct *p)
{
    // New tasks start at zero. A returning sleeper keeps any service ahead.
    if (p->vruntime < rq->min_vruntime)
        p->vruntime = rq->min_vruntime;
    ready_append(rq, p);
}

static struct proc_struct *least_service(struct run_queue *rq)
{
    list_entry_t *head = &rq->run_list;
    struct proc_struct *best = NULL;
    for (list_entry_t *e = list_next(head); e != head; e = list_next(e))
    {
        struct proc_struct *p = le2proc(e, run_link);
        if (!best || p->vruntime < best->vruntime)
            best = p;
    }
    return best;
}

static void advance_min(struct run_queue *rq, uint64_t value)
{
    if (value > rq->min_vruntime)
        rq->min_vruntime = value;
}

static struct proc_struct *cfs_pick_next(struct run_queue *rq)
{
    // At schedule() the previous runner has rejoined the queue or left it.
    struct proc_struct *next = least_service(rq);
    if (next)
        advance_min(rq, next->vruntime);
    return next;
}

static void cfs_proc_tick(struct run_queue *rq, struct proc_struct *p)
{
    // sched_class_proc_tick excludes idle. One tick is the minimum service.
    uint32_t weight = p->lab6_priority ? p->lab6_priority : 1;
    uint32_t step = 1024U / weight;
    p->vruntime += step ? step : 1;
    struct proc_struct *best = least_service(rq);
    if (best && best->vruntime < p->vruntime)
    {
        advance_min(rq, best->vruntime);
        p->need_resched = 1;
    }
    else
        advance_min(rq, p->vruntime);
}

struct sched_class cfs_sched_class = {
    .name = "CFS_scheduler",
    .init = cfs_init,
    .enqueue = cfs_enqueue,
    .dequeue = ready_remove,
    .pick_next = cfs_pick_next,
    .proc_tick = cfs_proc_tick,
};
