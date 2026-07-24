# vi/Vim crash recovery

## Evaluation of the mechanisms

### Swap files and automatic recovery

While a file is being edited, Vim normally maintains a swap file such as
`.critical.conf.swp`. It contains recovery information for unsaved buffer
changes and is the primary recovery mechanism after a crash. Reopen the file
with `vim critical.conf` and choose **Recover**, or run:

```sh
vim -r critical.conf
```

Inside Vim, `:recover` also loads recoverable changes. The recovered content
must be inspected and saved under a temporary name before replacing the
critical configuration.

### Persistent undo history

Undo history supports moving through earlier editing states. With
`set undofile`, Vim saves that history across normal exits, but it is not a
substitute for swap recovery because the current unsaved buffer may not yet
have a complete persistent undo file when the system crashes.

### Registers

Registers hold deleted, changed, or yanked text. Commands such as `:registers`
inspect them and `"0p` pastes the last yank. Most registers exist in the
editor's memory, so they are useful during a live editing session but generally
cannot be relied upon after the entire system has crashed.

### Backup files

With `set backup`, Vim keeps the previous saved version, commonly as
`critical.conf~`. A backup protects the last successfully saved state, but it
does not normally contain the newest unsaved edits. It is therefore an
important fallback rather than the first recovery choice.

## Most reliable strategy

Use layered protection: enable swap files, persistent undo, and backups; recover
the swap into a separate file; compare it with the last saved and backup
versions; validate the configuration; and only then replace the production
file. No single editor mechanism protects against every failure.

Recommended Vim configuration:

```vim
set swapfile
set updatecount=100
set updatetime=4000
set undofile
set backup
set writebackup
```

Recommended recovery procedure:

```sh
vim -r critical.conf
# In Vim: :write critical.conf.recovered
diff -u critical.conf critical.conf.recovered
# Run the configuration-specific validation command here.
cp -p critical.conf critical.conf.pre-recovery
mv critical.conf.recovered critical.conf
```

Recovering to a different name prevents accidental damage to the last known
good file. Comparing and validating the recovered copy detects incomplete or
invalid edits, while the pre-recovery copy supplies a simple rollback path.
