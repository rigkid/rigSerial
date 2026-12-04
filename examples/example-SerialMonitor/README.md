# example-SerialMonitor

![preview](img/preview.png)

Serial Monitor for **rigSerial**. Scan ports, Open / Close, send a line, read the console.

```bash
cmake -S . -B build
cmake --build build --target example-SerialMonitor
./build/bin/example-SerialMonitor
./build/bin/example-SerialMonitor --screenshot=img/preview.png
```

On Raspberry Pi the user needs the `dialout` group for `/dev/ttyUSB*` / `/dev/ttyACM*`.
