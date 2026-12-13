# midca-espnow-node — ESP-NOW node firmware

**English** | [Русский](README.ru.md)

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
│   ├── include/app.h               C++ facade (namespace app)
│   └── src/app.cpp                 integration layer
├── main/                           entry point (app::init + app::loop)
├── sdkconfig.defaults
└── .vscode/settings.json
```

## Logic

`app::start(core)` creates the node task pinned to the given core. The task:

1. LED on GPIO48 (created on the same core);
2. BOOT button on GPIO0;
3. Ed25519 self-check of this board's MAC — on mismatch it prints `[ALERT]`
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

`app::start(core)` rejects anything but 0 or 1. The LED is created with the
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

## License

MIT — see [LICENSE](LICENSE).
