# Question 2 — Child-process monitor

## Solution

`process_monitor.c` creates three child processes with `fork()`. Two complete
normally, while the third simulates an unresponsive server worker by waiting
forever and ignoring `SIGTERM`. The parent polls with `waitpid(..., WNOHANG)`,
sends `SIGTERM` after a timeout, escalates to `SIGKILL` after a grace period,
and reaps every child.

## Commands, outputs, and explanations

### 1. Compile with warnings enabled

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -O2 process_monitor.c -o process_monitor
```

`cc` compiles and links the C source into the `process_monitor` executable. The
empty `build_output.txt` shows that compilation produced no warnings or errors.

### 2. Run and capture the monitor

```sh
./process_monitor | tee command_output.txt
```

The parent created three children and reaped the first two after normal
completion. The last child timed out, ignored `SIGTERM`, was terminated by
`SIGKILL`, and was then reaped; the captured output confirms no zombies remain.

## How the mechanisms work together

`fork()` returns `0` in a new child and the child's positive PID in the parent,
allowing the two execution paths to perform worker and monitoring duties.
The parent stores every PID so signals are sent only to its own known children.

`waitpid(-1, &status, WNOHANG)` checks for completed children without blocking
the monitoring loop. Each successful call removes a terminated child from the
process table, which is what prevents zombies. `WIFEXITED`, `WEXITSTATUS`,
`WIFSIGNALED`, and `WTERMSIG` explain how each child ended.

The parent first sends `SIGTERM`, giving an unresponsive child an opportunity
to clean up. Only a child still running after the grace period receives
`SIGKILL`, which cannot be caught or ignored. The parent still calls `waitpid`
after either signal because sending a signal alone does not reap a process.

The polling loop uses `nanosleep()` to avoid busy-waiting and consuming an
entire CPU core.

## Files produced

- `process_monitor.c` — documented source code
- `process_monitor` — compiled executable
- `build_output.txt` — compiler diagnostics
- `command_output.txt` — captured run
