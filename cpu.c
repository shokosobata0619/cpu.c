#include "oslabs.h"

/* -------------------- PRIORITY PREEMPTIVE (PP) ARRIVAL -------------------- */

struct PCB handle_process_arrival_pp(struct PCB ready_queue[QUEUEMAX],
                                     int *queue_cnt,
                                     struct PCB current_process,
                                     struct PCB new_process,
                                     int timestamp) {
    // Build NULLPCB for comparisons if needed
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    // If there is no currently running process
    if (current_process.process_id == 0 &&
        current_process.arrival_timestamp == 0 &&
        current_process.total_bursttime == 0 &&
        current_process.execution_starttime == 0 &&
        current_process.execution_endtime == 0 &&
        current_process.remaining_bursttime == 0 &&
        current_process.process_priority == 0) {

        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;
        return new_process;
    }

    // There is a current process; compare priorities
    // smaller process_priority value => higher priority
    if (new_process.process_priority >= current_process.process_priority) {
        // New process has equal or LOWER priority (numerically >=): just enqueue it
        new_process.execution_starttime = 0;
        new_process.execution_endtime = 0;
        new_process.remaining_bursttime = new_process.total_bursttime;

        ready_queue[*queue_cnt] = new_process;
        *queue_cnt = *queue_cnt + 1;

        return current_process;
    } else {
        // New process has HIGHER priority (numerically smaller): preempt
        // Adjust remaining time of current_process
        int elapsed = timestamp - current_process.execution_starttime;
        if (elapsed < 0) {
            elapsed = 0;
        }
        int new_rbt = current_process.remaining_bursttime - elapsed;
        if (new_rbt < 0) {
            new_rbt = 0;
        }
        current_process.remaining_bursttime = new_rbt;
        current_process.execution_endtime = 0;
        // Note: execution_starttime left as is per spec/sample

        // Put preempted process into ready queue
        ready_queue[*queue_cnt] = current_process;
        *queue_cnt = *queue_cnt + 1;

        // Start executing new_process
        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;

        return new_process;
    }
}

/* -------------------- PRIORITY PREEMPTIVE (PP) COMPLETION -------------------- */

struct PCB handle_process_completion_pp(struct PCB ready_queue[QUEUEMAX],
                                        int *queue_cnt,
                                        int timestamp) {
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    if (*queue_cnt == 0) {
        return nullpcb;
    }

    // Find process with highest priority (smallest priority value)
    int best_index = 0;
    int best_priority = ready_queue[0].process_priority;
    int best_arrival = ready_queue[0].arrival_timestamp;

    for (int i = 1; i < *queue_cnt; i++) {
        if (ready_queue[i].process_priority < best_priority) {
            best_priority = ready_queue[i].process_priority;
            best_arrival = ready_queue[i].arrival_timestamp;
            best_index = i;
        } else if (ready_queue[i].process_priority == best_priority &&
                   ready_queue[i].arrival_timestamp < best_arrival) {
            // tie-breaker: earliest arrival
            best_arrival = ready_queue[i].arrival_timestamp;
            best_index = i;
        }
    }

    struct PCB next = ready_queue[best_index];

    // Remove from ready_queue by shifting left
    for (int i = best_index; i < *queue_cnt - 1; i++) {
        ready_queue[i] = ready_queue[i + 1];
    }
    *queue_cnt = *queue_cnt - 1;

    // Set execution times for next process
    next.execution_starttime = timestamp;
    next.execution_endtime = timestamp + next.remaining_bursttime;

    return next;
}

/* -------------------- SRTP ARRIVAL -------------------- */

struct PCB handle_process_arrival_srtp(struct PCB ready_queue[QUEUEMAX],
                                       int *queue_cnt,
                                       struct PCB current_process,
                                       struct PCB new_process,
                                       int timestamp) {
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    // If CPU is idle
    if (current_process.process_id == 0 &&
        current_process.arrival_timestamp == 0 &&
        current_process.total_bursttime == 0 &&
        current_process.execution_starttime == 0 &&
        current_process.execution_endtime == 0 &&
        current_process.remaining_bursttime == 0 &&
        current_process.process_priority == 0) {

        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;
        return new_process;
    }

    // Compare new_process total_bursttime with current remaining_bursttime
    if (new_process.total_bursttime >= current_process.remaining_bursttime) {
        // New is not shorter: enqueue it
        new_process.execution_starttime = 0;
        new_process.execution_endtime = 0;
        new_process.remaining_bursttime = new_process.total_bursttime;

        ready_queue[*queue_cnt] = new_process;
        *queue_cnt = *queue_cnt + 1;

        return current_process;
    } else {
        // New has shorter burst: preempt current
        int elapsed = timestamp - current_process.execution_starttime;
        if (elapsed < 0) {
            elapsed = 0;
        }
        int new_rbt = current_process.remaining_bursttime - elapsed;
        if (new_rbt < 0) {
            new_rbt = 0;
        }
        current_process.remaining_bursttime = new_rbt;
        current_process.execution_starttime = 0;
        current_process.execution_endtime = 0;

        // Add preempted current to ready queue
        ready_queue[*queue_cnt] = current_process;
        *queue_cnt = *queue_cnt + 1;

        // Start new_process
        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;

        return new_process;
    }
}

/* -------------------- SRTP COMPLETION -------------------- */

struct PCB handle_process_completion_srtp(struct PCB ready_queue[QUEUEMAX],
                                          int *queue_cnt,
                                          int timestamp) {
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    if (*queue_cnt == 0) {
        return nullpcb;
    }

    // Find process with smallest remaining_bursttime (tie-break: earliest arrival)
    int best_index = 0;
    int best_rbt = ready_queue[0].remaining_bursttime;
    int best_arrival = ready_queue[0].arrival_timestamp;

    for (int i = 1; i < *queue_cnt; i++) {
        if (ready_queue[i].remaining_bursttime < best_rbt) {
            best_rbt = ready_queue[i].remaining_bursttime;
            best_arrival = ready_queue[i].arrival_timestamp;
            best_index = i;
        } else if (ready_queue[i].remaining_bursttime == best_rbt &&
                   ready_queue[i].arrival_timestamp < best_arrival) {
            best_arrival = ready_queue[i].arrival_timestamp;
            best_index = i;
        }
    }

    struct PCB next = ready_queue[best_index];

    // Remove from queue
    for (int i = best_index; i < *queue_cnt - 1; i++) {
        ready_queue[i] = ready_queue[i + 1];
    }
    *queue_cnt = *queue_cnt - 1;

    // Set execution times for next
    next.execution_starttime = timestamp;
    next.execution_endtime = timestamp + next.remaining_bursttime;

    return next;
}

/* -------------------- ROUND ROBIN (RR) ARRIVAL -------------------- */

struct PCB handle_process_arrival_rr(struct PCB ready_queue[QUEUEMAX],
                                     int *queue_cnt,
                                     struct PCB current_process,
                                     struct PCB new_process,
                                     int timestamp,
                                     int time_quantum) {
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    // If CPU is idle
    if (current_process.process_id == 0 &&
        current_process.arrival_timestamp == 0 &&
        current_process.total_bursttime == 0 &&
        current_process.execution_starttime == 0 &&
        current_process.execution_endtime == 0 &&
        current_process.remaining_bursttime == 0 &&
        current_process.process_priority == 0) {

        new_process.execution_starttime = timestamp;
        int slice = (new_process.total_bursttime < time_quantum)
                    ? new_process.total_bursttime
                    : time_quantum;
        new_process.execution_endtime = timestamp + slice;
        new_process.remaining_bursttime = new_process.total_bursttime;

        return new_process;
    }

    // Otherwise, just enqueue new_process
    new_process.execution_starttime = 0;
    new_process.execution_endtime = 0;
    new_process.remaining_bursttime = new_process.total_bursttime;

    ready_queue[*queue_cnt] = new_process;
    *queue_cnt = *queue_cnt + 1;

    return current_process;
}

/* -------------------- ROUND ROBIN (RR) COMPLETION -------------------- */

struct PCB handle_process_completion_rr(struct PCB ready_queue[QUEUEMAX],
                                        int *queue_cnt,
                                        int timestamp,
                                        int time_quantum) {
    struct PCB nullpcb;
    nullpcb.process_id = 0;
    nullpcb.arrival_timestamp = 0;
    nullpcb.total_bursttime = 0;
    nullpcb.execution_starttime = 0;
    nullpcb.execution_endtime = 0;
    nullpcb.remaining_bursttime = 0;
    nullpcb.process_priority = 0;

    if (*queue_cnt == 0) {
        return nullpcb;
    }

    // Pick process with earliest arrival_timestamp
    int best_index = 0;
    int best_arrival = ready_queue[0].arrival_timestamp;

    for (int i = 1; i < *queue_cnt; i++) {
        if (ready_queue[i].arrival_timestamp < best_arrival) {
            best_arrival = ready_queue[i].arrival_timestamp;
            best_index = i;
        }
    }

    struct PCB next = ready_queue[best_index];

    // Remove from queue
    for (int i = best_index; i < *queue_cnt - 1; i++) {
        ready_queue[i] = ready_queue[i + 1];
    }
    *queue_cnt = *queue_cnt - 1;

    // Set next time slice
    next.execution_starttime = timestamp;
    int slice = (next.remaining_bursttime < time_quantum)
                ? next.remaining_bursttime
                : time_quantum;
    next.execution_endtime = timestamp + slice;

    return next;
}
