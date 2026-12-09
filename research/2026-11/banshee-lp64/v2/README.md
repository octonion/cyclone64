# Banshee standalone native LP64 build kit (experimental)

Target: `TokTok/cyclone` commit `c19c449365671fa10acad6307a95ffffae86dc69`
(13 November 2026 inspection).

Banshee is compiled directly from upstream sources, **without** compiling
Cyclone, using GCC or Clang on x86-64 Linux. The source algorithms are not
rewritten. `libbanshee64.a` contains the solver, while
`libbanshee-regions64.a` contains its region allocator.

## Quick start on an internet-connected Linux workstation

```sh
tar xzf banshee-lp64-kit.tar.gz
cd banshee-lp64-kit
./bootstrap.sh
```

Or, with an existing clean upstream checkout:

```sh
git -C /path/to/cyclone checkout c19c449365671fa10acad6307a95ffffae86dc69
python3 patch/apply_stage1.py /path/to/cyclone
python3 patch/apply_stage2.py /path/to/cyclone
make CYCLONE_SRC=/path/to/cyclone all
make CYCLONE_SRC=/path/to/cyclone check
```

## Status (important)

* `make check-map` executes local UBSan tests for both the region-ownership
  radix map (pointer-valued and numeric region IDs) and the separate
  deserialization pointer-translation radix map.
* The **full Banshee objects and integration tests have NOT been compiled or
  run in this environment**: its source repository could be inspected through
  the GitHub connector but not cloned into the local build container.
* The integration test harnesses are *proposed tests*. Passing them on the
  target machine is necessary before describing this as a working port.
* Expect possible portability compile or runtime failures; capture the first
  diagnostics rather than disabling safety checks. `make diagnostics` enables
  extra compiler warning categories but may not be warning-clean.

## Iteration loop

```sh
make -j16 all 2>&1 | tee build.log
make check 2>&1 | tee test.log
```

The first failure should be fixed in the isolated Banshee codebase; only then
attempt the Cyclone compiler bootstrap.

## Tests planned

* Region ownership, 1024 allocation sizes, page spans, and string duplication.
* Engine initialization and variable-variable term unification.
* Term rollback after an explicit clock tick.
* Set inclusion constraints in both setif and setst solvers.
* Standalone sparse high-address mapping stress tests.

Keep the upstream source license/copyright notices when redistributing a
modified Banshee binary. Our added helper files are a separate patch kit.

## Remaining technical risks

* `pages.inc` and region persistence assume some address relationships and
  serialized-pointer layouts. Two independent sparse radix maps address the fixed
  address-table out-of-bounds bugs, but do not yet prove persistence correctness.
* Banshee serialization may contain ABI-dependent pointer-width layouts.
  Use separate 32/64-bit snapshots until the format is audited.
* `fn_ptrs.c` is generated code and may need regeneration if its function
  enumeration is ABI-dependent.
* GCC statement expressions and C extensions are used elsewhere in Cyclone.
* Solver rollback and persistence have not been validated on x86-64 here.

## Source audit update

`rlib/serialize.inc` implements a SECOND 32-bit fixed page map, unrelated to
region ownership: a 2^21-entry address-translation array, plus a 32-bit-only
`TRANSLATEPOINTER` macro in `regions.h`. Stage 2 replaces these on LP64
with a sparse 6-level radix tree. `translate_pointer` is emitted as a
non-inline external function to avoid GNU11 inline linkage ambiguities.

Stage 2 does **not** validate on-disk persistence; ABI-dependent metadata,
page alignment, updater callbacks, and 32-to-64-bit snapshot compatibility
remain unverified. Use new native LP64 snapshots only with caution.

The current container cannot access GitHub over the network, so full build
outputs cannot be produced here. The direct C solver tests were authored
but cannot be certified until run with the upstream sources.
