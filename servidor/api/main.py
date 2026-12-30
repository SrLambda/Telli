import json
import sqlite3
import time
from contextlib import asynccontextmanager, closing
from pathlib import Path
from threading import Event

from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse

DB = "/data/telly.sqlite"
TOPIC = "telly/habitat/esp32-01/telemetria"
ready = Event()


def execute(sql, params=()):
    with closing(sqlite3.connect(DB)) as db, db:
        db.row_factory = sqlite3.Row
        return [dict(row) for row in db.execute(sql, params)]


def init_db():
    execute("""CREATE TABLE IF NOT EXISTS lecturas (
        id INTEGER PRIMARY KEY, recibido INTEGER, temperatura REAL, humedad REAL)""")


def guardar(payload):
    if len(payload) > 1024:
        return
    try:
        data = json.loads(payload)
        t, h = data["temperatura"], data["humedad"]
    except (ValueError, TypeError, KeyError, RecursionError):
        return
    if type(t) in (float, int) and type(h) in (float, int) and -50 <= t <= 100 and 0 <= h <= 100:
        execute("INSERT INTO lecturas VALUES(NULL,?,?,?)", (int(time.time()), t, h))


def connected(client, userdata, flags, reason, properties):
    if not reason.is_failure:
        client.subscribe(TOPIC, qos=1)


def subscribed(client, userdata, mid, reasons, properties):
    if reasons and not reasons[0].is_failure:
        ready.set()


@asynccontextmanager
async def lifespan(app):
    import paho.mqtt.client as mqtt

    init_db()
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.username_pw_set("api", Path("/key").read_text().strip())
    client.on_connect = connected
    client.on_subscribe = subscribed
    client.on_disconnect = lambda *_: ready.clear()
    client.on_message = lambda c, u, msg: None if msg.retain else guardar(msg.payload)
    client.connect_async("broker", 1883)
    client.loop_start()
    try:
        yield
    finally:
        client.disconnect()
        client.loop_stop()


app = FastAPI(lifespan=lifespan)


@app.get("/health")
def health():
    if not ready.is_set():
        raise HTTPException(503, "Sin suscripción MQTT")
    execute("SELECT 1 FROM lecturas LIMIT 1")
    return {"mqtt": True}


@app.get("/lecturas")
def lecturas():
    return {"mqtt": ready.is_set(), "ahora": int(time.time()),
            "datos": execute("SELECT * FROM lecturas ORDER BY id DESC LIMIT 60")}


@app.get("/")
def panel():
    return FileResponse(Path(__file__).with_name("panel.html"))
