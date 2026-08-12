import os

from fastapi import FastAPI, Header, HTTPException
from pydantic import BaseModel

app = FastAPI(title="ARIA Scan API")

API_TOKEN = os.environ.get("ARIA_API_TOKEN")

class Measurement(BaseModel):
    device_id: str
    pm25: float
    pm10: float
    temperature: float
    humidity: float


@app.get("/")
def root():
    return {
        "message": "ARIA Scan API is running!"
    }


@app.post("/api/measurements")
def create_measurement(
    measurement: Measurement,
    authorization: str | None = Header(default=None),
):
    expected_token = f"Bearer {API_TOKEN}"
    
    print("Authorization received:", authorization is not None)
    print("Authorization length:", len(authorization) if authorization else 0)
    print("Expected auth length:", len(expected_token))
    print("Authorization matches:", authorization == expected_token)

    if not API_TOKEN:
        raise HTTPException(
            status_code=500,
            detail="Server API token is not configured",
        )

    if authorization != expected_token:
        raise HTTPException(
            status_code=401,
            detail="Invalid API token",
        )

    print("=== ARIA Measurement ===")
    print(f"Device: {measurement.device_id}")
    print(f"PM2.5: {measurement.pm25}")
    print(f"PM10: {measurement.pm10}")
    print(f"Temperature: {measurement.temperature}")
    print(f"Humidity: {measurement.humidity}")

    return {
        "success": True,
        "message": "Measurement received",
        "data": measurement,
    }