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