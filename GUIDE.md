# Getting started with Operating System Simulator

The simulator runs as a terminal program. You can watch simulated CPUs take turns running processes and follow a byte from a virtual address into RAM. The included `demo` writes the value `42` and reads it back.

Choose [Docker Compose](#run-with-docker-compose) to build and run everything in containers, or [install the native tools](#1-install-the-tools) to compile directly on your machine. Both paths use the same [workloads](#sample-results). If you already have a checkout and a working C compiler, [start at the native build step](#3-build-the-simulator).

## Run with Docker Compose

### Set up Docker and clone the project

Install [Git](https://git-scm.com/install/) and [Docker Desktop with Compose](https://docs.docker.com/compose/install/), or use Docker Engine on Linux with the [Compose plugin](https://docs.docker.com/compose/install/linux/). Start Docker. On Windows, select Linux containers and use PowerShell for the Docker commands. On Linux or macOS, use your usual terminal. Docker provides the compiler, Make, and pthreads.

```sh
git --version
docker version
docker compose version
```

Check that `docker version` reports both a client and a server. The commands below were tested on Windows with Docker Desktop running Linux containers, Engine 29.10.1, and Compose 5.8.1.

In a folder where you can create files, clone the repository. If you already have it, open the folder containing [`compose.yaml`](compose.yaml) and skip these two commands.

```sh
git clone https://github.com/SangNguyen-232/Operating-System-Sim.git
cd Operating-System-Sim
```

### Build and run the demo

```sh
docker compose config --quiet
docker compose up --build
```

The configuration check succeeds silently. The first build needs access to Docker Hub and the Alpine package repositories. The [Dockerfile](Dockerfile) compiles the simulator and runs the MLQ scheduler test in a build stage. The final Alpine 3.23 image contains the two executables and a copy of `input/`. The compiler and build files stay in the build stage.

Compose starts the `os` service with `demo` as its default argument. Look for these messages in the trace.

```text
write region=0 offset=3 value=42
read region=0 offset=3 value=42
CPU 0 stopped
```

The program exits after the last instruction. **Exited (0)** is the expected container status. There is no server or browser page to open. To check the status and review the most recent lines from `up`, run the following commands.

```sh
docker compose ps -a
docker compose logs --tail 15 os
```

### Choose a workload or test the scheduler

Each [`docker compose run`](https://docs.docker.com/reference/cli/docker/compose/run/) command starts a temporary container. The `--rm` option removes that container after the command finishes. The first `os` names the service. The next argument is a filename under `input/`.

```sh
docker compose run --rm os os_1_singleCPU_mlq_paging
docker compose run --rm os os_1_mlq_paging
docker compose run --rm --entrypoint ./check_mlq os
```

The workloads should each report eight finished processes. Expect one stopped CPU for the first and four for the second. Both produce [known memory diagnostics](#sample-results). The last command runs the scheduler test directly and should print `PASS MLQ priority, FIFO for equal priority and 2:1 slots`.

To save a trace, run `docker compose run --rm -T os test > single.log 2> single.err`. The shell writes the files in your current directory. Compose can also write container creation messages to `single.err`. Immediately after running a command, check its exit code with `$LASTEXITCODE` in PowerShell or `echo $?` in Bash.

### Edit inputs, rebuild, and clean up

Compose mounts the local `input/` folder at `/app/input` as read-only. Edit or add [workloads on the host](#7-create-or-modify-a-workload) and run the next simulation immediately. For example, `docker compose run --rm os demo` reruns the included demo. The container runs as `nobody` with a read-only filesystem, no network access, all Linux capabilities dropped, and privilege escalation disabled.

After changing C sources, headers, the Makefile, the scheduler test, or the Dockerfile, rerun `docker compose up --build`. For a build and a single run with automatic container removal, use `docker compose run --rm --build os`. The [build context](.dockerignore) excludes Git history, local binaries, logs in the repository root, and documentation.

When you finish, remove the container created by `up`. The built image and your input files remain available.

```sh
docker compose down
```

The next sections cover native builds. Docker users can skip to [the demo explanation](#4-run-a-small-memory-experiment), [sample results](#sample-results), or [troubleshooting](#troubleshooting).

## 1. Install the tools

For a native build, choose **one** environment below. Run the native commands in its Bash terminal. You need an internet connection for package installation and cloning. The simulation itself runs locally.

| Tool | Purpose |
| --- | --- |
| Git | Download the source and workloads. |
| GCC with C11 support or later | Compile the C files, including the `_Atomic` flag shared by the loader and CPUs. |
| GNU Make and standard shell utilities | Run the rules in `Makefile`, create the object directory, and inspect logs. |
| POSIX threads (pthreads) | Run the timer, loader, and simulated CPUs. The build links with `-lpthread`. |

### Windows x86-64

1. Download and run the x86-64 installer from [MSYS2](https://www.msys2.org/). The default installation folder is suitable.
2. Open **MSYS2 UCRT64** from the Start menu. Use this terminal for the rest of the guide.
3. [Update MSYS2](https://www.msys2.org/docs/updating/) with the following command.

```bash
pacman -Suy
```

If the update asks to close the terminal, confirm, reopen **MSYS2 UCRT64**, and run `pacman -Suy` again to finish the update.

Install [Git](https://packages.msys2.org/packages/git), [GNU Make](https://packages.msys2.org/packages/make), and [UCRT64 GCC](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-gcc). GCC pulls in the Windows pthreads implementation. Accept the installation prompt.

```bash
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc
echo "$MSYSTEM"
command -v gcc
command -v make
```

Expect `UCRT64`, `/ucrt64/bin/gcc`, and `/usr/bin/make`. An `.exe` suffix is fine. If the paths point to another Windows toolchain, reopen the UCRT64 terminal before building.

### Debian or Ubuntu Linux

Open a terminal in your Linux environment. On a system with `sudo`, install Git and the [build-essential package](https://packages.debian.org/bookworm/build-essential), which includes dependencies on GCC, Make, and the C development headers.

```bash
sudo apt-get update
sudo apt-get install git build-essential ca-certificates
```

If you are already root, omit `sudo`. The system C development files provide pthreads.

### Check your installation

```bash
git --version
gcc --version
make --version
```

Each command should print a version. Use the versions supplied by your package manager. The build and examples were tested with GCC 15.2 and GNU Make 4.4.1 on MSYS2 UCRT64, and GCC 12.2 and GNU Make 4.3 on Debian 12.

## 2. Clone the repository

Choose a directory where you can write files. The example uses a `projects` folder under your home directory.

```bash
mkdir -p "$HOME/projects"
cd "$HOME/projects"
git clone https://github.com/SangNguyen-232/Operating-System-Sim.git
cd Operating-System-Sim
pwd
ls Makefile README.md include src input tests
```

If you already cloned the repository, change into its directory and skip `git clone`. Run the remaining commands from the folder that contains `Makefile`. In MSYS2, for example, `C:\Users\Alex\Projects` is `/c/Users/Alex/Projects`. Quote any path containing spaces.

## 3. Build the simulator

```bash
make -B os
```

Make creates `obj/`, compiles the source files, and links `os` on Linux or `os.exe` on Windows. The command `./os` works in both terminals. The `-B` option forces a full rebuild, which is useful if you switch compilers or change [the build settings](include/os-cfg.h). For subsequent builds, `make os` is sufficient.

The default target also builds `os`. The separate `mem` and `sched` targets are legacy targets. Use the [scheduler test](#6-test-the-scheduler) for a standalone MLQ check.

## 4. Run a small memory experiment

The supplied [`input/proc/byte`](input/proc/byte) process allocates 16 bytes, writes `42` at offset 3, reads that byte, and frees the region. Its configuration [`input/demo`](input/demo) tells the simulator when to load the process and how much memory to provide.

For a native build, run the commands below. With Docker, use `docker compose run --rm os demo` instead.

```bash
./os demo
echo $?
```

**Pass only the configuration name.** The program adds `input/` to `demo` and `input/proc/` to `byte`. It runs to completion without keyboard input. The last command prints the simulator's exit status, which should be `0`.

Find these lines among the timer and page table messages.

```text
Allocated region 0 [0, 16)
write region=0 offset=3 value=42
read region=0 offset=3 value=42
CPU 0 stopped
```

The matching read confirms that this example retrieved the byte. The first memory dump can be empty because the simulator prints the write trace **before** performing the write. The subsequent read should show `BYTE 00000003: 42`. Expect one `has finished` message and no invalid accesses.

## 5. Run the supplied workloads

Start with one CPU, then repeat with four. The commands below save the normal trace and error messages separately. Each run replaces the corresponding log files.

```bash
./os os_1_singleCPU_mlq_paging > single.log 2> single.err
echo $?
grep -c 'has finished' single.log
grep -c 'stopped' single.log
cat single.err
```

Expect `0`, `8`, and `1`, followed by `PID 5: invalid write at region 2, offset 1000`. The process file requests that write outside the allocated region. The simulator reports it and advances to the next instruction.

```bash
./os os_1_mlq_paging > multi.log 2> multi.err
echo $?
grep -c 'has finished' multi.log
grep -c 'stopped' multi.log
cat multi.err
```

Expect `0`, `8`, and `4`, followed by five memory diagnostics. CPU threads can print events in different orders, so compare the counts and the operations reported.

### Sample results

Use any name in the first column after `./os` or `docker compose run --rm os`. The counts refer to `has finished` and `stopped` in the normal trace. The seven runs below return status `0` with the default build.

| Configuration | RAM | Finished | Stopped | Processes reporting invalid accesses |
| --- | ---: | ---: | ---: | --- |
| `demo` | 1 MiB | 1 | 1 | None |
| `test` | 1 MiB | 1 | 1 | `m0s` |
| `test1` | 2 KiB | 1 | 1 | `p5s` |
| `os_1_singleCPU_mlq_paging` | 1 MiB | 8 | 1 | `m0s` |
| `os_1_mlq_paging` | 1 MiB | 8 | 4 | `p0s` and `m0s` |
| `os_1_mlq_paging_small_1K` | 2 KiB | 8 | 4 | `p0s` and `m0s` |
| `os_1_mlq_paging_small_4K` | 4 KiB | 8 | 4 | `p0s` and `m0s` |

- [`m0s`](input/proc/m0s) writes at offset 1000 in a 100-byte region. Its valid offsets are 0 through 99.
- [`p0s`](input/proc/p0s) and [`p5s`](input/proc/p5s) each attempt a write and a read at offset 20 in regions 2 and 3 without allocating either region. Each file generates four diagnostics.
- [`os_1_mlq_paging_small_1K`](input/os_1_mlq_paging_small_1K) specifies 2048 bytes of RAM despite its filename. Use the memory line to determine the actual size.

The remaining five files exit with status `1` before the simulation starts.

| Configuration | Reason |
| --- | --- |
| `sched`, `sched_0`, `sched_1` | The legacy format omits the memory line. The parser reports `Invalid RAM size`. |
| `os_1_singleCPU_mlq` | The memory line is missing. The parser reads the first start time as RAM, then reports `Invalid swap size`. |
| `os_0_mlq_paging` | The header declares four processes but only two entries follow. The parser reports `Invalid process entry 3`. |

## 6. Test the scheduler

With Docker, use `docker compose run --rm --entrypoint ./check_mlq os` after building the image. For a native build, build `os` first so `obj/sched.o` and `obj/queue.o` exist. Run these commands again whenever you rebuild the native scheduler.

```bash
gcc -iquote include -Wall tests/check_mlq.c obj/sched.o obj/queue.o -lpthread -o check_mlq
./check_mlq
```

A successful run prints the following line.

```text
PASS MLQ priority, FIFO for equal priority and 2:1 slots
```

The test puts two processes at priority 138 and one at 139. It verifies that equal-priority processes leave the queue in arrival order and that priority 138 gets two turns before 139 gets one. It also checks empty queues. This test covers scheduling only.

## 7. Create or modify a workload

### Configuration files

Use plain text with space-separated fields and no comments. Start with [`input/test`](input/test) or [`input/demo`](input/demo) from step 4. The pattern below shows the field names. Replace them with actual values.

```text
time_slice cpu_count process_count
ram swap0 swap1 swap2 swap3 virtual_memory
start_slot process_filename priority
```

- **Line 1** uses positive integers. Each busy CPU executes one instruction per time slot. The time slice limits how many slots a process gets before it must yield. In the example, `2 1 1` gives one process up to two instructions per turn on one CPU.
- **Line 2** contains six sizes in bytes. RAM and virtual memory must be positive. Provide all four nonnegative swap sizes. The simulator uses `swap0` as the active device. For initial experiments, keep the example's 1 MiB of RAM, 16 MiB of swap, three zeros, and 3 MiB of virtual memory. Pages are 256 bytes.
- **Remaining lines** give one entry per declared process. Use a nonnegative start slot, the exact filename under `input/proc/`, and an MLQ priority from 0 through 139. List entries in start order. The loader reads them sequentially and admits at most one process per slot, so a start slot specifies the earliest admission time.

Use short filenames without spaces. Keep the configuration name within 93 ASCII characters and each process filename within 88. Each priority queue holds at most 10 waiting processes. Further insertions into a full queue are silently dropped.

The scheduler visits priorities in ascending order, skips empty queues, and wraps around after 139. At priority `p` it allows up to `140 - p` dispatches per visit. The time slice controls the duration of **one** dispatch.

### Process files

The first line contains the default priority and the instruction count. For example, `1 4` in `byte` declares four instructions. The MLQ scheduler uses priority `10` from `demo`. Write exactly the declared number of instructions, one per line, in lowercase. The loader only reads that many instructions.

| Instruction | Meaning |
| --- | --- |
| `calc` | Consume one time slot without accessing memory. |
| `alloc bytes region` | Request a data region of the given size. |
| `malloc bytes region` | Request a heap region. The current allocator still uses the data area for both allocation instructions. |
| `free region` | Release the region for reuse. |
| `write value region offset` | Write one byte at a zero-based offset. |
| `read region offset destination` | Read one byte. The trace prints its value. The current implementation assigns it only to a local copy of `destination`. |

Use region IDs 0 through 29. Allocate a region before accessing it and keep offsets below its requested size.

### Try a different byte

Use a text editor to create the two files below in your checkout. Save them as plain text without a `.txt` extension. The new names keep the supplied demo intact.

Save this process as `input/proc/guide_byte`.

```text
1 4
alloc 16 0
write 75 0 3
read 0 3 1
free 0
```

Save this configuration as `input/guide_demo`.

```text
2 1 1
1048576 16777216 0 0 0 3145728
0 guide_byte 10
```

Run `docker compose run --rm os guide_demo` or `./os guide_demo` and look for `read region=0 offset=3 value=75`. Changes to these files require no rebuild.

The simulator checks only some input errors. Keep the supplied memory sizes while learning. The virtual memory field is required, but [the memory manager](src/mm.c) initializes the heap base to a fixed value. A zero exit status alone cannot establish that paging, swapping, or every memory instruction worked correctly.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Docker cannot connect to the daemon | Start Docker Desktop or Docker Engine. Confirm that `docker version` shows a server and that Docker is using Linux containers. |
| Docker cannot find a Compose file or the `os` service | Change into `Operating-System-Sim` and run `docker compose config --services`. It should print `os`. |
| The container stops immediately | Check `docker compose ps -a` and `docker compose logs os` after `up`. Exit code `0` means the simulation completed. For `run --rm`, read the output in the terminal. |
| Docker shows old code or cannot read an input | Rebuild code changes with `docker compose up --build`. Check that the local `input/` directory exists, is shared with Docker, and contains readable configuration and process files. |
| `git`, `gcc`, or `make` is missing | Repeat the installation steps in the same terminal you use for the build. On Windows, check `echo "$MSYSTEM"`. |
| Make cannot find the `os` target | Run `pwd` and `ls Makefile`. Change into the cloned repository before building. |
| Missing `pthread.h`, a linker error for `-lpthread`, or a missing `libwinpthread-1.dll` | Check the toolchain from step 1. On Windows, build and run inside UCRT64. Rebuild with `make -B os` after changing compilers. |
| Errors involving `sched.h` during compilation | Keep `-iquote include`. Using `-Iinclude` can cause the local scheduler header to hide the system header. |
| `Usage: os <configuration-name>` or a missing configuration file | Supply exactly one name. For `input/test`, run `./os test` from the repository root. |
| `Cannot find process description` or `Opcode` | Check the filename and capitalization under `input/proc/`, the instruction count, and each opcode and operand. |
| `Invalid process entry` | Check the number of rows, the three fields on each row, and the priority range. For supplied files, see [sample results](#sample-results). |
| Unexpected output or a run that never finishes | Press `Ctrl+C` to interrupt it. Rebuild and repeat step 4 before checking custom input counts, sizes, and offsets. |

## Clean up

For Compose, run `docker compose down`. For a native build, `make clean` removes the simulator and the entire `obj/` directory. Skip it if `obj/` is already absent. Remove the separately compiled scheduler test with the second command.

```bash
make clean
rm -f check_mlq check_mlq.exe
```

If you no longer need the custom example files and logs created in this guide, remove them with your file manager or use this command in Bash.

```bash
rm -f input/guide_demo input/proc/guide_byte single.log single.err multi.log multi.err
```

To rebuild, run `docker compose up --build` or `make -B os` for your chosen environment. The [README](README.md) maps each simulator component to its source files.
