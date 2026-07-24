#!/usr/bin/env bash

set -u

log_file=${1:-application.log}
report_file=${2:-error_report.txt}

# tail follows new records, tee displays every record, and grep keeps only ERRORs.
# tail's diagnostics are intentionally discarded, while grep diagnostics are kept.
tail -n 0 -F "$log_file" 2>/dev/null |
    tee /dev/tty |
    grep --line-buffered 'ERROR' >>"$report_file" 2>>monitor_errors.log
