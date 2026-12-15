# Task Scheduler Simulator

This is an educational simulation written in C++17. It models processes, memory, scheduling and single-instance resources; it does not control actual operating-system processes or run tasks in real parallel.

## Run the C++ terminal version

Install g++, then double-click `start-terminal.bat`. The program builds and starts with 1024 memory units, two execution slots and priority scheduling. Type `help` to see the commands.

To choose different settings, open a terminal in this folder and run:

```bat
g++ -std=c++17 -Wall -Wextra -Wpedantic src\main.cpp -o scheduler.exe
scheduler.exe --memory 500 --slots 2
```

Add `--fcfs` to select non-preemptive first-come-first-served scheduling. The memory capacity and execution slots are fixed for that simulation; restart to change them.

## Run the web version

Install g++ and Node.js. Double-click `start-web.bat`, open the address printed in the window and leave the window open. No npm packages are needed. When port 3210 is occupied, the server tries another port. To change the policy, memory or slots in the dashboard, enter the settings and select **Start fresh**. This clears the simulation.

The browser sends requests to the local Node.js server. The server starts the same `src/main.cpp` scheduler as a separate process, sends commands through standard input and reads state snapshots from standard output. The browser displays those snapshots. The terminal and web versions run independent simulations.

## A short scheduling demonstration

In the terminal, enter:

```text
add 5 100 4
add 1 200 3
tick 1
list
add 0 100 2
tick 1
log
stats
```

Each `add` takes priority, memory units and required CPU ticks. Lower priority numbers are more important. With two slots, the first two processes run together during the first tick. After PID 3 is added, it takes a slot at the next tick, while the lower-priority PID 1 waits. A process holds its memory until it completes or is terminated. `stats` reports averages for completed processes and the fraction of ticks during which at least one slot was busy.

The same demonstration can be performed in the web interface: add the processes in order, select **Next tick**, and point to the process table and execution timeline. Each timeline block represents one simulated tick.

## A deadlock demonstration

Start a fresh simulation and enter these commands before ticking:

```text
add 1 100 10
add 2 100 10
resource 1
resource 2
request 1 1
request 2 2
request 1 2
request 2 1
deadlock
```

PID 1 owns resource 1 and waits for resource 2; PID 2 owns resource 2 and waits for resource 1. The dependency cycle is detected as a deadlock. Terminating one process releases its resources and can break the cycle. The dashboard's resource manager provides the same operations.

## Data structures to explain

- An indexed binary min-heap chooses the next ready process; priority ties use arrival time and PID.
- An AVL tree finds active processes by PID.
- A chained hash table retains process records, including completed ones.
- A first-child/next-sibling tree stores parent-child relationships.
- Linked queues hold resource waiters in arrival order. Following each waiter's resource owner detects a cycle.

The older files in `report/` are from an earlier report and may not describe the final code.
