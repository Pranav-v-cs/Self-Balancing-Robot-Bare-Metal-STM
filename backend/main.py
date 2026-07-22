import json
import asyncio
from pathlib import Path
from datetime import datetime, timezone
from typing import List

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field

# ==========================================================
# App
# ==========================================================

app = FastAPI(title="Telemetry API")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

# ==========================================================
# Constants
# ==========================================================

ESP8266_WS = "ws://192.168.1.100/ws"

# ==========================================================
# Storage
# ==========================================================

DATA_DIR = Path(__file__).parent / "data"
DATA_DIR.mkdir(exist_ok=True)

TELEMETRY_FILE = DATA_DIR / "telemetry.jsonl"
PID_CONFIG_FILE = DATA_DIR / "pid_config.jsonl"


def append_jsonl(path: Path, data: dict) -> None:
    with open(path, "a") as f:
        f.write(json.dumps(data) + "\n")


def read_last_line(path: Path) -> dict | None:
    if not path.exists():
        return None

    lines = path.read_text().strip().splitlines()
    if not lines:
        return None

    return json.loads(lines[-1])


def read_recent_telemetry(limit: int) -> List[dict]:
    if not TELEMETRY_FILE.exists():
        return []

    lines = TELEMETRY_FILE.read_text().strip().splitlines()
    recent = lines[-limit:]
    return [json.loads(line) for line in recent]


# ==========================================================
# WebSocket Broadcast (React clients)
# ==========================================================

connected_clients: list[WebSocket] = []


async def broadcast(sample: dict) -> None:
    dead = []
    for ws in connected_clients:
        try:
            await ws.send_json(sample)
        except Exception:
            dead.append(ws)
    for ws in dead:
        connected_clients.remove(ws)


# ==========================================================
# ESP8266 Connection
# ==========================================================

esp_connection: WebSocket | None = None


async def forward_to_esp(message: dict) -> bool:
    global esp_connection

    if esp_connection is None:
        return False

    try:
        await esp_connection.send_json(message)
        return True
    except Exception:
        esp_connection = None
        return False


# ==========================================================
# Models
# ==========================================================


class TelemetrySample(BaseModel):
    ACCEL_ANGLE: float = Field(default=0.0)
    GYRO_ANGLE: float = Field(default=0.0)
    KALMAN_ANGLE: float = Field(default=0.0)
    PID_OUT: float = Field(default=0.0)
    PWM_OUT: float = Field(default=0.0)
    timestamp: str | None = None


class PidGains(BaseModel):
    kp: float = 25.0
    ki: float = 0.0
    kd: float = 0.8


class TelemetryBatch(BaseModel):
    samples: List[TelemetrySample]


# ==========================================================
# PID State (loaded from disk on startup)
# ==========================================================


def load_pid_gains() -> PidGains:
    saved = read_last_line(PID_CONFIG_FILE)
    if saved is None:
        return PidGains()
    return PidGains(**saved)


pid_gains = load_pid_gains()


# ==========================================================
# Routes
# ==========================================================


@app.post("/telemetry")
async def receive_telemetry(sample: TelemetrySample):
    data = sample.model_dump()

    if data["timestamp"] is None:
        data["timestamp"] = datetime.now(timezone.utc).isoformat()

    append_jsonl(TELEMETRY_FILE, data)
    await broadcast(data)

    return {"status": "ok"}


@app.post("/telemetry/batch")
async def receive_telemetry_batch(batch: TelemetryBatch):
    for sample in batch.samples:
        data = sample.model_dump()

        if data["timestamp"] is None:
            data["timestamp"] = datetime.now(timezone.utc).isoformat()

        append_jsonl(TELEMETRY_FILE, data)
        await broadcast(data)

    return {"status": "ok", "count": len(batch.samples)}


@app.get("/telemetry/history")
def get_history(limit: int = 100):
    return read_recent_telemetry(limit)


@app.get("/pid")
def get_pid():
    return pid_gains.model_dump()


@app.post("/pid")
async def set_pid(gains: PidGains):
    global pid_gains

    pid_gains = gains
    append_jsonl(PID_CONFIG_FILE, pid_gains.model_dump())

    forwarded = await forward_to_esp(pid_gains.model_dump())

    return {
        "status": "ok",
        "gains": pid_gains.model_dump(),
        "forwarded_to_esp": forwarded,
    }


@app.get("/esp/status")
def esp_status():
    return {"connected": esp_connection is not None}


# ==========================================================
# WebSocket Endpoints
# ==========================================================


@app.websocket("/esp")
async def esp_endpoint(ws: WebSocket):
    global esp_connection

    await ws.accept()
    esp_connection = ws

    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        esp_connection = None


@app.websocket("/ws")
async def websocket_endpoint(ws: WebSocket):
    await ws.accept()
    connected_clients.append(ws)

    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        connected_clients.remove(ws)


# ==========================================================
# Static Files (React frontend)
# ==========================================================

DIST_DIR = Path(__file__).parent.parent / "frontend" / "dist"

app.mount("/", StaticFiles(directory=DIST_DIR, html=True))
