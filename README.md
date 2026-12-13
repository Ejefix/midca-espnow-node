# midca-espnow-node — ESP-NOW node firmware

**English** | [Русский](README.ru.md)

> **Status: under development.**
> The project is being actively developed: the API, the set of components and
> the behaviour of the firmware may change at any time. Do not rely on it yet
> as a stable product.

Part of the [MIDCA](https://midca.by/en/) project — open components of the MIDCA control system.

Integration firmware for an ESP-NOW node. **ESP-NOW is the main function**; the
BOOT button, the WS2812 status LED and the Ed25519 manufacturer check are
auxiliary. All of them are the sibling components, reused in place via
`EXTRA_COMPONENT_DIRS` (no copies).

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
├── CMakeLists.txt                  project + EXTRA_COMPONENT_DIRS
├── components/app/
│   ├── include/espnow_node.h       entry point class (EspNowNode)
│   ├── include/app_result.h        AppResult enum
│   └── src/espnow_node.cpp         the node implementation
├── main/                           app_main: EspNowNode node; node.start()
├── sdkconfig.defaults
└── .vscode/settings.json
```

## Logic

`EspNowNode::start()` creates the node task pinned to the given core. The task:

1. LED on GPIO48 (created on the same core);
2. BOOT button on GPIO0;
3. Ed25519 self-check of this board's MAC — on mismatch it prints `[ALERT NODE]`
   and shows a red alert LED;
4. ESP-NOW up (its tasks inherit the current core via `xPortGetCoreID()`);
5. idle status: steady dim green.

Then it loops forever:
- processes ESP-NOW frames;
- button events:
  - **1 click** — open the registration window (blue);
  - **3 clicks** — clear the whitelist (red blinks);
  - **long press** — logged.

## Core

Everything (the app task, the LED task, the ESP-NOW tasks) runs on one core,
set in `main/main.cpp`:

```cpp
constexpr int kNodeCore = 0; // 0 or 1
```

`EspNowNode::start()` rejects anything but 0 or 1. The LED is created with the
same core explicitly; ESP-NOW creates its tasks on the current core, so it
inherits the node core automatically.

## Build

The sibling component projects must be present (the paths are absolute in
`CMakeLists.txt`):

```
D:/MIDCA_IDF/Ed25519
D:/MIDCA_IDF/ESP_NOW
D:/MIDCA_IDF/LED
D:/MIDCA_IDF/BUTTON
```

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
# The signer lives in the Ed25519 project (the component owner).
D:\MIDCA_IDF\Ed25519\tools\sign_mac.ps1 -Mac <MAC or deviceId>

# Rebuild and flash.
idf.py -C D:\MIDCA_IDF\ESP_NOW_NODE build
idf.py -C D:\MIDCA_IDF\ESP_NOW_NODE -p COMx flash monitor
```

The script writes `Ed25519/components/ed25519/include/device_signature.h` — the
same component this project uses via `EXTRA_COMPONENT_DIRS`. The `deviceId`
from the `[ALERT NODE]` line can be passed as is, or use the MAC form
(`d8:85:ac:cb:22:04`).

The signing key itself (`certs/mfr_sk.pem`) lives in `Ed25519/certs/` and is
never committed.

> Note: locally there is also an optional `tools/generate_device_signature.ps1`
> that signs the connected board automatically before the build. It is **not**
> part of the repository.

## License

MIT — see [LICENSE](LICENSE).
