import os
import sqlite3
import threading
import time
from datetime import datetime
import serial
import pynmea2
from gpiozero import LED, Button

PORTA_GPS = "/dev/ttyACM0"  # Troque para /dev/ttyUSB0 se necessário
BAUDRATE = 9600
DIRETORIO_BASE = os.path.dirname(os.path.abspath(__file__))
BANCO_DADOS = os.path.join(DIRETORIO_BASE, "coletas.db")

led_vermelho = LED(17)  # Pino físico 11
led_azul = LED(27)      # Pino físico 13
led_verde = LED(22)     # Pino físico 15
botao = Button(23, pull_up=True, bounce_time=0.25)  # Pino físico 16

lock_gps = threading.Lock()
ultimo_fix = {
    "valido": False,
    "lat": None,
    "lon": None,
    "sats": 0
}

def inicializar_banco():
    conn = sqlite3.connect(BANCO_DADOS)
    cursor = conn.cursor()
    cursor.execute("""
        CREATE TABLE IF NOT EXISTS registros (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp_rtc TEXT NOT NULL,
            latitude REAL NOT NULL,
            longitude REAL NOT NULL,
            satelites INTEGER,
            sincronizado INTEGER DEFAULT 0
        )
    """)
    conn.commit()
    conn.close()

def ao_pressionar_botao():
    with lock_gps:
        valido = ultimo_fix["valido"]
        lat = ultimo_fix["lat"]
        lon = ultimo_fix["lon"]
        sats = ultimo_fix["sats"]

    if not valido or lat is None or lon is None:
        print("[AVISO] Botão acionado sem sinal de GPS! Ponto ignorado.", flush=True)
        led_vermelho.blink(on_time=0.12, off_time=0.12, n=3, background=True)
        return

    agora_rtc = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    conn = sqlite3.connect(BANCO_DADOS)
    cursor = conn.cursor()
    cursor.execute(
        "INSERT INTO registros (timestamp_rtc, latitude, longitude, satelites) VALUES (?, ?, ?, ?)",
        (agora_rtc, lat, lon, sats)
    )
    conn.commit()
    conn.close()

    print(f"[GRAVADO] {agora_rtc} | Lat: {lat:.6f}, Lon: {lon:.6f} | Sats: {sats}", flush=True)
    led_verde.blink(on_time=0.15, off_time=0.15, n=3, background=True)

def main():
    inicializar_banco()
    botao.when_pressed = ao_pressionar_botao

    led_vermelho.on()
    led_azul.off()
    led_verde.off()

    print(f"Iniciando leitura do GPS em {PORTA_GPS}...", flush=True)

    while True:
        try:
            with serial.Serial(PORTA_GPS, BAUDRATE, timeout=1) as ser:
                while True:
                    linha = ser.readline().decode("ascii", errors="replace").strip()
                    if linha.startswith("$GPGGA") or linha.startswith("$GNGGA"):
                        try:
                            msg = pynmea2.parse(linha)
                            if msg.gps_qual and int(msg.gps_qual) > 0:
                                with lock_gps:
                                    ultimo_fix["valido"] = True
                                    ultimo_fix["lat"] = msg.latitude
                                    ultimo_fix["lon"] = msg.longitude
                                    ultimo_fix["sats"] = int(msg.num_sats)
                                led_vermelho.off()
                                led_azul.on()
                            else:
                                with lock_gps:
                                    ultimo_fix["valido"] = False
                                led_azul.off()
                                led_vermelho.on()
                        except pynmea2.ParseError:
                            continue
        except serial.SerialException as e:
            print(f"[ERRO SERIAL] Tentando reconectar em 3s: {e}", flush=True)
            with lock_gps:
                ultimo_fix["valido"] = False
            led_azul.off()
            led_vermelho.on()
            time.sleep(3)
        except KeyboardInterrupt:
            print("\nEncerrando sistema.", flush=True)
            break

    led_vermelho.off()
    led_azul.off()
    led_verde.off()

if __name__ == "__main__":
    main()