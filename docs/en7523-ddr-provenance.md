# EN7523 DDR provenance and replacement status

Baseline: `c0db3cdaa54fcbed5d8b782329c06dd2ec6c5bc8`.

This is a partial source replacement, not a statement that this firmware is
free of proprietary components. Neither a successful boot nor matching an
object file establishes permission to relicense its source. This work was
performed with access to the existing tree and is not a formal clean-room
implementation.

## Replaced interfaces

New implementations of `dramc.c`, `dramc.h`, `hal_io.c`, and `x_hal_io.h`
provide the following limited functionality under BSD-3-Clause:

- Public DRAM initialization and capacity interfaces, without the unused
  legacy test scaffolding in `dramc.h`.
- Four-bank register-token translation and literal physical-address access.
- Register reads, writes, masked writes, PHY broadcast, and field-list access.
- A capacity alias probe for 32, 64, 128, 256, and 512 MiB, with saved-word
  restoration and bounded write readback.

The hardware addresses, token encoding, external function names, strap bits,
and cold-boot call order were checked against the EN7523 object observations
in `docs/airoha_atf-reconstructed/reference/en7523/disassembly/`. This is a
functional replacement, not a byte-identical recompilation or a license
clearance of those binary references.

Existing calibration sources continue to use their existing entry points and
context layout. They do not inherit the replacement files' SPDX identifier.

The access implementation intentionally accepts only the single-rank,
non-simulation EN7523 configuration selected by the existing header. It does
not claim to support EN751221, EN751627, EN7528, EN7580, AN7581, or AN7583.
Those SoCs must keep their own address maps and calibration implementations.

## Behavior differences requiring board validation

- The alias probe restores its scratch locations and gives up after 16 failed
  readbacks. A failed probe returns zero, as before; callers must treat this as
  a failure. BL22 must run the probe with caches disabled.
- `_All` access to a literal physical address now writes that address once.
  Only virtual PHY tokens in `[0x40000, 0x60000)` request broadcast.
- A 32-bit field-list value no longer depends on an undefined shift by 32.
- The raw masked `_All` function preserves the legacy OR behavior for bits
  outside its mask, since changing that API could affect calibration.

## Remaining EN7523 dependencies

| Component | Evidence in baseline | Required follow-up |
| --- | --- | --- |
| `dramc_pi_basic_api.c` | Explicit MediaTek restrictive notice; includes PLL, controller/PHY initialization, timings, test engines and mode-register handling | Independently implement these operations and validate each stage |
| `dramc_pi_calibration_api.c` | Explicit MediaTek restrictive notice; impedance, write leveling, gating, RX, latency and TX training | Independently implement and validate the training algorithms |
| `dramc_pi_main.c` | Explicit MediaTek restrictive notice; constructs the context and calls the training stages | Replace orchestration together with the new training interface |
| `dramc_common.h`, `dramc_pi_api.h`, `dramc_register.h`, `atf_compat.h` | Imported with the same DDR source bundle; missing or incomplete per-file licensing evidence | Establish provenance or replace; absence of a restrictive header is not clearance |
| `plat/ecnt/blobs/en7523/` | Prebuilt BL1, BL31, DDR, efuse and NPU object files are tracked | Establish redistribution permission or replace; do not label them BSD |
| `make_helpers/build_macros.mk` | Copies EN7523 efuse and NPU objects over source-built objects before linking | Remove object substitution once replacements are validated |
| `plat/ecnt/common/drivers/flash/` | Seven files contain explicit ECONET unpublished-proprietary notices | Audit separately and replace the affected flash implementation |
| Reconstruction archive and binary/disassembly references in `docs/` | Research evidence from vendor material; copied EN7523 GPL source snapshot removed in this patch | Review independently before redistributing a source release |

`en7523-ddr-provenance.json` records the baseline paths, line counts, SHA-256
hashes, presence of explicit restrictive notices, and replacement status. It
does not infer a license from filenames, folder names, or publication in a GPL
package. This inventory is scoped to the EN7523 DDR sources, not all files in
the repository.

## Next implementation boundary

The next training implementation needs an explicit hardware behavior
specification: register effects and ordering, polling conditions and timeouts,
DDR3 mode-register values, rate/package/crystal configurations, training sweep
ranges and pass-window selection, and post-training settings. Preserve the
DQ4BMUX configuration needed by the already-tested BGA board. Test both
20/25 MHz crystals and each supported DDR3 rate/package combination.

Implement that specification without importing vendor source or merely
renaming its functions. Record how the specification was obtained. A strict
clean-room process requires a separately controlled specification and
implementation process; this patch does not claim that separation.

Keep a tested boot image available for recovery. Do not replace training with
empty success stubs, fixed delay values, or an undisclosed fallback to the
original object files.

## Validation

Run `sh tests/en7523/run.sh` with a native C compiler. It checks every virtual
register token, all 528 valid field shapes, field-list writes, two-bank PHY
broadcast, literal physical writes, five RAM alias models, scratch restoration,
failed/corrupt readback, and cold/warm boot sequencing. Undefined-behavior
sanitization is enabled.

The three unchanged calibration C sources were also compiled to native
objects against the replacement interface. The DDR2 entry in the unchanged
`dramc_pi_main.c` produces pre-existing warnings: a missing prototype for
`vApplyConfigBeforeCalibration_PC2` and index-one writes to single-rank
arrays. The normal EN7523 entry remains DDR3; this patch does not repair or
validate the DDR2 path. A separate differential check against the baseline
HAL passed all 262,144 encoded addresses and 2,000 randomized masked-write
cases for the existing virtual-token API.

These are host-side tests of MMIO and RAM models. They do not execute DDR
training, prove analog timing margins, validate board boot, or build and link a
complete ARM firmware image. Apply the patch to the recorded baseline with
`git am --keep-cr` (the removed vendor snapshot contains CRLF files) and
validate BL22 on recoverable hardware before deployment.

## Repository history

Deleting a file in this patch removes it from the new tree only. Older commits
and already-published forks can still contain the removed files. No history
rewrite or remote repository modification is performed by this patch.
