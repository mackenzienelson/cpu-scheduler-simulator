/*
 * schedulerFCFS.c
 *
 * Authors: Mackenzie Nelson, Neha Valamkonda
 *
 * First-Come, First-Served: non-preemptive. Jobs run to completion in the
 * order they arrived.
 *
 * The waiting queue is an unsorted list, which pushes new jobs at the head.
 * Taking the next job from the tail therefore gives the oldest waiting job.
 */

#include <stdint.h>
#include <stdlib.h>
#include "scheduler.h"
#include "job.h"
#include "linked_list.h"

typedef struct {
    list_t* jobQueue;   /* jobs that have arrived but not started */
    job_t*  currentJob; /* the running job, or NULL when idle */
} scheduler_FCFS_t;

void* schedulerFCFSCreate()
{
    scheduler_FCFS_t* info = malloc(sizeof(scheduler_FCFS_t));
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

void schedulerFCFSDestroy(void* schedulerInfo)
{
    scheduler_FCFS_t* info = (scheduler_FCFS_t*)schedulerInfo;
    if (info == NULL) {
        return;
    }

    list_destroy(info->jobQueue);
    free(info);
}

/* A new job starts immediately if the CPU is idle; otherwise it waits. */
void schedulerFCFSScheduleJob(void* schedulerInfo, scheduler_t* scheduler, job_t* job, uint64_t currentTime)
{
    scheduler_FCFS_t* info = (scheduler_FCFS_t*)schedulerInfo;

    if (info->currentJob == NULL) {
        info->currentJob = job;
        schedulerScheduleNextCompletion(scheduler, currentTime + jobGetJobTime(job));
    } else {
        list_insert(info->jobQueue, job);
    }
}

/* The running job is done. Start the oldest waiting job, if any. */
job_t* schedulerFCFSCompleteJob(void* schedulerInfo, scheduler_t* scheduler, uint64_t currentTime)
{
    scheduler_FCFS_t* info = (scheduler_FCFS_t*)schedulerInfo;

    job_t* completedJob = info->currentJob;
    info->currentJob = NULL;

    list_node_t* next = list_tail(info->jobQueue);
    if (next != NULL) {
        job_t* job = (job_t*)list_data(next);
        list_remove(info->jobQueue, next);

        info->currentJob = job;
        schedulerScheduleNextCompletion(scheduler, currentTime + jobGetJobTime(job));
    }

    return completedJob;
}
