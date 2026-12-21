#ifdef SCHED_BENCH
#include <clock.h>
#include <proc.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <sync.h>

#define TASKS 3
#define CHUNKS 2000

struct workload {
    const char *name;
    int units[TASKS], arrival[TASKS], weight[TASKS];
};

static const struct workload cases[] = {
    {"equal",    {4,4,4}, {0,0,0}, {1,1,1}},
    {"mixed",    {8,2,1}, {0,0,0}, {1,1,1}},
    {"stagger",  {4,4,4}, {0,2,4}, {1,1,1}},
    {"weighted", {4,4,4}, {0,0,0}, {1,2,4}},
};

struct sample {
    struct proc_struct *p;
    int arrival, first, finish, run, wait, switches, shared;
};

static struct sample jobs[TASKS];
static const struct workload *load;
static size_t start;
static int finished;
static bool active;

static void release(int now)
{
    for (int i = 0; i < TASKS; ++i)
    {
        if (load->arrival[i] == now)
        {
            jobs[i].arrival = now;
            wakeup_proc(jobs[i].p);
        }
    }
}

// Account the interval that just ended before accepting arrivals at its end.
void bench_tick(void)
{
    if (!active)
        return;
    for (int i = 0; i < TASKS; ++i)
    {
        struct sample *j = &jobs[i];
        if (j->p == current)
        {
            j->run++;
            if (!finished)
                j->shared++;
        }
        else if (j->p->rq)
            j->wait++;
    }
    release(ticks - start);
}

void bench_switch_in(struct proc_struct *next)
{
    if (!active)
        return;
    for (int i = 0; i < TASKS; ++i)
    {
        struct sample *j = &jobs[i];
        if (next == j->p)
        {
            if (!j->switches)
                j->first = ticks - start;
            j->switches++;
        }
    }
}

static int worker(void *arg)
{
    int i = (int)(uintptr_t)arg;
    for (int n = 0; n < load->units[i] * CHUNKS; ++n)
    {
        for (volatile int k = 0; k < 10000; ++k)
            ;
        // Kernel threads have no user-mode trap return. Poll at a safe point.
        if (current->need_resched)
            schedule();
    }
    intr_disable();
    jobs[i].finish = ticks - start;
    if (++finished == TASKS)
    {
        active = 0;
        wakeup_proc(initproc);
    }
    do_exit(0);
    panic("benchmark worker returned");
}

static void run_case(const struct workload *test, int round)
{
    load = test;
    memset(jobs, 0, sizeof(jobs));
    finished = 0;
    for (int i = 0; i < TASKS; ++i)
    {
        int pid = kernel_thread(worker, (void *)(uintptr_t)i, 0);
        assert(pid > 0);
        struct proc_struct *p = jobs[i].p = find_proc(pid);
        assert(p && p->state == PROC_SLEEPING && !p->rq);
        p->lab6_priority = load->weight[i];
        p->expected_ticks = 5 * load->units[i];
    }

    bool saved;
    local_intr_save(saved);
    current->state = PROC_SLEEPING;
    current->wait_state = 0; // Only the last worker wakes the launcher.
    start = ticks;
    active = 1;
    release(0);
    schedule();
    local_intr_restore(saved);
    assert(!active && finished == TASKS);
    for (int i = 0; i < TASKS; ++i)
    {
        struct sample *j = &jobs[i];
        assert(j->switches && j->run + j->wait == j->finish - j->arrival);
        cprintf("BENCH %s %d %c %d %d %d %d %d %d %d\n",
                test->name, round, 'A' + i, j->arrival, j->first, j->finish,
                j->run, j->wait, j->switches, j->shared);
        assert(do_wait(j->p->pid, NULL) == 0);
    }
}

void sched_benchmark(void)
{
    for (int round = 1; round <= 3; ++round)
        for (int i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
            run_case(&cases[i], round);
}
#endif
