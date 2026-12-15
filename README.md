# Operating System Simulator

This C program simulates multilevel queue (MLQ) scheduling and paged memory. A loader admits processes from text files, CPU threads execute their instructions, and a shared timer advances the simulation one slot at a time. The terminal trace shows which process runs, how virtual pages map to RAM, and when a page moves to swap.

**New to the project?** Follow the [setup and usage guide](GUIDE.md) to install the tools, clone the repository, run a small memory experiment, and check the results.

## Quick start

Clone the project once, then choose Docker Compose or a native build.

```sh
git clone https://github.com/SangNguyen-232/Operating-System-Sim.git
cd Operating-System-Sim
```

### Docker Compose

Start Docker with Linux containers. Run this command from the directory containing [`compose.yaml`](compose.yaml). Docker builds the C program and runs the scheduler test inside the image build.

```sh
docker compose up --build
```

The default [`demo`](input/demo) writes and reads one byte. Look for `read region=0 offset=3 value=42` and `CPU 0 stopped`. The container exits with code `0` when the simulation finishes.

Run the larger workloads or remove the stopped container with the commands below. The [Docker guide](GUIDE.md#run-with-docker-compose) covers setup, custom inputs, logs, and troubleshooting.

```sh
docker compose run --rm os os_1_singleCPU_mlq_paging
docker compose run --rm os os_1_mlq_paging
docker compose down
```

### Native build

Use Bash on Linux or in MSYS2 UCRT64 on Windows with GCC, GNU Make, and POSIX threads.

```bash
make -B os
./os demo
./os os_1_singleCPU_mlq_paging
./os os_1_mlq_paging
```

### Reading the results

Pass just the configuration name because `os` adds `input/`. The two larger examples each run eight processes. Look for eight `has finished` messages and either one or four `stopped` messages, depending on the CPU count.

Both larger workloads attempt invalid memory accesses. The simulator reports them on standard error and continues. The [sample results](GUIDE.md#sample-results) explain which diagnostics to expect and which older files the default build rejects.

## Check the scheduler

Run the [scheduler test](tests/check_mlq.c) in the built container image.

```sh
docker compose run --rm --entrypoint ./check_mlq os
```

For a native build, compile and run the test after building `os`.

```bash
gcc -iquote include -Wall tests/check_mlq.c obj/sched.o obj/queue.o -lpthread -o check_mlq
./check_mlq
```

The test checks empty queues, first-in, first-out (FIFO) order at priority 138, and two dispatches at priority 138 for each dispatch at 139. It prints `PASS MLQ priority, FIFO for equal priority and 2:1 slots` on success.

## How the components fit together

| Files | Role |
| --- | --- |
| [`src/os.c`](src/os.c), [`src/timer.c`](src/timer.c) | Read the configuration, start the loader and CPUs, and synchronize time slots. An idle CPU can stop once the loader has finished and no process is ready. |
| [`src/loader.c`](src/loader.c), [`src/cpu.c`](src/cpu.c) | Parse and execute the instruction streams in [`input/proc/`](input/proc/). |
| [`src/sched.c`](src/sched.c), [`src/queue.c`](src/queue.c) | Select a priority queue and dispatch its oldest waiting process. |
| [`src/mm-vm.c`](src/mm-vm.c), [`src/mm.c`](src/mm.c), [`src/mm-memphy.c`](src/mm-memphy.c) | Manage virtual regions, page tables, RAM frames, and swap storage. |

## Build and integration notes

This project combines the memory management code and inputs from `BTL(MM)` with the scheduler and queue from `BTL(Sched)` for `L05_2212912`. Build the executable locally so all object files use the same settings.

- [`include/os-cfg.h`](include/os-cfg.h) enables `MLQ_SCHED`, `MM_PAGING`, and `MM_PAGING_HEAP_GODOWN`. [`include/common.h`](include/common.h) reads these settings before defining the process control block.
- `MAX_PRIO` is 140. The process file supplies `priority`, while the configuration supplies `prio`, which MLQ uses to select a queue.
- [`include/sched.h`](include/sched.h) and [`include/queue.h`](include/queue.h) use separate header guards. The [Makefile](Makefile) uses `-iquote include` so pthreads can still include the system `<sched.h>`.
- The loader handles `malloc` as a separate instruction. The simulator checks memory sizes and process entries, initializes memory storage to zero, and releases the memory lock when a read or write fails its bounds check.

Completing a workload confirms that the simulation reached the end of its instruction streams. The scheduler test and sample runs do not establish that all paging and swap operations are correct.
