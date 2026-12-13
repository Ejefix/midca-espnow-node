# midca-espnow-node — ESP-NOW node firmware

**English** | [Русский](README.ru.md)

> **Status: under development.**
> The project is being actively developed: the API, the set of components and
> the behaviour of the firmware may change at any time. Do not rely on it yet
> as a stable product.

Part of the [MIDCA](https://midca.by/en/) project — open components of the MIDCA control system.

Integration firmware for an ESP-NOW node. **ESP-NOW is the main function**; the
BOOT button, the WS2812 status LED and the Ed25519 manufacturer check are
auxiliary. All of them are the sibling components, pulled in by the IDF
component manager (`main/idf_component.yml`), not copied.

## Components

| Component | Role |
|---|---|
| `ed25519` | manufacturer signature verification (the board must be signed) |
| `espnow` | ESP-NOW link + manager (registration, whitelist, channel scan) |
| `led` | WS2812 status indicator |
| `button` | BOOT button (clicks 1..5, long press) |

## Layout

```
ESP_NOW_NODE/
├── CMakeLists.txt                  project
├── components/app/
│   ├── include/espnow_node.h       entry point class (EspNowNode)
│   ├── include/app_result.h        AppResult enum
│   ├── include/node_error_blink.h  errors -> LED patterns
│   ├── include/node_state_blink.h  normal states -> LED patterns
│   └── src/espnow_node.cpp         the node implementation
├── main/
│   ├── main.cpp                    app_main: init() + begin() loop
│   ├── idf_component.yml           pulls the components from GitHub
│   └── idf_component.local.yml     local development (override_path)
└── sdkconfig.defaults
```

## Logic

`EspNowNode` is the entry point of the node:

```cpp
EspNowNode node;
node.init(kNodeCore);                 // bring-up, once
for (;;) { node.begin(); vTaskDelay(10); }  // poll, forever
```

`init(core)` brings up, in order:

1. status LED on GPIO48;
2. BOOT button on GPIO0;
3. Ed25519 self-check of this board's MAC — on mismatch it prints
   `[ALERT NODE]` and blinks a red error code on the LED;
4. ESP-NOW up;
5. normal state: dim green.

`begin()` polls forever: it shows the normal state (idempotently), processes
ESP-NOW frames and reads the BOOT button:

- **long press** — open the registration window (`Registering`);
- **five clicks** — clear the whitelist (`WhitelistCleared`).

Failures blink a red error code; normal states blink by brightness. See
`node_error_blink.h` and `node_state_blink.h`.

## Core

Everything (the app, the LED task, the ESP-NOW tasks) runs on one core, set in
`main/main.cpp`:

```cpp
constexpr int kNodeCore = 0; // 0 or 1
```

At startup the firmware logs `ready on core N`.

## Build

On a fresh clone the component manager downloads the components from GitHub.
For local development they are taken from disk via `override_path`
(`main/idf_component.local.yml`):

```powershell
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## Update the board signature

The firmware runs only on the board it was signed for. If the log shows

```
[ALERT] signature does not match this board (deviceId=4547492480472)
```

the embedded signature is for another board — re-sign this one:

```powershell
# manual: from the ed25519 project (the signer is not part of this repo)
.\tools\sign_mac.ps1 -Mac <MAC or deviceId>

# or automatic: find the connected board and sign it
.\tools\generate_device_signature.ps1

# then rebuild and flash this project
idf.py build
idf.py -p COMx flash monitor
```

If the `ed25519` component was downloaded by the manager (`managed_components/`),
pass `-OutDir managed_components/ed25519/certs`. The keys and the per-board
signature live in the `ed25519` component's `certs/` folder; only the README and
the `device_signature.h.example` template are committed. The signing key
`mfr_sk.pem` is never committed.

## License

MIT — see [LICENSE](LICENSE).
