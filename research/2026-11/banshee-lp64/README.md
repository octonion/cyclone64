# Cyclone and Banshee native LP64 experiments

The November 13 porting work began with a sparse page-ownership map and then added a sparse pointer-translation map for Banshee. These archived experiments predate the native implementation in this repository.

| Source | Contents |
| --- | --- |
| [Cyclone stage one](cyclone64-stage1.zip) | The original radix-map change and its C smoke test. |
| [First standalone Banshee kit](banshee-lp64-kit.zip) | The solver and region-library build with tests for two ownership-map configurations. |
| [Second Banshee kit](v2/README.md) | Both sparse maps, patch scripts, integration tests and the pinned upstream revision. |

## Replay on x86-64 Linux

Both ownership-map configurations in the initial kit, both configurations in the first Banshee kit, and all three map checks in the second kit passed. The second kit's nine recorded SHA-256 checksums matched. From the v2 directory, run `sha256sum -c CHECKSUMS.sha256` and `make check-map` for the standalone checks.

The integration build used the original upstream revision `c19c449365671fa10acad6307a95ffffae86dc69`. Both patch scripts applied. Both static libraries built, as did the region, engine and solver smoke executables. The first integration test, `region_smoke`, terminated with a segmentation fault. Make stopped there, before the engine and solver executables ran. The result concerns this historical kit. See the repository root for the maintained compiler and its tests.
