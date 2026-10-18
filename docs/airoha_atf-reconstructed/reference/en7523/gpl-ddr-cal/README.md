# Removed vendor source snapshot

This directory previously contained a second copy of the EN7523 GPL-package
DDR sources. Several files included explicit MediaTek confidentiality and
proprietary-use statements. Their availability in a GPL firmware archive did
not establish a per-file redistribution license in this repository.

The copied source files are removed from the current tree. They can still be
present in earlier Git commits. This change does not alter their ownership,
license, or the repository history.

See `docs/en7523-ddr-provenance.md` and its JSON inventory for the active code,
remaining dependencies, replacement scope, and validation limits. The active
training implementation has not been replaced by this cleanup.
