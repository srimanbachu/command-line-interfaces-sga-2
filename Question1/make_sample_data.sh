#!/usr/bin/env bash
set -eu

sample_dir=${1:-sample_submissions}
mkdir -p "$sample_dir/student 101" "$sample_dir/student_102" "$sample_dir/student_103"
printf '%s\n' 'Operating systems assignment - version A' \
    >"$sample_dir/student 101/assignment.txt"
cp "$sample_dir/student 101/assignment.txt" \
    "$sample_dir/student_102/copied_assignment.txt"
printf '%s\n' 'A different, independently written submission' \
    >"$sample_dir/student_103/assignment.txt"
printf '%s\n' 'Sample submissions created.'
