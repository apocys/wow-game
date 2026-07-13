# P9 approved short server smoke — verdict

- Date: 2026-07-13 UTC
- Approval: operator approved short tests.
- Worldserver bounded startup: PASS.
- Readiness: PASS (`World Initialized` and `worldserver-daemon ready`).
- Listeners: PASS (`3724`, `8085`).
- Canonical Purrli DB candidate: PASS (`910001`, display `5555`, scale `0.7`, probability `1`).
- MorphDeck character tables: PASS.
- Worldserver observed RSS: approximately 1.03 GiB during the short sample.
- Cleanup: PASS; worldserver stopped immediately after evidence capture.
- Authserver/database left running.
- Account/client acceptance: PENDING; no credentials were created without operator-provided private values, and no laptop client was connected.
- C++ kill-hook image freshness: UNVERIFIED. The running image proved server/DB readiness, but no image rebuild was performed after commit `d5a33b1`; use `.morphdeck grant purrli` as the first laptop module-state test.
