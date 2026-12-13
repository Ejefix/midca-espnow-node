# midca-espnow-node — прошивка узла ESP-NOW

[English](README.md) | **Русский**

> **Статус: в разработке.**
> Проект активно разрабатывается: API, состав компонентов и поведение прошивки
> могут меняться в любой момент. Пока не стоит рассчитывать на него как на
> стабильный продукт.

Часть проекта [MIDCA](https://midca.by/) — открытые компоненты системы управления MIDCA.

Интеграционная прошивка узла ESP-NOW. **Главное — ESP-NOW**; кнопка BOOT,
статусный WS2812-индикатор и проверка подписи Ed25519 — вспомогательные.
Всё это — соседние компоненты, которые подтягиваются менеджером компонентов
(`main/idf_component.yml`), а не копируются.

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
├── CMakeLists.txt                  проект
├── components/app/
│   ├── include/espnow_node.h       класс точки входа (EspNowNode)
│   ├── include/app_result.h        enum AppResult
│   ├── include/node_error_blink.h  ошибки -> образцы индикатора
│   ├── include/node_state_blink.h  нормальные состояния -> образцы индикатора
│   └── src/espnow_node.cpp         реализация узла
├── main/
│   ├── main.cpp                    app_main: init() + цикл begin()
│   ├── idf_component.yml           тянет компоненты с GitHub
│   └── idf_component.local.yml     локальная разработка (override_path)
└── sdkconfig.defaults
```

## Логика

`EspNowNode` — точка входа узла:

```cpp
EspNowNode node;
node.init(kNodeCore);                 // подъём, один раз
for (;;) { node.begin(); vTaskDelay(10); }  // опрос, вечно
```

`init(core)` поднимает по порядку:

1. статусный индикатор на GPIO48;
2. кнопку BOOT на GPIO0;
3. самопроверку подписи по MAC платы — при несовпадении печатает
   `[ALERT NODE]` и мигает красным кодом ошибки;
4. ESP-NOW;
5. нормальное состояние: тускло-зелёный.

`begin()` опрашивает вечно: показывает нормальное состояние (идемпотентно),
разбирает кадры ESP-NOW и читает кнопку BOOT:

- **удержание** — открыть окно регистрации (`Registering`);
- **пять кликов** — стереть белый список (`WhitelistCleared`).

Ошибки мигают красным кодом, нормальные состояния — яркостью. См.
`node_error_blink.h` и `node_state_blink.h`.

## Ядро

Всё (задача app, задача LED, задачи ESP-NOW) работает на одном ядре, которое
задаётся в `main/main.cpp`:

```cpp
constexpr int kNodeCore = 0; // 0 или 1
```

При старте прошивка печатает `ready on core N`.

## Сборка

В свежем клоне менеджер компонентов скачивает компоненты с GitHub. Для
локальной разработки они берутся с диска через `override_path`
(`main/idf_component.local.yml`):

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
# вручную: из каталога проекта ed25519 (инструмент подписи в этот репозиторий не входит)
.\tools\sign_mac.ps1 -Mac <MAC или deviceId>

# или автоматически: найти подключённую плату и подписать
.\tools\generate_device_signature.ps1

# затем пересобрать и прошить этот проект
idf.py build
idf.py -p COMx flash monitor
```

Если компонент `ed25519` скачан менеджером в `managed_components/`, укажите
`-OutDir managed_components/ed25519/certs`. Ключи и подпись платы лежат в папке
`certs/` компонента `ed25519`; в git попадают только README и шаблон
`device_signature.h.example`. Ключ подписи `mfr_sk.pem` в git не попадает никогда.

## Лицензия

MIT — см. [LICENSE](LICENSE).
