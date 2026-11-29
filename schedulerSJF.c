/*
 * schedulerSJF.c
 *
 * Authors: Mackenzie Nelson, Neha Valamkonda
 *
 * Shortest Job First: non-preemptive. When the CPU frees up, the waiting job
 * with the smallest total run time goes next. Ties go to the lower job ID.
 *
 * The waiting queue is a sorted list, so the head is always the next job.
 */

#include <stdint.h>
#include <stdlib.h>
#include "scheduler.h"
#include "job.h"
#include "linked_list.h"

/* Orders jobs by run time, then by job ID. */
static int schedulerSJFCompare(void* data1, void* data2)
{
    job_t* a = (job_t*)data1;
    job_t* b = (job_t*)data2;

    if (jobGetJobTime(a) < jobGetJobTime(b)) return -1;
    if (jobGetJobTime(a) > jobGetJobTime(b)) return 1;
    if (jobGetId(a) < jobGetId(b)) return -1;
    if (jobGetId(a) > jobGetId(b)) return 1;
    return 0;
}

typedef struct {
    list_t* jobQueue;   /* waiting jobs, shortest first */
    job_t*  currentJob; /* the running job, or NULL when idle */
} scheduler_SJF_t;

void* schedulerSJFCreate()
{
    scheduler_SJF_t* info = malloc(sizeof(scheduler_SJF_t));
    if (info == NULL) {
        return NULL;
    }

    info->jobQueue = list_create(schedulerSJFCompare);
    if (info->jobQueue == NULL) {
        free(info);
        return NULL;
    }

    info->currentJob = NULL;
    return info;
}

void schedulerSJFDestroy(void* schedulerInfo)
{
    scheduler_SJF_t* info = (scheduler_SJF_t*)schedulerInfo;
    if (info == NULL) {
        return;
    }

    list_destroy(info->jobQueue);
    free(info);
}

/* A new job starts immediately if the CPU is idle; otherwise it waits.
 * Non-preemptive, so a shorter arrival never interrupts the running job. */
void schedulerSJFScheduleJob(void* schedulerInfo, scheduler_t* scheduler, job_t* job, uint64_t currentTime)
{
    scheduler_SJF_t* info = (scheduler_SJF_t*)schedulerInfo;

    if (info->currentJob == NULL) {
        info->currentJob = job;
        schedulerScheduleNextCompletion(scheduler, currentTime + jobGetJobTime(job));
    } else {
        list_insert(info->jobQueue, job);
    }
}

/* The running job is done. Start the shortest waiting job, if any. */
job_t* schedulerSJFCompleteJob(void* schedulerInfo, scheduler_t* scheduler, uint64_t currentTime)
{
    scheduler_SJF_t* info = (scheduler_SJF_t*)schedulerInfo;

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
