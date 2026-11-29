/*
 * schedulerLCFS.c
 *
 * Authors: Mackenzie Nelson, Neha Valamkonda
 *
 * Last-Come, First-Served: non-preemptive. When the CPU frees up, the most
 * recently arrived waiting job runs next.
 *
 * The waiting queue is an unsorted list, which pushes new jobs at the head,
 * so the head is always the newest waiting job.
 */

#include <stdint.h>
#include <stdlib.h>
#include "scheduler.h"
#include "job.h"
#include "linked_list.h"

typedef struct {
    list_t* jobQueue;   /* jobs that have arrived but not started */
    job_t*  currentJob; /* the running job, or NULL when idle */
} scheduler_LCFS_t;

void* schedulerLCFSCreate()
{
    scheduler_LCFS_t* info = malloc(sizeof(scheduler_LCFS_t));
    if (info == NULL) {
        return NULL;
    }

    info->jobQueue = list_create(NULL);
    if (info->jobQueue == NULL) {
        free(info);
        return NULL;
    }

    info->currentJob = NULL;
    return info;
}

void schedulerLCFSDestroy(void* schedulerInfo)
{
    scheduler_LCFS_t* info = (scheduler_LCFS_t*)schedulerInfo;
    if (info == NULL) {
        return;
    }

    list_destroy(info->jobQueue);
    free(info);
}

/* A new job starts immediately if the CPU is idle; otherwise it waits. */
void schedulerLCFSScheduleJob(void* schedulerInfo, scheduler_t* scheduler, job_t* job, uint64_t currentTime)
{
    scheduler_LCFS_t* info = (scheduler_LCFS_t*)schedulerInfo;

    if (info->currentJob == NULL) {
        info->currentJob = job;
        schedulerScheduleNextCompletion(scheduler, currentTime + jobGetJobTime(job));
    } else {
        list_insert(info->jobQueue, job);
    }
}

/* The running job is done. Start the newest waiting job, if any. */
job_t* schedulerLCFSCompleteJob(void* schedulerInfo, scheduler_t* scheduler, uint64_t currentTime)
{
    scheduler_LCFS_t* info = (scheduler_LCFS_t*)schedulerInfo;

    job_t* completedJob = info->currentJob;
    info->currentJob = NULL;

    list_node_t* next = list_head(info->jobQueue);
    if (next != NULL) {
        job_t* job = (job_t*)list_data(next);
        list_remove(info->jobQueue, next);

        info->currentJob = job;
        schedulerScheduleNextCompletion(scheduler, currentTime + jobGetJobTime(job));
    }

    return completedJob;
}
