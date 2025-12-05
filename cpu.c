/*
 * cpu.c - CPU Scheduling Algorithms Implementation
 * Contains six functions for three scheduling algorithms
 */

#include "oslabs.h"

/************************************************************
 * Helper Functions
 ************************************************************/

// Check if PCB is NULLPCB
int is_null_pcb(struct PCB pcb) {
    return (pcb.process_id == 0 &&
            pcb.arrival_timestamp == 0 &&
            pcb.total_bursttime == 0 &&
            pcb.execution_starttime == 0 &&
            pcb.execution_endtime == 0 &&
            pcb.remaining_bursttime == 0 &&
            pcb.process_priority == 0);
}

// Find index of process with highest priority (smallest number) in ready queue
int find_highest_priority(struct PCB ready_queue[], int queue_cnt) {
    if (queue_cnt == 0) return -1;
    
    int highest_index = 0;
    for (int i = 1; i < queue_cnt; i++) {
        if (ready_queue[i].process_priority < ready_queue[highest_index].process_priority) {
            highest_index = i;
        }
    }
    return highest_index;
}

// Find index of process with shortest remaining time in ready queue
int find_shortest_remaining_time(struct PCB ready_queue[], int queue_cnt) {
    if (queue_cnt == 0) return -1;
    
    int shortest_index = 0;
    for (int i = 1; i < queue_cnt; i++) {
        if (ready_queue[i].remaining_bursttime < ready_queue[shortest_index].remaining_bursttime) {
            shortest_index = i;
        }
    }
    return shortest_index;
}

// Find index of process with earliest arrival time in ready queue (FCFS)
int find_earliest_arrival(struct PCB ready_queue[], int queue_cnt) {
    if (queue_cnt == 0) return -1;
    
    int earliest_index = 0;
    for (int i = 1; i < queue_cnt; i++) {
        if (ready_queue[i].arrival_timestamp < ready_queue[earliest_index].arrival_timestamp) {
            earliest_index = i;
        }
    }
    return earliest_index;
}

// Remove process at specified index from queue
struct PCB remove_from_queue(struct PCB ready_queue[], int *queue_cnt, int index) {
    struct PCB removed = ready_queue[index];
    
    // Shift elements forward
    for (int i = index; i < (*queue_cnt) - 1; i++) {
        ready_queue[i] = ready_queue[i + 1];
    }
    
    (*queue_cnt)--;
    return removed;
}

/************************************************************
 * Priority-based Preemptive Scheduling (PP)
 ************************************************************/

struct PCB handle_process_arrival_pp(struct PCB ready_queue[QUEUEMAX], 
                                     int *queue_cnt, 
                                     struct PCB current_process, 
                                     struct PCB new_process, 
                                     int timestamp) {
    
    // Case 1: No currently running process
    if (is_null_pcb(current_process)) {
        // Set execution times for new process
        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;
        return new_process;
    }
    
    // Case 2: New process has lower or equal priority (Note: smaller number = higher priority)
    if (new_process.process_priority >= current_process.process_priority) {
        // Add new process to ready queue
        ready_queue[*queue_cnt] = new_process;
        // Set time info for process in queue
        ready_queue[*queue_cnt].execution_starttime = 0;
        ready_queue[*queue_cnt].execution_endtime = 0;
        ready_queue[*queue_cnt].remaining_bursttime = new_process.total_bursttime;
        (*queue_cnt)++;
        return current_process;
    }
    
    // Case 3: New process has higher priority (preemption)
    // Set execution times for new process
    new_process.execution_starttime = timestamp;
    new_process.execution_endtime = timestamp + new_process.total_bursttime;
    new_process.remaining_bursttime = new_process.total_bursttime;
    
    // Put current process into ready queue
    ready_queue[*queue_cnt] = current_process;
    // Adjust info for current process
    ready_queue[*queue_cnt].execution_endtime = 0;
    // Calculate remaining burst time for current process
    int time_executed = timestamp - current_process.execution_starttime;
    ready_queue[*queue_cnt].remaining_bursttime = current_process.remaining_bursttime - time_executed;
    // If calculated remaining time is negative, set to 0
    if (ready_queue[*queue_cnt].remaining_bursttime < 0) {
        ready_queue[*queue_cnt].remaining_bursttime = 0;
    }
    (*queue_cnt)++;
    
    return new_process;
}

struct PCB handle_process_completion_pp(struct PCB ready_queue[QUEUEMAX], 
                                        int *queue_cnt, 
                                        int timestamp) {
    
    // Case 1: Ready queue is empty
    if (*queue_cnt == 0) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Case 2: Ready queue not empty, select process with highest priority
    int highest_index = find_highest_priority(ready_queue, *queue_cnt);
    if (highest_index == -1) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Remove selected process
    struct PCB next_process = remove_from_queue(ready_queue, queue_cnt, highest_index);
    
    // Set execution times
    next_process.execution_starttime = timestamp;
    next_process.execution_endtime = timestamp + next_process.remaining_bursttime;
    
    return next_process;
}

/************************************************************
 * Shortest-Remaining-Time-Next Preemptive Scheduling (SRTP)
 ************************************************************/

struct PCB handle_process_arrival_srtp(struct PCB ready_queue[QUEUEMAX], 
                                       int *queue_cnt, 
                                       struct PCB current_process, 
                                       struct PCB new_process, 
                                       int timestamp) {
    
    // Case 1: No currently running process
    if (is_null_pcb(current_process)) {
        // Set execution times for new process
        new_process.execution_starttime = timestamp;
        new_process.execution_endtime = timestamp + new_process.total_bursttime;
        new_process.remaining_bursttime = new_process.total_bursttime;
        return new_process;
    }
    
    // Case 2: New process has longer or equal remaining time
    // Note: New process's remaining time is its total burst time (since it's new)
    if (new_process.total_bursttime >= current_process.remaining_bursttime) {
        // Add new process to ready queue
        ready_queue[*queue_cnt] = new_process;
        // Set time info for process in queue
        ready_queue[*queue_cnt].execution_starttime = 0;
        ready_queue[*queue_cnt].execution_endtime = 0;
        ready_queue[*queue_cnt].remaining_bursttime = new_process.total_bursttime;
        (*queue_cnt)++;
        return current_process;
    }
    
    // Case 3: New process has shorter remaining time (preemption)
    // Set execution times for new process
    new_process.execution_starttime = timestamp;
    new_process.execution_endtime = timestamp + new_process.total_bursttime;
    new_process.remaining_bursttime = new_process.total_bursttime;
    
    // Put current process into ready queue
    ready_queue[*queue_cnt] = current_process;
    // Adjust info for current process
    ready_queue[*queue_cnt].execution_starttime = 0;
    ready_queue[*queue_cnt].execution_endtime = 0;
    // Calculate remaining burst time for current process
    int time_executed = timestamp - current_process.execution_starttime;
    ready_queue[*queue_cnt].remaining_bursttime = current_process.remaining_bursttime - time_executed;
    // If calculated remaining time is negative, set to 0
    if (ready_queue[*queue_cnt].remaining_bursttime < 0) {
        ready_queue[*queue_cnt].remaining_bursttime = 0;
    }
    (*queue_cnt)++;
    
    return new_process;
}

struct PCB handle_process_completion_srtp(struct PCB ready_queue[QUEUEMAX], 
                                          int *queue_cnt, 
                                          int timestamp) {
    
    // Case 1: Ready queue is empty
    if (*queue_cnt == 0) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Case 2: Ready queue not empty, select process with shortest remaining time
    int shortest_index = find_shortest_remaining_time(ready_queue, *queue_cnt);
    if (shortest_index == -1) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Remove selected process
    struct PCB next_process = remove_from_queue(ready_queue, queue_cnt, shortest_index);
    
    // Set execution times
    next_process.execution_starttime = timestamp;
    next_process.execution_endtime = timestamp + next_process.remaining_bursttime;
    
    return next_process;
}

/************************************************************
 * Round Robin Scheduling (RR)
 ************************************************************/

struct PCB handle_process_arrival_rr(struct PCB ready_queue[QUEUEMAX], 
                                     int *queue_cnt, 
                                     struct PCB current_process, 
                                     struct PCB new_process, 
                                     int timestamp, 
                                     int time_quantum) {
    
    // Case 1: No currently running process
    if (is_null_pcb(current_process)) {
        // Set execution times for new process
        new_process.execution_starttime = timestamp;
        // Execution time is minimum of time quantum and total burst time
        int execution_time = (time_quantum < new_process.total_bursttime) ? 
                             time_quantum : new_process.total_bursttime;
        new_process.execution_endtime = timestamp + execution_time;
        new_process.remaining_bursttime = new_process.total_bursttime;
        return new_process;
    }
    
    // Case 2: There is a currently running process
    // Add new process to ready queue
    ready_queue[*queue_cnt] = new_process;
    // Set time info for process in queue
    ready_queue[*queue_cnt].execution_starttime = 0;
    ready_queue[*queue_cnt].execution_endtime = 0;
    ready_queue[*queue_cnt].remaining_bursttime = new_process.total_bursttime;
    (*queue_cnt)++;
    
    return current_process;
}

struct PCB handle_process_completion_rr(struct PCB ready_queue[QUEUEMAX], 
                                        int *queue_cnt, 
                                        int timestamp, 
                                        int time_quantum) {
    
    // Case 1: Ready queue is empty
    if (*queue_cnt == 0) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Case 2: Ready queue not empty, select process with earliest arrival time
    int earliest_index = find_earliest_arrival(ready_queue, *queue_cnt);
    if (earliest_index == -1) {
        struct PCB null_pcb = {0, 0, 0, 0, 0, 0, 0};
        return null_pcb;
    }
    
    // Remove selected process
    struct PCB next_process = remove_from_queue(ready_queue, queue_cnt, earliest_index);
    
    // Set execution times
    next_process.execution_starttime = timestamp;
    // Execution time is minimum of time quantum and remaining burst time
    int execution_time = (time_quantum < next_process.remaining_bursttime) ? 
                         time_quantum : next_process.remaining_bursttime;
    next_process.execution_endtime = timestamp + execution_time;
    
    return next_process;
}