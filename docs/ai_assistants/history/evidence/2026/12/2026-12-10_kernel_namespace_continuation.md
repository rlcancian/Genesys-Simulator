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
