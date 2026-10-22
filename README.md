# rigSerial

![preview](examples/serial/img/preview.png)

Serial medium for RigKit: `CSerial` (`rig.io.serial`) and an OS port (Windows COM / POSIX termios). The Serial Monitor window compiles when **rigImGui** is already in the tree.

This is a **trunk**. Protocol leaves (**rigGrbl**, **rigEnttec**) depend on it and do not own a second port layer. Device command names stay in the app or the leaf. There is no Pebble vocabulary here.

An app that only needs the monitor lists **rigImGui** and **rigSerial**. An app that needs GRBL lists **rigGrbl**; nested `pack.json` deps pull this pack. The monitor is not a required dep - Enttec / GRBL smoke stay headless.

```bash
cmake -S packs/rigSerial/examples/serial -B packs/rigSerial/examples/serial/build
cmake --build packs/rigSerial/examples/serial/build --target serial
```

Pi: `termios` on `/dev/ttyUSB*` / `/dev/ttyACM*` / `/dev/ttyAMA*`. Add the user to `dialout`.

[API/docs](https://rigkid.github.io/rigSerial/)
