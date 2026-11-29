/*
 * schedulerMLFQ.c
 *
 * Authors: Mackenzie Nelson, Neha Valamkonda
 *
 * Multi-Level Feedback Queue: preemptive, with a 1-unit time slice.
 *
 *   - New jobs enter at level 0 (highest priority).
 *   - A job that uses its whole slice without finishing drops one level and
 *     goes to the back of that level.
 *   - The scheduler always runs the front job of the highest non-empty level.
 *   - A new level-0 arrival preempts a running job that has been demoted
 *     (level >= 1). A running level-0 job is never preempted.
 *
 * Instead of one queue per level, all waiting jobs live in a single sorted
 * list keyed by (level, sequence number). Every time a job is queued it gets
 * a fresh, increasing sequence number, so within a level the list stays in
 * arrival order and the head is always the next job to run.
 */

#include <stdint.h>
#include <stdlib.h>
#include "scheduler.h"
#include "job.h"
#include "linked_list.h"

/* A job plus the bookkeeping MLFQ needs to order it. */
typedef struct {
    job_t*   job;
    uint64_t level; /* priority level; 0 is highest */
    uint64_t seq;   /* position within its level; lower runs first */
} mlfq_entry_t;

/* Orders entries by level, then by sequence number. */
static int schedulerMLFQCompare(void* data1, void* data2)
{
    mlfq_entry_t* a = (mlfq_entry_t*)data1;
    mlfq_entry_t* b = (mlfq_entry_t*)data2;

    if (a->level < b->level) return -1;
    if (a->level > b->level) return 1;
    if (a->seq < b->seq) return -1;
    if (a->seq > b->seq) return 1;
    return 0;
}

static uint64_t minU64(uint64_t a, uint64_t b)
{
    return (a < b) ? a : b;
}

typedef struct {
    list_t*       jobQueue;         /* waiting entries, sorted by (level, seq) */
    mlfq_entry_t* currentEntry;     /* the running entry, or NULL when idle */
    uint64_t      currentStartTime; /* when the current slice began */
    uint64_t      nextSeq;          /* next sequence number to hand out */
} scheduler_MLFQ_t;

void* schedulerMLFQCreate()
{
    scheduler_MLFQ_t* info = malloc(sizeof(scheduler_MLFQ_t));
    if (info == NULL) {
        return NULL;
    }

    info->jobQueue = list_create(schedulerMLFQCompare);
    if (info->jobQueue == NULL) {
        free(info);
        return NULL;
    }

    info->currentEntry = NULL;
    info->currentStartTime = 0;
    info->nextSeq = 0;
    return info;
}

/* The list owns only its nodes, so free each entry before destroying it. */
void schedulerMLFQDestroy(void* schedulerInfo)
{
    scheduler_MLFQ_t* info = (scheduler_MLFQ_t*)schedulerInfo;
    if (info == NULL) {
        return;
    }

    for (list_node_t* node = list_head(info->jobQueue); node != NULL; node = list_next(node)) {
        free(list_data(node));
    }
    list_destroy(info->jobQueue);

    free(info->currentEntry);
    free(info);
}

/* Runs entry for one slice (or less, if it has under a unit left). */
static void schedulerMLFQStart(scheduler_MLFQ_t* info, scheduler_t* scheduler, mlfq_entry_t* entry, uint64_t currentTime)
{
    info->currentEntry = entry;
    info->currentStartTime = currentTime;

    uint64_t slice = minU64(1, jobGetRemainingTime(entry->job));
    schedulerScheduleNextCompletion(scheduler, currentTime + slice);
}

/* Subtracts the time the current entry has run in this slice. The simulator
 * does not track remaining time, so the scheduler has to. */
static uint64_t schedulerMLFQChargeCurrent(scheduler_MLFQ_t* info, uint64_t currentTime)
{
    job_t* job = info->currentEntry->job;
    uint64_t elapsed = currentTime - info->currentStartTime;
    uint64_t remaining = jobGetRemainingTime(job) - elapsed;

    jobSetRemainingTime(job, remaining);
    return remaining;
}

void schedulerMLFQScheduleJob(void* schedulerInfo, scheduler_t* scheduler, job_t* job, uint64_t currentTime)
{
    scheduler_MLFQ_t* info = (scheduler_MLFQ_t*)schedulerInfo;

    mlfq_entry_t* newEntry = malloc(sizeof(mlfq_entry_t));
    if (newEntry == NULL) {
        return;
    }
    newEntry->job = job;
    newEntry->level = 0;
    newEntry->seq = info->nextSeq++;

    if (info->currentEntry == NULL) {
        /* CPU is idle: run the new job right away. */
        schedulerMLFQStart(info, scheduler, newEntry, currentTime);
    } else if (info->currentEntry->level == 0) {
        /* Running job is already top priority: the new job waits. */
        list_insert(info->jobQueue, newEntry);
    } else {
        /* Running job was demoted: preempt it. It keeps its level and its
         * original sequence number, so it resumes ahead of later arrivals. */
        schedulerCancelNextCompletion(scheduler);
        schedulerMLFQChargeCurrent(info, currentTime);

        list_insert(info->jobQueue, info->currentEntry);
        info->currentEntry = NULL;

        schedulerMLFQStart(info, scheduler, newEntry, currentTime);
    }
}

/*
 * Called when a slice ends. That may mean the job finished, or just that it
 * used up its slice. Returns the finished job, or NULL if it only got demoted.
 */
job_t* schedulerMLFQCompleteJob(void* schedulerInfo, scheduler_t* scheduler, uint64_t currentTime)
{
    scheduler_MLFQ_t* info = (scheduler_MLFQ_t*)schedulerInfo;

    mlfq_entry_t* entry = info->currentEntry;
    uint64_t remaining = schedulerMLFQChargeCurrent(info, currentTime);
    info->currentEntry = NULL;

    job_t* finishedJob = NULL;
    if (remaining == 0) {
        finishedJob = entry->job;
        free(entry);
    } else {
        /* Used its whole slice: demote and send to the back of the new level. */
        entry->level++;
        entry->seq = info->nextSeq++;
        list_insert(info->jobQueue, entry);
    }

    list_node_t* next = list_head(info->jobQueue);
    if (next != NULL) {
        mlfq_entry_t* nextEntry = (mlfq_entry_t*)list_data(next);
        list_remove(info->jobQueue, next);
        schedulerMLFQStart(info, scheduler, nextEntry, currentTime);
    }

    return finishedJob;
}
