# PMS5003T 측정

ESP32-C5에서 PMS5003T의 실제 대기환경 PM2.5, PM1.0, PM10 값을 USB 시리얼로 반복 출력합니다. Wi-Fi 연결 여부와 관계없이 측정합니다. API URL과 토큰을 설정하면 예열 후 최신 PM2.5·PM10·온도·습도를 별도 작업에서 전송합니다.

## 배선

| PMS5003T | ESP32-C5 |
| --- | --- |
| TX | RX0 / GPIO12 |
| RX | TX0 / GPIO11 |
| VCC | 5V |
| GND | GND |

센서 통신은 9600 baud, 8N1입니다. TX0/RX0를 센서에 사용하므로 로그 콘솔은 USB Serial/JTAG로 설정합니다. 센서의 32바이트 프레임에서 헤더, 길이, 체크섬, 오류 코드를 확인한 측정값만 출력합니다. 처음 30초는 `WARMUP`으로 표시합니다.

프로토콜 참고: [PyPMS의 Plantower 센서 구현 문서](https://avaldebe.github.io/PyPMS/sensors/Plantower/).

## 빌드 및 실행

```bash
cd /Users/dooreplay/projects/aria-scan/firmware
source ~/esp/esp-idf/export.sh
idf.py build
idf.py -p /dev/cu.usbmodem101 flash monitor
```

이미 업로드한 프로그램의 출력만 보려면:

```bash
idf.py -p /dev/cu.usbmodem101 monitor
```

모니터 종료: `Ctrl+]`. 모니터를 종료해도 보드의 측정은 계속됩니다.

`sdkconfig.defaults`에는 ESP32-C5 타깃, 8MB 플래시, 확장 앱 파티션, USB 콘솔 기본값을 저장했습니다. 기존 `sdkconfig`가 있으면 그 설정이 우선합니다. Wi-Fi 정보는 Git에서 제외된 `sdkconfig`에만 저장하며 `idf.py menuconfig`의 `ARIA Wi-Fi Configuration`에서 변경할 수 있습니다. 사용자 이름을 비우면 일반 비밀번호 방식으로 접속하고, 사용자 이름이 있으면 기존 Enterprise 인증을 사용합니다.


## 로컬 Python API 연동

`backend/main.py`의 `POST /api/measurements` 명세를 사용합니다.

```json
{"device_id":"aria-01","pm25":12.0,"pm10":21.0,"temperature":24.3,"humidity":48.0}
```

`Content-Type: application/json`, `Authorization: Bearer <token>` 헤더를 보냅니다. `device_id`는 기존 값 `aria-01`을 유지합니다. 온도와 습도는 PMS5003T의 내장 센서 실측값이며 별도의 보정은 적용하지 않습니다.

`idf.py menuconfig`에서 다음 값을 설정한 뒤 다시 빌드·업로드합니다.

- `ARIA_API_URL`: 경로까지 포함한 전체 URL. 예: `http://<서버의 LAN IP>:8000/api/measurements`. 보드에서 `localhost`는 개발 PC가 아닙니다.
- `ARIA_API_TOKEN`: 서버의 `ARIA_API_TOKEN` 환경변수와 같은 값.
- `ARIA_API_INTERVAL_SECONDS`: 기본 30초. 전송 완료 또는 실패 후 다음 시도까지의 대기 시간.

예열 중인 값은 전송하지 않습니다. 전송 작업은 최신 측정값 한 개만 보관하며 10초가 지난 값은 버립니다. 네트워크 오류 시 다음 주기에 새 측정값으로 재시도하며, 시리얼 측정은 계속됩니다. HTTP 2xx만 성공으로 처리합니다. HTTPS에는 기본 CA 번들과 실제 NTP 동기화 시간을 사용하며, 인증서 검증을 우회하거나 임의의 날짜를 설정하지 않습니다. URL이나 토큰이 비어 있으면 전송만 비활성화됩니다.

현재 Python 서버는 수신값을 콘솔에 출력하고 응답으로 돌려줍니다. DB 저장 기능은 없습니다.

로컬 서버 실행 예시(토큰을 환경변수에 설정한 터미널에서):

```bash
backend/.venv/bin/python -m uvicorn main:app --app-dir backend --host 0.0.0.0 --port 8000
```

API 계약 테스트:

```bash
backend/.venv/bin/python -m unittest discover -s backend/tests -v
```

테스트는 실제 C 디코더·JSON 직렬화 코드를 컴파일해 만든 요청을 FastAPI ASGI 앱에 전달합니다. 센서 체크섬, 음수 온도, 습도 범위, JSON 버퍼 크기와 API 인증·필수 필드를 검사합니다. PMS5003T 온습도 바이트 해석은 [ESPHome 구현](https://github.com/esphome/esphome/blob/dev/esphome/components/pmsx003/pmsx003.cpp)을 참고했습니다.
