# Question 5 — vi/Vim crash recovery

The full evaluation and proposed strategy are in `recovery_strategy.md`.

## Commands, outputs, and explanations

### 1. Identify the installed Vim

```sh
vim --version | head -5
```

`vim --version` reports the editor version and build, while `head` limits the
display to the first five lines. The captured output confirms that Vim 9.1 was
used for this demonstration.

### 2. Inspect relevant default options

In Vim, run:

```vim
:set swapfile? undofile? backup? writebackup?
```

`set option?` displays the current value without changing it. The observed
defaults enabled swap and write-backup behavior but did not enable persistent
undo or retained backups, which supports explicitly configuring layered
recovery.

### 3. Locate recoverable swap files

```sh
vim -r
```

With no filename, `vim -r` lists swap files available for recovery. The list
should be inspected before choosing the swap belonging to the crashed session.

### 4. Recover without overwriting the known-good file

```sh
vim -r critical.conf
```

This asks Vim to reconstruct the buffer from the matching swap file. Inside
Vim, `:write critical.conf.recovered` saves it under a different name so the
last saved production configuration remains untouched.

### 5. Compare, validate, and preserve rollback

```sh
diff -u critical.conf critical.conf.recovered
cp -p critical.conf critical.conf.pre-recovery
mv critical.conf.recovered critical.conf
```

`diff -u` makes recovered changes reviewable. After a configuration-specific
validation succeeds, `cp -p` preserves a rollback copy and `mv` installs the
recovered file atomically when both names are on the same filesystem.

## Conclusion

Swap recovery is the best first response to a system crash because it targets
unsaved buffer changes. The most reliable overall strategy is layered:
swap/auto-recovery for unsaved work, persistent undo for editing history,
backup files for the last saved state, and external version control or system
backups for failures beyond Vim itself. Registers are useful within a live
session but are not dependable after a system crash.

## Files produced

- `recovery_strategy.md` — evaluation, configuration, and recovery procedure
- `command_output.txt` — captured version and option output
