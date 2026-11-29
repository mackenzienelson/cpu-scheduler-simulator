# CPU Scheduler Simulator

Four CPU scheduling policies (FCFS, LCFS, SJF, and MLFQ) written in C for an event-driven scheduling simulator, along with the generic doubly-linked list they all use as a job queue. Passes **100% of the course test suite** (46/46), with every trace also running clean under **Valgrind** (no leaks or memory errors).

## Overview

The simulator reads a trace of jobs (ID, arrival time, run time) and replays it as a stream of events. There are two kinds of event, and each scheduler only has to react to them:

- **Arrival:** a new job shows up. The scheduler either starts it or queues it.
- **Completion:** the job the scheduler said would finish next has finished (or, for MLFQ, its time slice has ended). The scheduler picks the next job and schedules its completion.

Only one completion is ever scheduled at a time. Preemptive policies cancel it and schedule a new one when a higher-priority job arrives.

## Scheduling Policies

| Policy | Preemptive | How the next job is chosen |
|---|---|---|
| **FCFS** (First-Come, First-Served) | No | The job that has been waiting longest |
| **LCFS** (Last-Come, First-Served) | No | The most recently arrived job |
| **SJF** (Shortest Job First) | No | The job with the smallest run time, with ties going to the lower ID |
| **MLFQ** (Multi-Level Feedback Queue) | Yes | The front job of the highest-priority level |

### MLFQ

- Every job starts at level 0 (highest priority) and runs for 1-unit time slices.
- A job that uses its whole slice without finishing drops one level and goes to the back of that level.
- A new arrival preempts the running job only if the running job has already been demoted. A level-0 job is never preempted.
- The simulator doesn't track remaining time, so the scheduler charges each job for the time it actually ran, including when it gets preempted partway through a slice.

Instead of keeping a separate queue per level, all waiting jobs go in a **single sorted list keyed by (level, sequence number)**. Each job gets a new, increasing sequence number every time it's queued, so jobs within a level stay in arrival order and the head of the list is always the next job to run. This reuses the same list as the other policies and avoids having to decide how many levels to allocate.

## Linked List

`linked_list.c` is a generic doubly-linked list that stores `void*` data and works in two modes:

- **Unsorted** (`compare == NULL`): inserts at the head in O(1). FCFS takes jobs from the tail (oldest first) and LCFS takes them from the head (newest first), so both use the same structure.
- **Sorted** (with a comparator): inserts before the first element that should come after the new one. Equal elements keep their insertion order, which is how SJF and MLFQ break ties correctly.

## Results

| Test group | Score |
|---|---|
| Linked list + FCFS + LCFS (each also run under Valgrind) | 32 / 32 |
| SJF + MLFQ (each also run under Valgrind) | 14 / 14 |

## Building and Running

```bash
make                  # builds ./simulator and ./linked_list_test
make test             # runs the full test suite, including Valgrind checks

# Run one trace by hand
./simulator traces/MLFQ_5.csv out.csv MLFQ
diff out.csv traces/MLFQ_5.csv.expected
```

Each line of a trace file is `job_id,arrival_time,run_time`. The output lists each job's ID and its completion time.

## Key Files

| File | Description |
|---|---|
| `linked_list.c` | Generic sorted/unsorted doubly-linked list |
| `schedulerFCFS.c` | First-Come, First-Served |
| `schedulerLCFS.c` | Last-Come, First-Served |
| `schedulerSJF.c` | Shortest Job First |
| `schedulerMLFQ.c` | Multi-Level Feedback Queue |
| `simulator.c`, `scheduler.c`, `trace.c`, `main.c` | Event-driven simulator and trace loader (provided by the course) |
| `traces/` | Test traces and their expected output |

## Acknowledgments

Built with [Neha Valamkonda](https://github.com/nehavalamkonda) for CMPSC 473 (Operating Systems) at Penn State, Fall 2026. The simulator framework, test harness, and traces were provided by the course.
