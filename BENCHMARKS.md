# Benchmarks

**Machine:** Intel Core Ultra 9 185H (6 P-cores, 8 E-cores, 2 low-power E-cores; 22 hardware
threads), Arch Linux, GCC 16.2, Release build (`-O3`).

**Benchmark:** `./build/raytracer bench`: the *Ray Tracing in One Weekend* final scene (487 spheres),
400 × 225 pixels, 10 samples per pixel, rendered 5 times; the table shows the **fastest** run. The
single-threaded runs are pinned to one P-core (`taskset -c 2`); multithreaded runs are not pinned.
`scripts/benchmark.sh` runs both and prints the machine and compiler.

## History

| Lesson | Change | 1 thread | All threads | Speed-up |
|---|---|---|---|---|
| 13 | Baseline: one thread, a list of spheres | 3.68 s | — | 1× |
| 14 | Multithreading: rows handed out to threads | 3.58 s | 0.55 s | 6.7× |
| 15 | Bounding volume hierarchy (ground kept outside the tree) | 0.745 s | 0.11 s | 33× |
| 22 | (One random number per statement: images changed, speed didn't) | 0.651 s | 0.095 s | 38× |

The full final scene (1200 × 675, 100 samples per pixel): about 8 minutes in lesson 12, 56 s with
multithreading, **8.9 s** with the BVH.

## Notes

- **Noise.** Identical runs vary by up to about 9% on this laptop (turbo clocks, temperature,
  background programs). Differences smaller than that aren't meaningful.
- **Core types matter.** The same single-threaded render took 4.0 s on a P-core, 6.2 s on an E-core
  and 14.7 s on a low-power E-core (lesson 13).
- **Thread count.** 16 threads (one per physical core) and 22 threads give nearly the same result;
  hyper-threads add little (lesson 14).
- **`-march=native`** makes the benchmark about 12% faster with identical images (lesson 13), but the
  binary may not run on other CPUs, so it's not the default.

## Latest run

```
| Date | Commit | 1 thread | All threads |
|---|---|---|---|
| 2026-11-30 | 7883fbe | 0.651 s | 0.0945 s |
```
