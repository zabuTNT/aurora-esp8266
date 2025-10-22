#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "aurora.h"
#include "http.h"

// Configurazione WiFi (da platformio.ini)
#ifndef WIFI_SSID
#define WIFI_SSID "MyWifiSSID"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "MySuperPassword"
#endif
#ifndef HTTP_SERVER_PORT
#define HTTP_SERVER_PORT 8100
#endif
#ifndef INVERTER_IP
#define INVERTER_IP "192.168.1.190"
#endif
#ifndef INVERTER_PORT
#define INVERTER_PORT 1470
#endif

ESP8266WebServer server(HTTP_SERVER_PORT);

void setup() {
    Serial.begin(115200);
    Serial.println();
    Serial.println("Aurora ESP8266 Starting...");

    // Inizializza WiFi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.print("Connected! IP address: ");
    Serial.println(WiFi.localIP());

    // Configura server HTTP usando le funzioni complete da http.cpp
    http_start_server(server);

    server.begin();
    Serial.println("HTTP server started on port " + String(HTTP_SERVER_PORT));
    Serial.println("Available endpoints:");
    Serial.println("  http://" + WiFi.localIP().toString() + ":" + String(HTTP_SERVER_PORT) + "/ (dati completi inverter)");
    Serial.println("  http://" + WiFi.localIP().toString() + ":" + String(HTTP_SERVER_PORT) + "/health (health check)");
    Serial.println("  http://" + WiFi.localIP().toString() + ":" + String(HTTP_SERVER_PORT) + "/json (dati JSON completi)");
    Serial.println("  http://" + WiFi.localIP().toString() + ":" + String(HTTP_SERVER_PORT) + "/xml (dati XML completi)");
}

void loop() {
    server.handleClient();
    delay(1);  // Piccolo delay per evitare watchdog
}
