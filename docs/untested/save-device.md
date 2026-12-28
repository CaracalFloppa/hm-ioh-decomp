# Untested: The save chip

What the tests of [The save chip](../systems/save-device.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/save/save_data.cpp`

| Function | What can change unnoticed |
|---|---|
| `save_job_update` | a number that becomes 0 |

## `src/system/save/save_backup.cpp`

| Function | What can change unnoticed |
|---|---|
| `save_backup_program` | a number that becomes 0 |
