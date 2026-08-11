# ARIA Scan - ESP32-C5 기능 실행 가이드

## 프로젝트 구조

```text
main/
├── firmware.c
├── wifi.c
├── wifi.h
├── rainbow.c
├── rainbow.h
├── Kconfig.projbuild
└── CMakeLists.txt
```

- `firmware.c` : 프로그램 시작점 및 실행할 기능 관리
- `wifi.c` : WPA2-Enterprise Wi-Fi 연결 기능
- `wifi.h` : `wifi_init()` 함수 공개
- `rainbow.c` : RGB LED 무지개 기능
- `rainbow.h` : `rainbow_start()` 함수 공개
- `Kconfig.projbuild` : Wi-Fi SSID, Username, Password 설정
- `CMakeLists.txt` : 빌드할 C 소스 파일 등록


## 1. Wi-Fi 실행

`firmware.c`에서 `wifi.h`를 불러오고 `wifi_init()`을 실행한다.

```c
#include "wifi.h"

#include "esp_err.h"
#include "nvs_flash.h"

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    wifi_init();
}
```

Wi-Fi 정보는 소스코드에 직접 입력하지 않고 아래 명령어로 설정한다.

```powershell
idf.py menuconfig
```

이후:

```text
ARIA Wi-Fi Configuration
├── Wi-Fi SSID
├── Wi-Fi Username
└── Wi-Fi Password
```

에서 입력하고 저장한다.


## 2. Rainbow LED 실행

`firmware.c`에서 `rainbow.h`를 불러오고 `rainbow_start()`를 실행한다.

```c
#include "rainbow.h"

void app_main(void)
{
    rainbow_start();
}
```

RGB LED가 빨강 → 주황 → 노랑 → 초록 → 파랑 → 남색 → 보라 순서로 반복된다.


## 3. Wi-Fi + Rainbow 함께 실행

```c
#include "wifi.h"
#include "rainbow.h"

#include "esp_err.h"
#include "nvs_flash.h"

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    wifi_init();
    rainbow_start();
}
```

`rainbow_start()`는 내부에 무한 반복문이 있으므로 호출 이후 계속 LED 색상을 변경한다.


## 4. CMakeLists.txt

새로운 `.c` 파일을 추가했다면 반드시 `main/CMakeLists.txt`에도 등록한다.

```cmake
idf_component_register(
    SRCS
        "firmware.c"
        "wifi.c"
        "rainbow.c"
    INCLUDE_DIRS "."
)
```

`.h` 파일은 `SRCS`에 등록하지 않아도 된다.


## 5. 빌드

ESP-IDF 환경을 활성화한 PowerShell에서 프로젝트의 `firmware` 폴더로 이동한 뒤:

```powershell
idf.py build
```


## 6. ESP32-C5에 업로드

현재 보드가 `COM3`인 경우:

```powershell
idf.py -p COM3 flash
```


## 7. 로그 확인

```powershell
idf.py -p COM3 monitor
```

모니터 종료:

```text
Ctrl + ]
```


## 8. Flash + Monitor 한 번에 실행

```powershell
idf.py -p COM3 flash monitor
```

코드를 수정한 뒤 실제 보드에서 바로 확인할 때 가장 편리하다.


## 개발 흐름

```text
코드 수정
   ↓
idf.py build
   ↓
ESP32-C5 USB 연결
   ↓
idf.py -p COM3 flash monitor
   ↓
실제 동작 확인
```