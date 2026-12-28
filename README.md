Marceau
=======

Marceau is a library that encapsulates all of the generic functionality of Mirobot and extracts it into a useful library to use to build other products on, including the MeArm WiFi and ArtieMax. It has the following functionality:
 * Asynchronous JSON message processing (Mirobot protocol) over both Serial and WiFi
 * WiFi access point setup and management
 * Captive portal (DNS) setup
 * Web server setup, serving files built into the firmware and from a LittleFS filesystem
 * WebSocket server setup

It's easy to add new commands to Marceau for use with your own projects; see the examples.

Supported boards
----------------

ESP32 (Arduino core 2.x or 3.x), ESP8266, and the Raspberry Pi Pico W and Pico 2 W.

AVR boards such as the Arduino Uno, and Mirobot v1 and v2, are supported over serial only.

### AVR (Arduino Uno, Mirobot v1 and v2)

These boards have 2KB of RAM, so Marceau leaves out everything to do with WiFi:

 * **Not available:** `enableWifi()`, `setHostname()`, `setDefaultAPName()`, the web and WebSocket servers, the
   filesystem, and the `getConfig`, `setConfig`, `resetConfig`, `startWifiScan` and `freeHeap` commands.
 * **Shorter messages:** a command can be up to 179 characters, and its parsed JSON has to fit in 128 bytes.
 * **Settings:** Marceau only stores a version number, in the same place as Marceau 0.0.2 did, so Mirobot v1 and v2
   keep their calibration when they're updated.
 * **Libraries:** the web server libraries below aren't used. The Library Manager still offers to install them, which
   does no harm.

### Raspberry Pi Pico W / Pico 2 W

Use Earle Philhower's [arduino-pico](https://github.com/earlephilhower/arduino-pico) core (add
`https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json` to the Arduino
IDE's *Additional boards manager URLs*, then install *Raspberry Pi Pico/RP2040/RP2350*). The official Arduino Mbed
core isn't supported.

 * **Board:** *Raspberry Pi Pico 2 W* (or *Raspberry Pi Pico W*). WiFi needs a W board; on a Pico without WiFi only
   serial control works.
 * **Flash Size:** pick an option with a filesystem, e.g. *4MB (Sketch: 2MB, FS: 2MB)* on a Pico 2 W, or the files
   under `/a/` can't be served. The EEPROM emulation uses its own 4KB sector on top of that.
 * **Access point:** the same as on ESP boards: the device is at 192.168.4.1, and the WebSocket server is on port 8899.
 * **Default AP name:** `Marceau-XXXX` comes from the board's unique ID rather than the MAC address, which can't be
   read before the access point starts.
 * **Station mode** and the WiFi connect/disconnect events aren't available (they're disabled on every board, see
   Known limitations).

Dependencies
------------

The web and WebSocket servers use the maintained [ESP32Async](https://github.com/ESP32Async) libraries, which must be installed alongside Marceau (the Arduino Library Manager offers to install them automatically):

 * [ESP Async WebServer](https://github.com/ESP32Async/ESPAsyncWebServer) 3.6.0 or later
 * [Async TCP](https://github.com/ESP32Async/AsyncTCP) 3.3.2 or later (ESP32)
 * [ESP Async TCP](https://github.com/ESP32Async/ESPAsyncTCP) 2.0.0 or later (ESP8266)
 * [RPAsyncTCP](https://github.com/ayushsharma82/RPAsyncTCP) 1.3.2 or later (Pico W / Pico 2 W)

Uninstall any older copies by me-no-dev (e.g. `AsyncTCP`, `ESPAsyncTCP`, `ESP Async WebServer` 1.x) so the compiler doesn't pick them up instead.

Marceau bundles its own copy of ArduinoJson 5 and its command API (`ArduinoJson::JsonObject &`) uses it, so a sketch that uses Marceau can't also include ArduinoJson 6 or 7 in the same file. Having ArduinoJson 6 or 7 installed is fine: Marceau keeps the web server (which includes it when present) out of its own headers.

Using Marceau
-------------

```cpp
#include <Marceau.h>

Marceau<2> marcel;   // the number is how many commands you'll add

void setup() {
  marcel.addCmd("version", versionFn, true);   // true: completes immediately
  marcel.addCmd("delay", delayFn, false);      // false: completes later, see cmdComplete()
  marcel.enableSerial(Serial);
  marcel.enableWifi();
  marcel.begin();
}

void loop() {
  marcel.loop();
}
```

 * **Declare the `Marceau` object as a global** (or `static`). Commands may be added from other global objects' constructors, before `marcel` itself has been constructed; that relies on global objects starting zeroed.
 * **Call `marcel.loop()` often.** Serial and WebSocket commands are both run from it.
 * A non-immediate command reports `accepted`; call `marcel.cmdComplete()` from `loop()` when it has finished to send `complete`. Calling it from inside the command function has no effect.
 * Replies go to the stream passed to `enableSerial()` and to every connected WebSocket client (`ws://<device>:8899/websocket`).

Web files and the filesystem
----------------------------

The web server on port 80 serves two sets of files:

 * **Files built into the firmware**, if the sketch defines the table Marceau serves from, typically in a generated `web.h` (see `examples/SimpleDemoWifi`). Without one, Marceau uses an empty table:

   ```cpp
   t_webfiles webFiles[] = { {"/index.html", "text/html", len, data}, ... };
   uint8_t webFileCount = 2;   // must be uint8_t
   ```

   A request for `/x` is also matched by a file named `/x.gz`, which is sent gzip-encoded. `/` serves `/index.html`.
 * **Files on the filesystem**, under the URL prefix `/a/` (e.g. `/a/1.wav` is `/1.wav` on the filesystem).

### LittleFS (replaces SPIFFS)

The filesystem is **LittleFS** on every board. Earlier versions used SPIFFS, which is deprecated, isn't power-loss safe, and has no upload plugin for Arduino IDE 2.x.

 * **ESP32:** Marceau mounts the partition labelled `spiffs`, which is LittleFS's default label, so existing partition tables work unchanged (keep the data partition's name and subtype as `spiffs`). Up to 30 files can be open at once.
 * **ESP8266, Pico W and Pico 2 W:** the filesystem size comes from the board's Flash Size option.
 * **No format on failure.** If the partition doesn't hold a LittleFS filesystem, it isn't mounted and is left untouched. Only the built-in files are served, and the serial console shows:

   ```
   [[[File system info]]]
   Mounted:          NO - upload the data folder
   ```

**Moving a device from SPIFFS to LittleFS:** a SPIFFS image won't mount, so after updating the firmware upload the data folder again as a LittleFS image. Firmware that reads files itself must use `LittleFS` too, e.g. `LittleFS.open()`, or `AudioFileSourceLittleFS` in place of `AudioFileSourceSPIFFS` for ESP8266Audio.

**Uploading the data folder:**

 * **Arduino IDE 2.x:** install the [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload) plugin, close the Serial Monitor, then press `Ctrl+Shift+P` (`Cmd+Shift+P` on macOS) and run *Upload LittleFS*. It uploads the sketch's `data` folder; check the robot's serial output afterwards shows `Mounted: yes`.
 * **Arduino IDE 2.x on a Pico:** the same plugin works; select a Flash Size with a filesystem first.
 * **Command line (ESP32):** build an image with `mklittlefs`, which comes with the ESP32 core, then write it to the data partition with `esptool`. The size and offset must match your partition table; for example, for a 0x5E0000 byte partition at 0x210000:

   ```bash
   mklittlefs -c data -b 4096 -p 256 -s 0x5E0000 littlefs.bin
   ```

   ```bash
   esptool --chip esp32 --port COM5 write-flash 0x210000 littlefs.bin
   ```

### Device settings (EEPROM)

Marceau keeps its own settings (WiFi details and the shared calibration fields) at the start of EEPROM. A
sketch can ask for extra space straight after them for the product's own settings:

```cpp
struct MySettings { float limits[4][2]; } mine;

marcel.reserveDeviceSettings(sizeof(mine) + 3);   // before begin(): +3 for the helpers' header
marcel.begin();
if(!marcel.loadDeviceSettings(&mine, sizeof(mine), 1)){
  // Nothing saved yet, or saved with another version: use defaults
}
...
marcel.saveDeviceSettings(&mine, sizeof(mine), 1);
```

 * **Header:** the helpers store 2 magic bytes and the version byte in front of the data. A block that was never saved, or was saved under another version number, isn't loaded. Raise the version when the layout of your structure changes.
 * **Location:** the area starts at `deviceSettingsOffset()`, which is `2 + sizeof(MarceauSettings)`. Mirobot already keeps its settings there, so Mirobot devices keep their data, and products that don't reserve space behave as before. Marceau's own settings, and `resetConfig`, never touch the area.
 * **If `MarceauSettings` changes size,** the area moves with it, so saved device settings fail their check and go back to defaults once.
 * **Size:** EEPROM is one 4KB flash sector on ESP8266 and on the Pico, and Marceau's own settings use about 350
   bytes of it.

Changes in 1.2.0
----------------

 * **AVR boards work again**, over serial only (see above). They were last supported in 0.0.2.

Changes in 0.1.0
----------------

Changes that affect existing sketches:

 * **Filesystem:** LittleFS replaces SPIFFS (see above); devices need their data folder uploaded again.
 * **Libraries:** the bundled copies of ESPAsyncWebServer, AsyncTCP and ESPAsyncTCP were removed; install the ESP32Async libraries listed under Dependencies.
 * **WebSocket commands run from `loop()`.** They used to run on the network task, concurrently with `loop()` (and on ESP8266 where `delay()` isn't allowed). Incoming messages are queued, up to 2KB in total; if the queue is full or a message is too long, the sender gets `Message dropped: busy or too long`.
 * **`setHostname()`, `setDefaultAPName()` and `notify()` take `const char *`**, so string literals can be passed directly.
 * **Serial replies go to the stream passed to `enableSerial()`**, rather than always to `Serial`.
 * **`webFileCount` must be declared `uint8_t`.** Marceau used to read it as an `int`.
 * **Device settings area:** `reserveDeviceSettings()`, `loadDeviceSettings()` and `saveDeviceSettings()` give a product its own EEPROM space after Marceau's settings (see above).
 * **ESP32 Arduino core 3.x** is supported as well as 2.x, and **ESP8266** is supported.

Fixes:

 * Crashes on malformed commands (e.g. a non-string `cmd`), and buffer overflows from long `id` values and from long SSIDs or passwords in `setConfig`.
 * `setConfig` crashed when WiFi wasn't enabled.
 * A message without `cmd` stalled serial input.
 * Settings storage was 2 bytes short.
 * The default AP name could be random on ESP32: the MAC address is now read from eFuse, before WiFi starts.
 * WebSocket replies are no longer truncated at 2KB.

Known limitations
-----------------

 * **WiFi station mode is disabled:** the device always runs as an access point. `setConfig` still stores `sta_ssid` and `sta_pass`, but the connection code in `MarceauWifi.cpp` is commented out.
 * There's no authentication. Anyone who can connect to the device can send any command, so set an access point password.
