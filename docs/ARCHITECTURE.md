# Architecture (design; only boot_state + status CLI exist)
State machine: STABLE→STAGING→PENDING→PROBATION→COMMITTING→STABLE; PENDING/PROBATION→ROLLING_BACK→STABLE.
Marker: 20 bytes, magic+seq+fields+CRC32, two redundant copies, highest valid seq wins (torn-write tolerance).
SQLite history is diagnostic only, never authoritative for boot selection.
