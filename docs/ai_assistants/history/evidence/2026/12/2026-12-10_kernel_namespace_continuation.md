---
document_type: evidence
authority: executed-evidence
status: running
owner: project-maintainer
---

# Kernel namespace continuation

Branch: `WiP20261210/kernel-namespace`.
Initial HEAD: `329a879941131a329c881668ad14740d91881910`.

First dependency group: `SparseValueStore`, whose dependencies remain global
until their own migration. The class and its inline methods now belong to
`GenesysKernel`; consumers in Entity, Attribute, Variable, MarkovChain and
both generated/parser Bison sources explicitly qualify it. No compatibility
aliases were introduced. Persistence field strings and algorithms are unchanged.

Build launched: `cmake --build --preset tests-kernel-unit --parallel 4`.
Current session log: `/tmp/genesys-namespace-build.log`. Build completion and
tests are pending; this checkpoint is not validated for integration.

Continue by inspecting the first causal build diagnostics and finishing this
group. Then migrate util/statistics/persistence dependency groups, using the
historical namespace markers where correctly positioned. Preserve the existing
Util demangling and RTTI preparation. Migrate only Attribute, Counter, EntityType
and StatisticsCollector into Plugins; Entity belongs to GenesysKernel.

Outstanding: all remaining kernel types, consumers, required preset builds,
unit/kernel/smoke/GUI/integration and persistence validation, applicable
sanitizers, namespace/alias audits, publication and PR against WiP20271.
Do not merge automatically. Intermediate compilation failures are expected and
must be corrected without reverting valid progress.

## Completion validation (2026-12-11)

The namespace migration was completed on `WiP20261210/kernel-namespace`.
The four essential plugins remain under `Plugins`; the kernel infrastructure
uses `GenesysKernel`; no global compatibility aliases were retained. Plugin
identifiers and serialized field strings were left unchanged. `Util::TypeOf()`
and `Util::TypeId()` remain as implemented before the migration.

Final local validation on the migration HEAD:

- `cmake --build --preset tests-kernel-unit --parallel 4`: passed.
- `ctest --preset tests-kernel-unit --output-on-failure`: 2,395/2,395 active
  tests passed; 4 disabled and 2 skipped by existing test configuration.
- `cmake --preset tests-unit` and build: passed; 611 build steps.
- `ctest --preset tests-unit --output-on-failure`: 2,395/2,395 active tests
  passed; same 4 disabled and 2 skipped.
- `cmake --preset tests-smoke`, build and CTest: 3/3 passed.
- Application builds passed: `genesys_shell`, `genesys_worker_app`, `gui-app`,
  `terminal-smart`, `terminal-model-specific`, `genesys_modelspecific_app`,
  `launcher-app`, and all five configured `terminal-smart-*` variants.
- The application preset builds found and corrected previously unbuilt consumers
  in model-specific examples and standalone smoke programs.
- `git diff --check` passed. The branch is based on `WiP20271`; no PR existed
  before publication.

The branch must still be pushed and its pull request opened. Hosted checks are
pending and must be reviewed before merge; this work does not authorize a merge.
