Status:
    These samples are built using fully open source tools: qaic IDL compiler,
    clang compiler and lld linker.

    qaic is available at: https://github.com/qualcomm/QAIC/

## Host Dependencies

### Build Tools

- **cmake** — build system (3.20 or later)

  ```
  sudo apt install cmake
  ```

- **clang** / **lld** (LLVM) — compiler and linker; LLVM 18 or later for the
  three upstream samples, LLVM 22 or later for the extended HVX samples
  (Hexagon v81 support first shipped in clang 22).

  ```
  sudo apt install clang lld
  ```

  If your distro's clang is older than 22, install the latest release from
  https://apt.llvm.org/ and use the versioned binaries (e.g. `clang-22`,
  `ld.lld-22`); pass `-DCMAKE_C_COMPILER=clang-22` to cmake.

- **qaic** — Qualcomm IDL compiler used to generate skel/stub sources from `.idl` files

  Build and install from: https://github.com/qualcomm/QAIC/

### Libraries and Headers

- **libcdsprpc** + FastRPC headers — provides `rpcmem.h`, `HAP_farf.h`,
  `AEEStdErr.h` and the `cdsprpc` shared library that the test applications
  link against.

  Headers are expected in `/usr/local/include/fastrpc/` and the library in
  `/usr/local/lib/`.  These come from the FastRPC userspace package available
  as part of the Qualcomm Linux platform BSP or the qaic SDK.

### Cross-compilation (aarch64)

The default build targets `aarch64-linux-gnu`.  On an x86_64 host you also need
the aarch64 multilib headers:

```
sudo apt install gcc-aarch64-linux-gnu
```

---

## Building

Only tested on arm64; x86_64 requires cross-build FastRPC libraries.

```
cmake -DCMAKE_C_COMPILER=clang -B build
make -C build
```

Artefacts land under `build/<sample>/`:

- `libNAME_skel.so` — DSP-side skeleton (install into the CDSP library search path)
- `libNAME_stub.so` — host-side stub
- `NAME_test`       — host-side test executable

## Running

Copy the three build artefacts onto the target and run the test binary.
Example for hello-world:

```
# on target:
./hexagon_test
```

---

## Extended samples (HVX, Mojo, library-level)

In addition to the three upstream samples (`hello-world`, `calculator`,
`matrix`), this tree carries four more that illustrate different ways to
get work onto the DSP's HVX unit. All four build against upstream clang
and the public FastRPC headers only — no Hexagon SDK required.

| Sample             | Shows                                               | HVX in your code                  | Extra deps                      |
|--------------------|-----------------------------------------------------|-----------------------------------|---------------------------------|
| `mojo-hello`       | float32 elementwise add (`y += x`) by a Mojo kernel, checked against a host reference | none in C — the Mojo kernel's 32-lane loads/stores lower to HVX | nothing beyond the base deps (`-DMOJO` to regenerate the IR) |
| `calculator-hvx`   | int16 → int64 sum reduction, scalar vs HVX          | explicit `Q6_*` intrinsics from clang | nothing |
| `matrix-hvx`       | int32 elementwise matrix add, scalar vs HVX         | explicit `Q6_*` intrinsics from clang | nothing |
| `qhl-hello`        | HVX `sin()` via QHL's `qhmath_hvx_sin_af`           | none — the library does it        | `-DQHLHUB_ROOT=<path>` (QHLHub checkout) |

### The four ways to get HVX

From the least HVX in user code to the most:

1. **`-fvectorize` + plain C** (no sample in this tree). Loop body stays
   scalar; `-mv81 -mhvx=v81 -mhvx-length=128B -fvectorize -O3` tells clang to
   emit HVX instructions itself. The simplest path — no HVX types, no
   intrinsics.
2. **A high-level kernel language** (`mojo-hello/kernels.mojo`). Written in
   Mojo with 32-lane `unsafe_load`/`unsafe_store` on float32 (one 128-byte
   HVX vector each), compiled down to HVX instructions. The repo ships the
   pre-generated LLVM IR (`hex.ll`) so no Mojo compiler is needed just to
   build; see
   [Regenerating the Mojo IR](#regenerating-the-mojo-ir) to rebuild it.
3. **Explicit clang HVX intrinsics** (`calculator-hvx`, `matrix-hvx`). The
   `Q6_*` macros in `<hvx_hexagon_protos.h>` each map 1:1 to one HVX
   instruction, but it's still C — no inline assembly.
4. **A hand-tuned HVX library** (`qhl-hello` → QHL's `qhmath_hvx`). Zero HVX
   in user code; a single function call reaches a pre-optimized kernel.

### Build

The extended samples need **clang 22 or later** — the `-mv81 -mhvx=v81
-mhvx-length=128B` flags all four pass to the Hexagon back end rely on
v81 support that first shipped in clang 22. Older clangs still build the
three upstream samples, but the four extended ones will fail with
`unknown argument '-mv81'`. Point cmake at a clang 22+ binary:

```
cmake -B build -DCMAKE_C_COMPILER=clang-22
cmake --build build
```

Add `-DQHLHUB_ROOT=/path/to/QHLHub` to also build `qhl-hello`.

### Regenerating the Mojo IR

By default `mojo-hello` links the checked-in `mojo-hello/hex.ll`, so no
Mojo compiler is needed. Pass `-DMOJO=/path/to/mojo` to regenerate it from
`kernels.mojo` instead. That needs a `mojo` that can target Hexagon, and
**the stock `mojo` from PyPI cannot**: it fails with
`target 'hexagon-unknown-unknown-elf' is not supported by this build`.

Hexagon codegen is a compiler plugin, not a separate `mojo` build.
`tools/build-mojo-hello.sh` runs all of the steps below, reusing any
piece that already exists (see its header for overrides). By hand:

1. Build the Dragonfly compiler plugin from Modular's monorepo. It lives
   on `main` only; no Mojo release tag carries it yet.

   ```
   git clone https://github.com/modular/modular.git && cd modular
   ./bazelw build //plugins/dragonfly/Mojo:mojo-compiler-plugin
   ```

2. Install the nightly `mojo` that this checkout pins (the latest
   `[Release] Pin lockfiles to Mojo <version>` commit names it), plus the
   matching `max`. Without `max` the build stops with
   `please install MAX for accelerator support`.

   ```
   pip install --pre "mojo==<version>" "max==<matching version>" \
       --extra-index-url https://whl.modular.com/nightly/simple/
   ```

3. Point `mojo` at the plugin, then check that it lists `hexagon`:

   ```
   export MODULAR_MOJO_MAX_MOJO_PLUGIN_PATHS=$(realpath \
       bazel-bin/plugins/dragonfly/Mojo/libmojo-compiler-plugin.so)
   mojo build --print-supported-targets | grep hexagon
   ```

4. Configure with `-DMOJO`, keeping the variable exported for the build
   too, because both steps run `mojo`:

   ```
   cmake -B build -DCMAKE_C_COMPILER=clang-22 -DMOJO=$(which mojo)
   cmake --build build --target mojo_hello_skel
   ```

At configure time CMake compiles `kernels.mojo` once with the same command
the build uses. On success it prints
`Checking <mojo> for Hexagon codegen - yes`. On failure it prints a warning
with `mojo`'s error and falls back to the checked-in `hex.ll`, so the
build still succeeds. The result is cached per `MOJO` path; change
`-DMOJO` to check again.

Tested with `mojo` 1.4.0.dev2026122405, `max` 27.1.0.dev2026122405 and
the plugin built from the matching `main` commit, on Linux aarch64.

### Picking a DSP architecture

The extended samples target **v81** (Snapdragon X2 Elite / 8 Gen 4+). The
arch is encoded in each sample's `CMakeLists.txt` as the `-mv81 -mhvx=v81
-mhvx-length=128B` compile options on the `*_skel` target. For an older
DSP (v73 / v75 / v79) edit those three flags in each extended sample.
`qhl-hello` additionally passes `-mhvx-ieee-fp` for the IEEE float HVX
instructions that QHL's `qhmath_hvx_sin_af` emits.

### Run

Same as the upstream samples — each test takes `-d <domain>` where `3` is
CDSP (default) and `0` is ADSP. Make sure the matching `lib<name>_skel.so`
is on the DSP's library search path:

```
cd build/<sample>
ADSP_LIBRARY_PATH=$PWD DSP_LIBRARY_PATH=$PWD ./<sample>_test
```

## License

HexagonSamples is licensed under the
[BSD-3-Clause License](https://spdx.org/licenses/BSD-3-Clause.html).
See [LICENSE.txt](LICENSE.txt) for the full license text.

