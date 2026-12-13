# midca-espnow-node — прошивка узла ESP-NOW

[English](README.md) | **Русский**

Часть проекта [MIDCA](https://midca.by/) — открытые компоненты системы управления MIDCA.

Интеграционная прошивка узла ESP-NOW. **Главное — ESP-NOW**; кнопка BOOT,
статусный WS2812-индикатор и проверка подписи Ed25519 — вспомогательные.
Всё это — соседние компоненты, подключённые на месте через
`EXTRA_COMPONENT_DIRS` (без копирования).

## Компоненты

| Компонент | Роль |
|---|---|
| `ed25519` | проверка подписи производителя (плата должна быть подписана) |
| `espnow` | канал ESP-NOW + менеджер (регистрация, белый список, сканер каналов) |
| `led` | статусный индикатор WS2812 |
| `button` | кнопка BOOT (клики 1..5, удержание) |

## Состав

```
ESP_NOW_NODE/
├── CMakeLists.txt                  проект + EXTRA_COMPONENT_DIRS
├── components/app/
│   ├── include/espnow_node.h       класс точки входа (EspNowNode)
│   ├── include/app_result.h        enum AppResult
│   └── src/espnow_node.cpp         реализация узла
├── main/                           app_main: EspNowNode node; node.start()
├── sdkconfig.defaults
└── .vscode/settings.json
```

## Логика

`EspNowNode::start()` создаёт задачу узла, закреплённую за указанным ядром. Задача:

1. индикатор на GPIO48 (создаётся на том же ядре);
2. кнопка BOOT на GPIO0;
3. самопроверка подписи по MAC платы — при несовпадении печатает `[ALERT NODE]`
   и показывает красный аварийный индикатор;
4. поднять ESP-NOW (его задачи наследуют текущее ядро через `xPortGetCoreID()`);
5. статус ожидания: ровный тускло-зелёный.

Дальше она вечно в цикле:
- разбирает кадры ESP-NOW;
- события кнопки:
  - **1 клик** — открыть окно регистрации (синий);
  - **3 клика** — стереть белый список (красные вспышки);
  - **удержание** — пишется в лог.

## Ядро

Всё (задача app, задача LED, задачи ESP-NOW) работает на одном ядре, которое
задаётся в `main/main.cpp`:

```cpp
constexpr int kNodeCore = 0; // 0 или 1
```

`EspNowNode::start()` принимает только 0 или 1. LED создаётся с этим ядром явно;
ESP-NOW создаёт свои задачи на текущем ядре, поэтому наследует ядро узла сам.

## Сборка

Соседние проекты компонентов должны присутствовать (пути в `CMakeLists.txt`
абсолютные):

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

## Обновить подпись платы

Прошивка работает только на той плате, под которую подписана. Если в логе

```
[ALERT] signature does not match this board (deviceId=4547492480472)
```

значит вшита подпись другой платы — переподпишите эту:

```powershell
# Скрипт подписи лежит в проекте Ed25519 (владелец компонента).
D:\MIDCA_IDF\Ed25519\tools\sign_mac.ps1 -Mac <MAC или deviceId>

# Пересобрать и прошить.
idf.py -C D:\MIDCA_IDF\ESP_NOW_NODE build
idf.py -C D:\MIDCA_IDF\ESP_NOW_NODE -p COMx flash monitor
```

Скрипт пишет `Ed25519/components/ed25519/include/device_signature.h` — тот самый
компонент, который этот проект использует через `EXTRA_COMPONENT_DIRS`.
`deviceId` из строки `[ALERT NODE]` можно передать как есть, либо использовать MAC
(`d8:85:ac:cb:22:04`).

Сам ключ подписи (`certs/mfr_sk.pem`) лежит в `Ed25519/certs/` и в git не
попадает.

> Примечание: локально есть ещё необязательный
> `tools/generate_device_signature.ps1`, который подписывает подключённую плату
> автоматически перед сборкой. В репозиторий он **не** входит.

## Лицензия

MIT — см. [LICENSE](LICENSE).
