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

- **clang** / **lld** (LLVM) — compiler and linker; LLVM 18 or later recommended

  ```
  sudo apt install clang lld
  ```

  Or install the latest release from https://apt.llvm.org/ and use versioned
  binaries (e.g. `clang-18`, `ld.lld-18`).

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

## License

HexagonSamples is licensed under the
[BSD-3-Clause License](https://spdx.org/licenses/BSD-3-Clause.html).
See [LICENSE.txt](LICENSE.txt) for the full license text.

