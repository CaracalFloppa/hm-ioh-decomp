# Untested: The heap

What the tests of [The heap](../systems/heap.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/heap/memory_manager.c`

| Function | What can change unnoticed |
|---|---|
| `heap_alloc_core` | a value not stored; the call to `OS_RestoreInterrupts` left out |
| `heap_best_fit_split` | a value not stored |
| `heap_list_unlink` | a number one higher; a value not stored |
| `heap_free_core` | the call to `OS_RestoreInterrupts` left out |
