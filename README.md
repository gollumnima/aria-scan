# ARIA Scan 개발 환경

ARIA Scan은 크게 두 환경으로 구성되어 있습니다.

- `backend/` : Python / FastAPI 서버
- `firmware/` : ESP32-C5 / ESP-IDF 펌웨어

두 환경은 사용하는 Python 환경이 다르기 때문에 필요한 환경을 각각 활성화해서 사용합니다.

---

## 1. Backend 개발 환경

### 가상환경 활성화

프로젝트 루트에서 PowerShell을 실행한 뒤:

```powershell
.\backend\.venv\Scripts\Activate.ps1
```

활성화되면 터미널 앞에 다음과 같이 `.venv`가 표시됩니다.

```text
(.venv) C:\Users\hani\drk-project\aria-scan>
```

### 가상환경 종료

```powershell
deactivate
```
 
### macOS에서 가상환경 (권장)

터미널(zsh, bash 등)에서 프로젝트 루트 또는 `backend/` 디렉터리로 이동한 뒤 다음을 실행합니다.

```bash
cd backend
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
pip install -r requirements.txt
```

활성화되면 터미널 프롬프트에 `.venv`가 표시됩니다.

가상환경 종료는 다음을 사용합니다.

```bash
deactivate
```

---

## 2. Firmware 개발 환경

현재 사용 중인 ESP-IDF 버전:

```text
ESP-IDF v6.0.2
```

설치 경로:

```text
C:\esp\v6.0.2\esp-idf
```

### ESP-IDF 환경 활성화

새 PowerShell을 열었을 때 먼저 실행합니다.

```powershell
& "C:\esp\v6.0.2\esp-idf\export.ps1"
```

정상적으로 활성화되었는지 확인:

```powershell
idf.py --version
```

다음과 같이 나오면 정상입니다.

```text
ESP-IDF v6.0.2
```

### Firmware 디렉터리 이동

```powershell
cd firmware
```

### macOS에서 ESP-IDF 설치 및 활성화 (간단 가이드)

ESP-IDF는 macOS에서 공식 설치 스크립트를 사용해 설치하는 것이 편리합니다. 예시(ESP-IDF v6.0.2):

```bash
# esp 디렉터리 생성
mkdir -p $HOME/esp
cd $HOME/esp
# v6.0.2 태그로 클론 (원하는 버전으로 변경)
git clone -b v6.0.2 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh
```

설치가 완료되면 프로젝트의 `firmware/` 작업 터미널에서 ESP-IDF 환경을 활성화합니다.

```bash
cd /path/to/aria-scan/firmware
. $HOME/esp/esp-idf/export.sh
idf.py --version
```

정상적으로 활성화되면 `ESP-IDF v6.0.2`와 같은 버전 정보가 출력됩니다.

참고: 설치 스크립트는 권한 요청 또는 추가 패키지 설치를 요구할 수 있습니다. 자세한 설치 옵션은 ESP-IDF 공식 문서를 참고하세요.

### 설정 변경

```powershell
idf.py menuconfig
```

### 빌드

```powershell
idf.py build
```

### ESP32-C5에 플래시

```powershell
idf.py -p COM3 flash
```

### 플래시 후 시리얼 모니터 실행

```powershell
idf.py -p COM3 flash monitor
```

모니터 종료:

```text
Ctrl + ]
```

### 플래시 — 플랫폼별 요약

플래시/모니터 작업의 기본 명령은 동일하지만 플랫폼별 환경 활성화, 포트 이름, 드라이버, 권한이 다릅니다.

- macOS

```bash
# ESP-IDF 환경 활성화
. $HOME/esp/esp-idf/export.sh

# firmware 디렉터리로 이동
cd /path/to/aria-scan/firmware

# 빌드
idf.py build

# 포트 확인
ls /dev/tty.* /dev/cu.*

# 플래시 + 모니터
idf.py -p /dev/tty.usbserial-XXXX flash monitor
```

주의: macOS에서 포트 이름은 `/dev/tty.*` 또는 `/dev/cu.*` 형태입니다. CH340/CP210x 같은 USB-serial 드라이버가 필요할 수 있고, 권한 문제로 `sudo`가 요구될 수 있습니다.

- Windows (PowerShell)

```powershell
& "C:\esp\v6.0.2\esp-idf\export.ps1"
cd firmware
idf.py build
idf.py -p COM3 flash monitor
```

주의: Windows에서는 포트가 `COM#` 형식이며, 장치 관리자에서 포트를 확인하세요. 드라이버는 제조사 지침에 따라 설치합니다.

---

## 3. Firmware 작업 시작 순서

새 터미널을 열었을 때:

```powershell
& "C:\esp\v6.0.2\esp-idf\export.ps1"
cd firmware
idf.py build
```

ESP32-C5에 바로 올리고 로그까지 확인하려면:

```powershell
idf.py -p COM3 flash monitor
```

---

## 4. Backend와 Firmware 환경 주의사항

Backend의 `.venv`와 ESP-IDF의 Python 환경은 서로 다른 환경입니다.

Backend 작업:

```powershell
.\backend\.venv\Scripts\Activate.ps1
```

Firmware 작업:

```powershell
& "C:\esp\v6.0.2\esp-idf\export.ps1"
```

ESP-IDF 환경에서 다음 오류가 발생하면:

```text
No module named 'click'
This usually means that "idf.py" was not spawned within an ESP-IDF shell environment
```

일반 Python으로 `idf.py`를 실행하고 있는지 확인하고 ESP-IDF 환경을 다시 활성화합니다.

```powershell
& "C:\esp\v6.0.2\esp-idf\export.ps1"
```

---

## 5. 현재 HTTPS 설정 주의

현재 ESP-IDF 6.0.2에서 Render 서버의 인증서 검증 문제로 인해 개발 중에는 서버 인증서 검증을 우회하고 있습니다.

`menuconfig`:

```text
[*] Allow potentially insecure options
[*] Skip server certificate verification by default
```

`api_client.c`에서는 Certificate Bundle을 직접 지정하지 않습니다.

```c
esp_http_client_config_t config = {
    .url = API_URL,
};
```

다음 설정은 현재 사용하지 않습니다.

```c
.crt_bundle_attach = esp_crt_bundle_attach,
```

현재 통신 구조:

```text
ESP32-C5
   ↓
HTTPS (서버 인증서 검증은 현재 우회)
   ↓
Authorization: Bearer API_TOKEN
   ↓
Render / FastAPI
   ↓
HTTP 200
```

> TODO: 실제 장기 운용 전 TLS 서버 인증서 검증 정상화 검토