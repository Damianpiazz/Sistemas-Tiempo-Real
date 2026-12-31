from __future__ import annotations

import logging
import os
import time
from typing import Any

import Adafruit_DHT
import requests
from gpiozero import LED

# Configuración (usar variables de entorno; no publicar el token).
BOT_TOKEN = os.getenv("TELEGRAM_BOT_TOKEN", "<BOT_TOKEN>")
CHAT_ID = os.getenv("TELEGRAM_CHAT_ID", "-1001833143833")
TELEGRAM_API = f"https://api.telegram.org/bot{BOT_TOKEN}"

# Hardware (GPIO BCM, según el esquema del informe).
DHT_SENSOR = Adafruit_DHT.DHT22
DHT_PIN = 4
LED_ROJO_PIN = 17
LED_VERDE_PIN = 27

# Tiempos.
ESPERA_RESPUESTA_S = 10
TIMEOUT_HTTP_S = 10

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s %(message)s",
)
logger = logging.getLogger(__name__)


def enviar_mensaje(texto: str) -> None:
    """Envía un mensaje al chat configurado."""
    respuesta = requests.post(
        f"{TELEGRAM_API}/sendMessage",
        data={"chat_id": CHAT_ID, "text": texto},
        timeout=TIMEOUT_HTTP_S,
    )
    respuesta.raise_for_status()


def obtener_ultimo_texto() -> str:
    """Devuelve el texto del último mensaje recibido por el bot."""
    respuesta = requests.get(f"{TELEGRAM_API}/getUpdates", timeout=TIMEOUT_HTTP_S)
    respuesta.raise_for_status()
    datos: dict[str, Any] = respuesta.json()
    resultados = datos.get("result", [])
    if not resultados:
        raise RuntimeError("No hay mensajes en getUpdates; enviá una respuesta al bot.")
    return str(resultados[-1]["message"]["text"])


def leer_sensor() -> tuple[float | None, float | None]:
    """Lee DHT22; devuelve (humedad, temperatura) o (None, None) si falla."""
    humedad, temperatura = Adafruit_DHT.read_retry(DHT_SENSOR, DHT_PIN)
    return humedad, temperatura


def aplicar_control(temperatura: float, consigna: float, led_rojo: LED, led_verde: LED) -> None:
    """Actúa sobre los LEDs: rojo si está por debajo de la consigna, verde si no."""
    if temperatura < consigna:
        led_rojo.on()
        led_verde.off()
    else:
        led_rojo.off()
        led_verde.on()


def apagar_actuadores(led_rojo: LED, led_verde: LED) -> None:
    """Deja los actuadores en estado seguro."""
    led_rojo.off()
    led_verde.off()


def pedir_float(mensaje: str) -> float:
    """Pregunta por Telegram y devuelve la respuesta como float."""
    enviar_mensaje(mensaje)
    time.sleep(ESPERA_RESPUESTA_S)
    texto = obtener_ultimo_texto()
    try:
        return float(texto)
    except ValueError as exc:
        raise ValueError(f"Se esperaba un número, se recibió: {texto!r}") from exc


def main() -> None:
    if "<BOT_TOKEN>" in TELEGRAM_API:
        raise RuntimeError(
            "Configurá TELEGRAM_BOT_TOKEN (variable de entorno) antes de ejecutar."
        )

    led_rojo = LED(LED_ROJO_PIN)
    led_verde = LED(LED_VERDE_PIN)

    try:
        consigna = pedir_float("¿Temperatura deseada? (°C)")
        segundos = int(pedir_float("¿Tiempo de muestreo? (segundos)"))
        if segundos < 1:
            raise ValueError("El tiempo de muestreo debe ser >= 1 segundo.")

        marca_actualizacion = obtener_ultimo_texto()

        while True:
            time.sleep(segundos)
            humedad, temperatura = leer_sensor()

            if humedad is None or temperatura is None:
                logger.warning("Fallo al recuperar los datos del sensor")
                enviar_mensaje("Fallo al recuperar los datos del sensor")
            else:
                reporte = f"Temperatura={temperatura:0.1f}*C Humedad={humedad:0.1f}%"
                logger.info(reporte)
                enviar_mensaje(reporte)
                aplicar_control(float(temperatura), consigna, led_rojo, led_verde)

            ultimo = obtener_ultimo_texto()
            if ultimo != marca_actualizacion:
                logger.info("Mensaje nuevo recibido; se detiene el monitoreo.")
                break
    finally:
        apagar_actuadores(led_rojo, led_verde)


if __name__ == "__main__":
    main()