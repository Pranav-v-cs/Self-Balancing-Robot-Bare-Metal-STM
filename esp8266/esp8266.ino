/*
 * ==========================================================
 *  ESP8266 Firmware — Self-Balancing Robot Telemetry Bridge
 * ==========================================================
 *
 *  Hardware: ESP-12E / NodeMCU
 *
 *  Interfaces:
 *    Serial     (115200) — Debug / serial monitor
 *    SoftwareSerial (9600) — Cross-MC UART with STM32
 *    WiFi       — HTTP + WebSocket to FastAPI server
 *
 *  STM32 → ESP Telemetry Packet (26 bytes):
 *    [0xAA][accel:4][gyro:4][kalman:4][pid:4][pwm:4][ticks:4][checksum:1]
 *
 *  ESP → STM32 PID Packet (14 bytes):
 *    [0xBB][Kp:4][Ki:4][Kd:4][checksum:1]
 *
 *  Libraries (install via Arduino Library Manager):
 *    - WebSocketsClient  by Markus Sattler
 *    - ArduinoJson       by Benoit Blanchon
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>

/* ==========================================================
 *  Configuration
 * ========================================================== */

// WiFi
const char* WIFI_SSID     = "Pranav's S23+";
const char* WIFI_PASSWORD  = "incorrect123";

// FastAPI Server
const char* SERVER_HOST    = "10.223.127.115";
const uint16_t SERVER_PORT = 8000;

// Serial
#define DEBUG_BAUD   115200
#define STM_BAUD     9600
#define STM_RX_PIN   4   // GPIO4
#define STM_TX_PIN   5   // GPIO5

// Protocol Sync Bytes
#define SYNC_TELEMETRY  0xAA
#define SYNC_PID        0xBB

// Buffer
#define SAMPLE_BUF_SIZE 100

// Timing
#define POST_INTERVAL_MS  1000
#define WIFI_RETRY_MS     5000

/* ==========================================================
 *  Protocol Structs
 * ========================================================== */

struct TelemetryPacket {
    float    accel_angle;
    float    gyro_angle;
    float    kalman_angle;
    float    pid_output;
    float    pwm_out;
    uint32_t ticks;
};

struct PidGains {
    float kp;
    float ki;
    float kd;
};

/* ==========================================================
 *  Globals
 * ========================================================== */

SoftwareSerial stmSerial(STM_RX_PIN, STM_TX_PIN);
WebSocketsClient webSocket;

TelemetryPacket sampleBuffer[SAMPLE_BUF_SIZE];
int sampleCount = 0;

unsigned long lastPostTime   = 0;
unsigned long lastWifiCheck  = 0;

PidGains pendingGains   = { 25.0f, 0.0f, 0.8f };
bool      gainsPending  = false;

/* ==========================================================
 *  WiFi
 * ========================================================== */

void connectWiFi()
{
    Serial.printf("Connecting to %s", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.printf("Connected — IP: %s\n",
                  WiFi.localIP().toString().c_str());
}

void checkWiFi()
{
    if (millis() - lastWifiCheck < WIFI_RETRY_MS)
        return;

    lastWifiCheck = millis();

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi lost — reconnecting...");
        connectWiFi();
    }
}

/* ==========================================================
 *  WebSocket
 * ========================================================== */

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length)
{
    switch (type)
    {
        case WStype_DISCONNECTED:
            Serial.println("[WS] Disconnected");
            break;

        case WStype_CONNECTED:
            Serial.println("[WS] Connected to server");
            break;

        case WStype_TEXT:
        {
            Serial.printf("[WS] Received: %s\n", payload);

            StaticJsonDocument<128> doc;

            if (deserializeJson(doc, payload) == DeserializationError::Ok)
            {
                pendingGains.kp = doc["kp"] | 25.0f;
                pendingGains.ki = doc["ki"] | 0.0f;
                pendingGains.kd = doc["kd"] | 0.8f;
                gainsPending = true;

                Serial.printf("[WS] PID gains queued: Kp=%.2f Ki=%.2f Kd=%.2f\n",
                              pendingGains.kp, pendingGains.ki, pendingGains.kd);
            }
            else
            {
                Serial.println("[WS] JSON parse failed");
            }
            break;
        }

        default:
            break;
    }
}

void connectWebSocket()
{
    String host = String(SERVER_HOST);

    Serial.printf("[WS] Connecting to %s:%d/esp\n",
                  SERVER_HOST, SERVER_PORT);

    webSocket.begin(host, SERVER_PORT, "/esp");
    webSocket.onEvent(webSocketEvent);
    webSocket.setReconnectInterval(3000);
}

/* ==========================================================
 *  UART Protocol — Read Telemetry from STM32
 * ========================================================== */

bool readUartPacket(TelemetryPacket& pkt)
{
    if (!stmSerial.available())
        return false;

    // Wait for sync byte
    if (stmSerial.read() != SYNC_TELEMETRY)
        return false;

    // Wait for full packet (25 more bytes after sync)
    unsigned long start = millis();
    while (stmSerial.available() < 25)
    {
        if (millis() - start > 50)
            return false;
    }

    uint8_t buf[25];
    for (int i = 0; i < 25; i++)
        buf[i] = stmSerial.read();

    // Verify checksum (XOR of sync + 25 payload bytes = 26 bytes total)
    uint8_t checksum = SYNC_TELEMETRY;
    for (int i = 0; i < 24; i++)
        checksum ^= buf[i];

    if (checksum != buf[24])
    {
        Serial.println("[UART] Checksum error");
        return false;
    }

    // Unpack (little-endian, same as ARM)
    memcpy(&pkt.accel_angle, &buf[0],  4);
    memcpy(&pkt.gyro_angle,  &buf[4],  4);
    memcpy(&pkt.kalman_angle,&buf[8],  4);
    memcpy(&pkt.pid_output,  &buf[12], 4);
    memcpy(&pkt.pwm_out,     &buf[16], 4);
    memcpy(&pkt.ticks,       &buf[20], 4);

    return true;
}

/* ==========================================================
 *  UART Protocol — Send PID Gains to STM32
 * ========================================================== */

void sendPidGains(float kp, float ki, float kd)
{
    uint8_t buf[14];

    buf[0] = SYNC_PID;

    memcpy(&buf[1],  &kp, 4);
    memcpy(&buf[5],  &ki, 4);
    memcpy(&buf[9],  &kd, 4);

    // Checksum: XOR of bytes 0..12
    uint8_t checksum = 0;
    for (int i = 0; i < 13; i++)
        checksum ^= buf[i];

    buf[13] = checksum;

    for (int i = 0; i < 14; i++)
        stmSerial.write(buf[i]);

    Serial.printf("[UART] Sent PID: Kp=%.2f Ki=%.2f Kd=%.2f\n", kp, ki, kd);
}

/* ==========================================================
 *  HTTP — Post Telemetry Batch to FastAPI
 * ========================================================== */

void postTelemetryBatch()
{
    if (sampleCount == 0)
        return;

    if (WiFi.status() != WL_CONNECTED)
        return;

    // Build JSON — allocate for worst case
    // Each sample ~80 bytes, 100 samples = ~8KB
    // Use DynamicJsonDocument for flexibility
    DynamicJsonDocument doc(8192);
    JsonArray samples = doc.createNestedArray("samples");

    for (int i = 0; i < sampleCount; i++)
    {
        JsonObject s = samples.createNestedObject();
        s["ACCEL_ANGLE"]  = sampleBuffer[i].accel_angle;
        s["GYRO_ANGLE"]   = sampleBuffer[i].gyro_angle;
        s["KALMAN_ANGLE"] = sampleBuffer[i].kalman_angle;
        s["PID_OUT"]      = sampleBuffer[i].pid_output;
        s["PWM_OUT"]      = sampleBuffer[i].pwm_out;
        s["timestamp"]    = String(sampleBuffer[i].ticks);
    }

    String payload;
    serializeJson(doc, payload);

    // HTTP POST
    WiFiClient client;
    HTTPClient http;

    String url = "http://" + String(SERVER_HOST) + ":" +
                 String(SERVER_PORT) + "/telemetry/batch";

    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST(payload);

    if (httpCode > 0)
    {
        Serial.printf("[HTTP] POST /telemetry/batch — %d (%d samples)\n",
                      httpCode, sampleCount);
    }
    else
    {
        Serial.printf("[HTTP] POST failed: %s\n",
                      http.errorToString(httpCode).c_str());
    }

    http.end();
}

/* ==========================================================
 *  Setup
 * ========================================================== */

void setup()
{
    Serial.begin(DEBUG_BAUD);
    stmSerial.begin(STM_BAUD);

    Serial.println();
    Serial.println("=== Self-Balancing Robot — ESP8266 Bridge ===");

    connectWiFi();
    connectWebSocket();

    lastPostTime = millis();
}

/* ==========================================================
 *  Loop
 * ========================================================== */

void loop()
{
    // Keep WebSocket alive
    webSocket.loop();

    // Check WiFi connection
    checkWiFi();

    // --- Read UART from STM32 ---
    TelemetryPacket pkt;
    if (readUartPacket(pkt))
    {
        if (sampleCount < SAMPLE_BUF_SIZE)
        {
            sampleBuffer[sampleCount++] = pkt;
        }
        else
        {
            // Buffer full — drop oldest, shift
            memmove(&sampleBuffer[0], &sampleBuffer[1],
                    (SAMPLE_BUF_SIZE - 1) * sizeof(TelemetryPacket));
            sampleBuffer[SAMPLE_BUF_SIZE - 1] = pkt;
        }
    }

    // --- Send PID gains to STM32 if pending ---
    if (gainsPending)
    {
        sendPidGains(pendingGains.kp, pendingGains.ki, pendingGains.kd);
        gainsPending = false;
    }

    // --- Post batch to server every 1 second ---
    if (millis() - lastPostTime >= POST_INTERVAL_MS)
    {
        postTelemetryBatch();
        sampleCount = 0;
        lastPostTime = millis();
    }
}
