# rigSerial

![preview](examples/example-SerialMonitor/img/preview.png)

Serial medium for RigKit: `CSerial` (`rig.io.serial`) and an OS port (Windows COM / POSIX termios). The Serial Monitor window compiles when **rigImGui** is already in the tree.

This is a **trunk**. Protocol leaves (**rigGrbl**, **rigEnttec**) depend on it and do not own a second port layer. Device command names stay in the app or the leaf. There is no Pebble vocabulary here.

An app that only needs the monitor lists **rigImGui** and **rigSerial**. An app that needs GRBL lists **rigGrbl**; nested `pack.json` deps pull this pack. The monitor is not a required dep - Enttec / GRBL smoke stay headless.

```bash
cmake -S packs/rigSerial/examples/example-SerialMonitor -B packs/rigSerial/examples/example-SerialMonitor/build
cmake --build packs/rigSerial/examples/example-SerialMonitor/build --target example-SerialMonitor
```

Pi: `termios` on `/dev/ttyUSB*` / `/dev/ttyACM*` / `/dev/ttyAMA*`. Add the user to `dialout`.

## Style

Format first-party `src/` and `examples/` with clang-format before commit (never `third_party/`).

```bash
./tools/format.sh
./tools/install-hooks.sh    # once per clone - pre-commit formats staged C/C++
```

Hooks only look for `clang-format` on PATH and warn, without formatting, when it is missing. Put it on PATH:

- **Windows:** install [LLVM](https://github.com/llvm/llvm-project/releases) (enable "Add LLVM to the system PATH"), or `winget install LLVM.LLVM`, then open a new shell. Confirm: `clang-format --version`.
- **macOS:** `brew install clang-format`
- **Linux:** `sudo apt install clang-format`

From a RigKit host checkout, `./tools/install-hooks.sh` wires every pack repo. Full policy: [RigKit packs Style](https://github.com/rigkid/RigKit/blob/main/packs/README.md#style).

[API/docs](https://rigkid.github.io/rigSerial/)
