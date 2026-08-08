#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "config.h"

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastTelemetry = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;

uint32_t sequence = 0;

enum NetworkState
{
    STARTUP,
    WIFI_CONNECTING,
    ONLINE,
    DEGRADED,
    MESH_ONLY,
    RECOVERY
};

NetworkState state = STARTUP;

const char* getStateName()
{
    switch (state)
    {
        case STARTUP:
            return "STARTUP";

        case WIFI_CONNECTING:
            return "WIFI_CONNECTING";

        case ONLINE:
            return "ONLINE";

        case DEGRADED:
            return "DEGRADED";

        case MESH_ONLY:
            return "MESH_ONLY";

        case RECOVERY:
            return "RECOVERY";

        default:
            return "UNKNOWN";
    }
}

void connectWiFi()
{
    if (WiFi.status() == WL_CONNECTED)
        return;

    state = WIFI_CONNECTING;

    Serial.println();
    Serial.println("[WIFI] Conectando...");

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);

    WiFi.begin(
        WIFI_SSID,
        WIFI_PASSWORD
    );

    unsigned long start = millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - start < 20000
    )
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("[WIFI] CONECTADO");

        Serial.print("[WIFI] IP: ");
        Serial.println(WiFi.localIP());

        Serial.print("[WIFI] RSSI: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");

        state = RECOVERY;
    }
    else
    {
        Serial.println("[WIFI] FALHA");

        state = MESH_ONLY;
    }
}

void connectMQTT()
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    if (mqttClient.connected())
        return;

    Serial.println("[MQTT] Conectando...");

    String clientId =
        String(NODE_ID) +
        "-" +
        String((uint32_t)ESP.getEfuseMac(), HEX);

    if (
        mqttClient.connect(
            clientId.c_str(),
            MQTT_USER,
            MQTT_PASSWORD
        )
    )
    {
        Serial.println("[MQTT] CONECTADO");

        mqttClient.publish(
            MQTT_STATUS_TOPIC,
            "ONLINE",
            true
        );

        state = ONLINE;
    }
    else
    {
        Serial.print("[MQTT] ERRO: ");
        Serial.println(mqttClient.state());

        state = DEGRADED;
    }
}

void publishTelemetry()
{
    if (!mqttClient.connected())
        return;

    StaticJsonDocument<768> doc;

    doc["node_id"] = NODE_ID;
    doc["sequence"] = sequence++;
    doc["uptime_ms"] = millis();

    JsonObject network =
        doc.createNestedObject("network");

    network["wifi"] =
        WiFi.status() == WL_CONNECTED;

    network["mqtt"] =
        mqttClient.connected();

    network["state"] =
        getStateName();

    if (WiFi.status() == WL_CONNECTED)
    {
        network["rssi"] =
            WiFi.RSSI();

        network["ip"] =
            WiFi.localIP().toString();
    }

    JsonObject device =
        doc.createNestedObject("device");

    device["chip"] =
        ESP.getChipModel();

    device["cpu_mhz"] =
        ESP.getCpuFreqMHz();

    device["free_heap"] =
        ESP.getFreeHeap();

    JsonObject mesh =
        doc.createNestedObject("mesh");

    mesh["enabled"] = false;
    mesh["status"] = "PENDING";
    mesh["transport"] = "WIFI";

    JsonObject power =
        doc.createNestedObject("power");

    power["status"] =
        "PENDING";

    char payload[768];

    serializeJson(
        doc,
        payload,
        sizeof(payload)
    );

    Serial.println();
    Serial.println("[TELEMETRY]");
    Serial.println(payload);

    if (
        mqttClient.publish(
            MQTT_TOPIC,
            payload
        )
    )
    {
        Serial.println(
            "[MQTT] Telemetria enviada"
        );
    }
    else
    {
        Serial.println(
            "[MQTT] Falha no envio"
        );
    }
}

void mqttCallback(
    char* topic,
    byte* payload,
    unsigned int length
)
{
    Serial.print("[MQTT] Topic: ");
    Serial.println(topic);

    Serial.print("[MQTT] Mensagem: ");

    for (
        unsigned int i = 0;
        i < length;
        i++
    )
    {
        Serial.print(
            (char)payload[i]
        );
    }

    Serial.println();
}

void printStatus()
{
    Serial.println();
    Serial.println("================================");
    Serial.println("         STATUS DO NODE");
    Serial.println("================================");

    Serial.print("NODE: ");
    Serial.println(NODE_ID);

    Serial.print("STATE: ");
    Serial.println(getStateName());

    Serial.print("CHIP: ");
    Serial.println(ESP.getChipModel());

    Serial.print("CPU: ");
    Serial.print(ESP.getCpuFreqMHz());
    Serial.println(" MHz");

    Serial.print("HEAP: ");
    Serial.println(ESP.getFreeHeap());

    Serial.print("WIFI: ");

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("ONLINE");

        Serial.print("IP: ");
        Serial.println(WiFi.localIP());

        Serial.print("RSSI: ");
        Serial.println(WiFi.RSSI());
    }
    else
    {
        Serial.println("OFFLINE");
    }

    Serial.print("MQTT: ");

    if (mqttClient.connected())
        Serial.println("ONLINE");
    else
        Serial.println("OFFLINE");

    Serial.print("UPTIME: ");
    Serial.print(millis() / 1000);
    Serial.println(" s");

    Serial.println("================================");
}

void setup()
{
    Serial.begin(
        SERIAL_BAUDRATE
    );

    delay(1500);

    Serial.println();
    Serial.println();
    Serial.println("########################################");
    Serial.println("#          IOT-MESH RESILIENT          #");
    Serial.println("########################################");

    Serial.print("NODE: ");
    Serial.println(NODE_ID);

    mqttClient.setServer(
        MQTT_HOST,
        MQTT_PORT
    );

    mqttClient.setCallback(
        mqttCallback
    );

    connectWiFi();

    if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        connectMQTT();
    }

    printStatus();
}

void loop()
{
    if (
        WiFi.status() !=
        WL_CONNECTED
    )
    {
        if (
            millis() - lastWiFiAttempt >=
            WIFI_RECONNECT_INTERVAL_MS
        )
        {
            lastWiFiAttempt = millis();

            Serial.println(
                "[NETWORK] Wi-Fi perdido"
            );

            mqttClient.disconnect();

            connectWiFi();
        }
    }

    if (
        WiFi.status() ==
        WL_CONNECTED &&
        !mqttClient.connected()
    )
    {
        if (
            millis() - lastMQTTAttempt >=
            MQTT_RECONNECT_INTERVAL_MS
        )
        {
            lastMQTTAttempt = millis();

            connectMQTT();
        }
    }

    if (mqttClient.connected())
    {
        mqttClient.loop();
    }

    if (
        millis() - lastTelemetry >=
        TELEMETRY_INTERVAL_MS
    )
    {
        lastTelemetry = millis();

        if (mqttClient.connected())
        {
            publishTelemetry();
        }
        else
        {
            Serial.println(
                "[TELEMETRY] MQTT indisponível"
            );

            Serial.println(
                "[TELEMETRY] Fallback LoRa será implementado"
            );
        }
    }

    static unsigned long lastStatus = 0;

    if (
        millis() - lastStatus >=
        60000
    )
    {
        lastStatus = millis();

        printStatus();
    }

    delay(10);
}
