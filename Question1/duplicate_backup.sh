#!/usr/bin/env bash

# Identify duplicate files by content and back up one copy of each unique file.
set -u

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 SUBMISSIONS_DIR BACKUP_DIR" >&2
    exit 64
fi

source_dir=${1%/}
backup_dir=${2%/}
report_file="$backup_dir/duplicate_report.txt"
error_file="$backup_dir/errors.log"

mkdir -p "$backup_dir" || exit 1
: >"$report_file"
: >"$error_file"
exec 2>>"$error_file"

if [ ! -d "$source_dir" ]; then
    echo "Error: '$source_dir' is not a directory." >&2
    exit 66
fi

if command -v sha256sum >/dev/null 2>&1; then
    hash_file() { sha256sum -- "$1" | awk '{print $1}'; }
elif command -v shasum >/dev/null 2>&1; then
    hash_file() { shasum -a 256 -- "$1" | awk '{print $1}'; }
else
    echo "Error: no SHA-256 utility is available." >&2
    exit 69
fi

index_file=$(mktemp "${TMPDIR:-/tmp}/submission-index.XXXXXX") || exit 1
trap 'rm -f "$index_file"' EXIT HUP INT TERM

processed=0
duplicates=0
backed_up=0

while IFS= read -r -d '' file; do
    processed=$((processed + 1))
    hash=$(hash_file "$file") || {
        echo "Could not hash: $file" >>"$error_file"
        continue
    }

    original=$(awk -F '\t' -v wanted="$hash" '$1 == wanted {
        sub(/^[^\t]*\t/, ""); print; exit
    }' "$index_file")

    if [ -n "$original" ]; then
        duplicates=$((duplicates + 1))
        printf 'DUPLICATE: %s\n  matches: %s\n' \
            "$file" "$original" >>"$report_file"
        continue
    fi

    printf '%s\t%s\n' "$hash" "$file" >>"$index_file"
    relative_path=${file#"$source_dir"/}
    destination="$backup_dir/files/$relative_path"

    if mkdir -p "$(dirname "$destination")" &&
       cp -p -- "$file" "$destination"; then
        backed_up=$((backed_up + 1))
    else
        echo "Could not back up: $file" >>"$error_file"
    fi
done < <(find "$source_dir" -type f -print0)

{
    echo "Submission processing report"
    echo "Files processed: $processed"
    echo "Duplicate files: $duplicates"
    echo "Unique files backed up: $backed_up"
    echo "Duplicate details: $report_file"
    echo "Errors: $error_file"
} | tee "$backup_dir/summary.txt"
