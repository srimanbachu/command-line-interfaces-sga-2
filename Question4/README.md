# Question 4 — Continuous log monitor

## Live command pipeline

Run:

```sh
./monitor_errors.sh application.log error_report.txt
```

Its main pipeline is:

```sh
tail -n 0 -F application.log 2>/dev/null |
    tee /dev/tty |
    grep --line-buffered 'ERROR' >>error_report.txt 2>>monitor_errors.log
```

Press `Ctrl-C` to stop continuous monitoring.

## Commands, outputs, and explanations

### 1. Check the scripts

```sh
bash -n monitor_errors.sh generate_demo_log.sh
```

`bash -n` parses the scripts without executing them. No output was observed,
which indicates that Bash found no syntax errors.

### 2. Create demo log entries

```sh
: >application.log
: >error_report.txt
: >monitor_errors.log
./generate_demo_log.sh application.log
```

The `:` command succeeds without producing data, so its `>` redirections reset
the three demonstration files. The generator then appends five timestamped
entries at one-second intervals, including two `ERROR` entries.

### 3. Demonstrate and capture the filtering stages

```sh
tail -n +1 application.log 2>/dev/null |
    tee displayed_entries.txt |
    grep --line-buffered 'ERROR' >>error_report.txt 2>>monitor_errors.log
```

This finite test uses the same display, filter, and redirection stages as the
live pipeline. `displayed_entries.txt` contains all five entries,
`error_report.txt` contains only the two errors, and `monitor_errors.log` is
empty because no diagnostic occurred; see `command_output.txt`.

## Pipeline justification

- `tail -n 0 -F` starts with no old lines, follows newly appended entries, and
  keeps following if a log is rotated and recreated.
- `|` connects one process's standard output directly to the next process's
  standard input, avoiding intermediate polling files.
- `tee /dev/tty` writes every new entry to the user's terminal while also
  forwarding it to `grep`.
- `grep --line-buffered 'ERROR'` passes only error records and flushes each
  match promptly, which matters in a real-time pipeline.
- `>>error_report.txt` appends matches so a new monitoring session does not
  erase the existing report.
- `2>/dev/null` discards routine `tail` diagnostics that the operator chose to
  suppress. `/dev/null` is a device that accepts and discards writes.
- `2>>monitor_errors.log` keeps `grep` errors separate instead of mixing them
  with the actual error report.

Suppressing all diagnostics can hide genuine faults, so only expected `tail`
noise is discarded here; filter errors are preserved in a separate file.

## Files produced

- `monitor_errors.sh` — live monitor
- `generate_demo_log.sh` — sample log generator
- `application.log` — controlled sample log
- `displayed_entries.txt` — all entries observed during the finite test
- `error_report.txt` — extracted error entries
- `monitor_errors.log` — separate filter diagnostics
- `command_output.txt` — captured demonstration
