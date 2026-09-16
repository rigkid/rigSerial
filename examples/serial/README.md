# serial

Example for **rigSerial**: open a COM / tty port, send a line, read the log.

```bash
cmake -S packs/rigSerial/examples/serial -B packs/rigSerial/examples/serial/build
cmake --build packs/rigSerial/examples/serial/build --target serial
```

On Raspberry Pi the user needs the `dialout` group for `/dev/ttyUSB*` / `/dev/ttyACM*`.
