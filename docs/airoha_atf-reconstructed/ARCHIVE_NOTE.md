# Archived snapshot

This directory originated as a snapshot of the
[`Sirherobrine23/airoha_atf-reconstructed`](https://github.com/Sirherobrine23/airoha_atf-reconstructed)
repository, preserved here because that repository is being archived.

It documents the reverse-engineering process used to reconstruct the
EN7523 (and AN7581/AN7583) DRAM PHY calibration source from vendor
GPL dumps and disassembly comparison against real vendor `.o`/binary
blobs — including the disassembly-vs-source convergence analysis
(`analysis/`), reference material from vendor SDK dumps
(`reference/`), and the reconstruction history (`README.md`,
`BUNDLE_MANIFEST.md`, `GITHUB_CROSS.md`, `VENDOR_COMPILER.md`).

The duplicate EN7523 vendor GPL source snapshot has since been removed from
`reference/en7523/gpl-ddr-cal/`. Several copied files carried explicit
restrictive notices. Binary reconstruction and successful hardware testing
do not establish a redistribution license.

The buildable EN7523 implementation lives at
`plat/ecnt/common/drivers/ddr_cal/en7523/`. Its training cores still contain
restricted source. See `docs/en7523-ddr-provenance.md` for the partial
replacement status and remaining dependencies. Earlier hardware validation
of that implementation does not validate subsequent replacement code.
