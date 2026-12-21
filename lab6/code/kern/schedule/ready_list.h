#ifndef __KERN_SCHEDULE_READY_LIST_H__
#define __KERN_SCHEDULE_READY_LIST_H__

#include <assert.h>
#include <proc.h>
#include <sched.h>

// Shared by policies that select from a stable arrival-ordered list.
static inline void ready_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->lab6_run_pool = NULL;
}

static inline void ready_append(struct run_queue *rq, struct proc_struct *p)
{
    assert(p->rq == NULL && list_empty(&p->run_link));
    list_add_before(&rq->run_list, &p->run_link);
    p->rq = rq;
    rq->proc_num++;
}

static inline void ready_remove(struct run_queue *rq, struct proc_struct *p)
{
    assert(p->rq == rq && rq->proc_num && !list_empty(&p->run_link));
    list_del_init(&p->run_link);
    p->rq = NULL;
    rq->proc_num--;
}

static inline void nonpreemptive_tick(struct run_queue *rq, struct proc_struct *p)
{
    // Explicit yield and blocking are handled by the common scheduler.
}

#endif
