
#include "queue.h"
#include "sched.h"
#include <pthread.h>

#include <stdlib.h>
#include <stdio.h>
static struct queue_t ready_queue;
static struct queue_t run_queue;
static pthread_mutex_t queue_lock;

#ifdef MLQ_SCHED
static struct queue_t mlq_ready_queue[MAX_PRIO];
#endif

int queue_empty(void) {
#ifdef MLQ_SCHED
	unsigned long prio;
	for (prio = 0; prio < MAX_PRIO; prio++)
		if(!empty(&mlq_ready_queue[prio])) 
			return -1;
#endif
	return (empty(&ready_queue) && empty(&run_queue));
}

void init_scheduler(void) {
#ifdef MLQ_SCHED
    int i ;

	for (i = 0; i < MAX_PRIO; i ++)
		mlq_ready_queue[i].size = 0;
#endif
	ready_queue.size = 0;
	run_queue.size = 0;
	pthread_mutex_init(&queue_lock, NULL);
}

#ifdef MLQ_SCHED
/*
 * Each visit to priority p allows up to MAX_PRIO - p dispatches.
 * All CPUs share the current priority and remaining dispatch count.
 * Skip empty queues and wrap back to priority 0 after MAX_PRIO - 1.
 */
struct pcb_t * get_mlq_proc(void) {
	struct pcb_t * proc = NULL;
	static int curr_prio = 0;
	static int curr_slot = MAX_PRIO;

	pthread_mutex_lock(&queue_lock);
	int turn = MAX_PRIO;
	
	while (turn--) {
		if ((&mlq_ready_queue[curr_prio])->size != 0) {
			proc = dequeue(&mlq_ready_queue[curr_prio]);
			curr_slot--;
			if (curr_slot <= 0) {
				curr_prio++;
				if (curr_prio >= MAX_PRIO) {
					curr_prio = 0;
				}
				curr_slot = MAX_PRIO - curr_prio;
			}
			break;
		}
		curr_prio++;
		if (curr_prio >= MAX_PRIO) {
			curr_prio = 0;
		}
		curr_slot = MAX_PRIO - curr_prio;
	}
	pthread_mutex_unlock(&queue_lock);
	return proc;	
}

void put_mlq_proc(struct pcb_t * proc) {
	pthread_mutex_lock(&queue_lock);
	enqueue(&mlq_ready_queue[proc->prio], proc);
	pthread_mutex_unlock(&queue_lock);
}

void add_mlq_proc(struct pcb_t * proc) {
	pthread_mutex_lock(&queue_lock);
	enqueue(&mlq_ready_queue[proc->prio], proc);
	pthread_mutex_unlock(&queue_lock);	
}

struct pcb_t * get_proc(void) {
	return get_mlq_proc();
}

void put_proc(struct pcb_t * proc) {
	return put_mlq_proc(proc);
}

void add_proc(struct pcb_t * proc) {
	return add_mlq_proc(proc);
}
#else
struct pcb_t * get_proc(void) {
	
		struct pcb_t * proc = NULL;
	pthread_mutex_lock(&queue_lock);
	if (ready_queue.size != 0) {
		proc = dequeue(&ready_queue);
	}
	pthread_mutex_unlock(&queue_lock);
	return proc;
}

void put_proc(struct pcb_t * proc) {
	pthread_mutex_lock(&queue_lock);
	enqueue(&ready_queue, proc);
	pthread_mutex_unlock(&queue_lock);
}

void add_proc(struct pcb_t * proc) {
	pthread_mutex_lock(&queue_lock);
	enqueue(&ready_queue, proc);
	pthread_mutex_unlock(&queue_lock);	
}
#endif


