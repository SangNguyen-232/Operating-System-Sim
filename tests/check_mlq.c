#include "queue.h"
#include "sched.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    struct pcb_t slow = {.pid = 1, .priority = 0, .prio = 139};
    struct pcb_t first = {.pid = 2, .priority = 13, .prio = 138};
    struct pcb_t second = {.pid = 3, .priority = 15, .prio = 138};
    init_scheduler();
    assert(get_proc() == NULL);
    add_proc(&slow);
    add_proc(&first);
    add_proc(&second);
    assert(get_proc() == &first);
    put_proc(&first);
    assert(get_proc() == &second);
    assert(get_proc() == &slow);
    assert(get_proc() == &first);
    assert(get_proc() == NULL);
    puts("PASS MLQ priority, FIFO for equal priority and 2:1 slots");
    return 0;
}
