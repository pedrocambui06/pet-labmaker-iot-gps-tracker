# PET IoT UVR — Coletor Offline de Pontos GPS (Raspberry Pi 3)

Protótipo embarcado *offline-first* desenvolvido no âmbito do **PRÓ-PET Labmaker Iguaçu (UNIOESTE / Itaipu Parquetec)** para mapeamento georreferenciado de rotas e pontos de coleta de resíduos sólidos em Unidades de Valorização de Recicláveis (UVR).

O sistema opera de forma autônoma sem conexão com a internet durante o trajeto: ao pressionar o botão físico, registra a coordenada geográfica atual (GPS) e o carimbo temporal (RTC) em um banco de dados local SQLite (`coletas.db`), deixando os registros marcados para sincronização posterior.

---

## Hardware Utilizado

* **Computador de Placa Única:** Raspberry Pi 3 Model B (Raspberry Pi OS)
* **Receptor GNSS/GPS:** Módulo G-Mouse USB (protocolo NMEA 0183, 9600 bps)
* **Relógio de Tempo Real (RTC):** Módulo DS3231 (barramento I2C)
* **Interface Física (Protoboard):**
  * 1x LED Vermelho + resistor 220 Ω (status: aguardando *fix* de satélites / erro)
  * 1x LED Azul + resistor 220 Ω (status: GPS travado e pronto para coleta)
  * 1x LED Verde + resistor 220 Ω (confirmação visual de gravação no banco)
  * 1x Push-Button (acionamento manual de registro)

---

## Mapeamento de Pinos (GPIO)

| Componente | GPIO (BCM) | Pino Físico (Header 40 pinos) | Função |
| :--- | :---: | :---: | :--- |
| **LED Vermelho** | `GPIO 17` | Pino `11` | Aceso: sem sinal GPS / Pisca 3x: clique ignorado |
| **LED Azul** | `GPIO 27` | Pino `13` | Aceso: sinal GPS válido (*fix* ativo) |
| **LED Verde** | `GPIO 22` | Pino `15` | Pisca 3x: ponto gravado no SQLite |
| **Push-Button** | `GPIO 23` | Pino `16` | Gatilho de gravação (`pull_up=True`, GND no pino `14`) |
| **RTC DS3231** | `SDA / SCL` | Pinos `3` e `5` (+3.3V pino `1`, GND pino `9`) | Mantém data/hora exata em boot offline |

---

## Estrutura do Banco de Dados (`coletas.db`)

Tabela `registros` criada automaticamente pelo `coletor.py`:

| Coluna | Tipo | Descrição |
| :--- | :--- | :--- |
| `id` | `INTEGER` | Identificador sequencial único (PK) |
| `timestamp_rtc` | `TEXT` | Data e hora local fornecida pelo kernel via RTC DS3231 (`YYYY-MM-DD HH:MM:SS`) |
| `latitude` | `REAL` | Latitude em graus decimais (sentença NMEA `$GPGGA` / `$GNGGA`) |
| `longitude` | `REAL` | Longitude em graus decimais |
| `satelites` | `INTEGER` | Número de satélites rastreados no momento do clique |
| `sincronizado` | `INTEGER` | Flag de controle de envio (`0` = pendente, `1` = sincronizado) |

---

## Instalação e Configuração no Raspberry Pi

### 1. Habilitar o RTC DS3231 no Kernel
Adicione a linha abaixo ao final de `/boot/firmware/config.txt` e reinicie a placa:
```ini
dtoverlay=i2c-rtc,ds3231