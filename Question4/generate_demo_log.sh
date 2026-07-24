#!/usr/bin/env bash

set -eu
log_file=${1:-application.log}

for entry in \
    'INFO server started' \
    'INFO request completed status=200' \
    'ERROR database connection timed out' \
    'WARN retrying database connection' \
    'ERROR retry limit exceeded'
do
    printf '%s %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$entry" >>"$log_file"
    sleep 1
done
