# Question 1 — Duplicate submissions and backup

## Solution

`duplicate_backup.sh` recursively processes regular files in a submissions
directory. It computes a SHA-256 digest for every file, records the first path
seen for each digest, reports later matches as duplicates, and copies only one
copy of each unique file into the backup.

The backup keeps each file's relative directory structure. This avoids filename
collisions when different students submit files with the same basename.

## Commands, outputs, and explanations

### 1. Make the scripts executable

```sh
chmod +x duplicate_backup.sh make_sample_data.sh
```

`chmod +x` adds execute permission to both scripts. It produces no output when
it succeeds.

### 2. Create controlled sample submissions

```sh
./make_sample_data.sh
```

This creates three sample files, of which two have identical content but
different names. The observed output is `Sample submissions created.`

### 3. Process the submissions

```sh
./duplicate_backup.sh sample_submissions sample_backup
```

The script processed three files, classified one as a duplicate, and backed up
two unique files. The complete observed output is saved in
`command_output.txt`.

### 4. Inspect the generated evidence

```sh
find sample_backup -type f -print | sort
sed -n '1,20p' sample_backup/duplicate_report.txt
wc -c sample_backup/errors.log
```

`find` confirms the report, error log, summary, and two unique backup files were
created. `sed` displays the duplicate pair, while `wc -c` reports zero bytes in
the error log because all operations succeeded.

## Command and file-handling justification

- `find ... -type f -print0` recursively discovers only regular files and uses
  NUL delimiters so paths containing spaces are safe.
- `sha256sum` (or the `shasum -a 256` fallback) identifies files with identical
  content even when their names differ.
- `awk` looks up a digest in the temporary index.
- `mktemp` creates a collision-resistant temporary index, and `trap` removes it
  on normal exit or interruption.
- `mkdir -p` creates missing destination directories, and `cp -p` preserves
  file metadata while copying unique submissions.
- `>` truncates the report and error files at the start of a run, preventing
  stale results. `>>` appends details without overwriting previous entries from
  the current run.
- `exec 2>>errors.log` sends standard error (file descriptor 2) from all
  subsequent commands to a separate error log, while normal output remains on
  standard output.
- `| tee summary.txt` both displays the final counts and writes them to a report
  file.

## Files produced

- `sample_backup/files/` — backup of unique submissions
- `sample_backup/summary.txt` — processed, duplicate, and backed-up totals
- `sample_backup/duplicate_report.txt` — duplicate paths and their matches
- `sample_backup/errors.log` — errors kept separate from normal results
- `command_output.txt` — captured demonstration output
