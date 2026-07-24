# Question 3 — Random-access employee records

## Solution

`employee_records.c` stores fixed-size `struct employee` records in a binary
file. Fixed record sizes make a record's byte offset predictable:
`record_index * sizeof(struct employee)`.

## Commands, outputs, and explanations

### 1. Compile with warnings enabled

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -O2 employee_records.c -o employee_records
```

The compiler creates the `employee_records` executable. No output was observed,
meaning the build completed without warnings or errors.

### 2. Create, update, and retrieve records

```sh
./employee_records | tee command_output.txt
```

The program created a mode-`0600` data file and wrote three records. It changed
only record 1's salary from 61000 to 65000 and retrieved all three records,
confirming the in-place update.

### 3. Inspect file permissions and size

```sh
ls -l employees.dat
```

The listing confirms that only the owner has read/write permission and that
the binary file exists. Its size equals three fixed-size records on the system
used for the run.

## System-call explanation

- `open("employees.dat", O_CREAT | O_TRUNC | O_RDWR, 0600)` creates a new file,
  truncates an old copy, permits reading and writing, and restricts access to
  the owner. It returns the file descriptor used by the remaining calls.
- `write()` sends raw record bytes to the file. `write_all()` repeats the call
  if a signal interrupts it or the kernel accepts only part of the buffer.
- `lseek()` moves the descriptor's current offset directly to a chosen record.
  For the update, it also adds `offsetof(struct employee, salary)`, so only the
  selected salary field is overwritten instead of rewriting the file.
- `read()` retrieves a fixed-size record after `lseek()` positions the
  descriptor. `read_all()` handles interrupted and short reads.
- `close()` releases the descriptor and checks whether final close-time errors
  occurred.

This binary format is efficient for this program on one platform. A production
format shared across different architectures should explicitly define field
sizes, byte order, and serialization to avoid structure-padding differences.

## Files produced

- `employee_records.c` — source code
- `employee_records` — compiled executable
- `employees.dat` — binary employee data
- `build_output.txt` — compiler diagnostics
- `command_output.txt` — captured execution and file listing
