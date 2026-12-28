


#include "PowerUI.h"
#include "secrets.h"
#include <WiFi.h>
#include "PubSubClient.h"

// includes necessaires au fonctionnement de l'OTA :
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// includes necessaires au fonctionnement Webserial
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <WebSerial.h>

// Déclaration d'une variable statique pour suivre le dernier moment où nous avons tenté de nous connecter au wifi
static unsigned long lastWiFiAttempt = 0;
// Définition de l'intervalle entre chaque tentative de reconnexion (par exemple, toutes les 10 secondes)
const long wifiAttemptInterval = 10000; 


// Topic MQTT de publication
#define MQTT_SERIAL_PUBLISH_CH "powersensor/power"
// Variable pour suivre la dernière tentative de connexion MQTT
static unsigned long lastMqttAttempt = 0;
// Intervalle entre chaque tentative de reconnexion (par exemple, 5 secondes)
const long mqttAttemptInterval = 5000; 


static unsigned long lastPublish = 0;
const long publishInterval = 5000; // Publier toutes les 5 secondes
// Fenêtre de mesure : multiple exact de 20 ms (50 Hz) pour limiter l'erreur RMS
// tout en gardant loop() réactive pour ArduinoOTA.handle() et client.loop()
const unsigned int measurementWindowMs = 1000; // 50 périodes à 50 Hz



WiFiClient wifiClient;
PubSubClient client(wifiClient);
AsyncWebServer server(80);
PowerUI emon1;


void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  lastWiFiAttempt = millis();
  Serial.println("WiFi connection started...");
}

void reconnectWiFi() {
    // Vérifie si le WiFi est déconnecté ET si l'intervalle depuis la dernière tentative est écoulé
    if (WiFi.status() != WL_CONNECTED && (millis() - lastWiFiAttempt > wifiAttemptInterval)) {
        
        Serial.println("WiFi disconnected. Reconnecting...");     
        // Redémarre la tentative de connexion
        // Utiliser WiFi.reconnect() est généralement suffisant après un appel initial à WiFi.begin()
        WiFi.reconnect(); 
        
        // Note le moment de la tentative
        lastWiFiAttempt = millis();
    }
    
    // Si nous sommes connectés, on affiche l'IP une seule fois
    if (WiFi.status() == WL_CONNECTED && lastWiFiAttempt != 0) {
        Serial.print("\nWiFi connected! IP: ");
        Serial.println(WiFi.localIP());
        // Réinitialiser le compteur de tentatives après une reconnexion réussie pour qu'il ne s'affiche plus
        lastWiFiAttempt = 0; 
    }
}

void initMqtt() {
  client.setServer(mqttServer, mqttPort);
  Serial.println("MQTT client configured");
}

void reconnectMqtt() {
    // Si la dernière tentative était il y a moins de 5 secondes, on n'essaie pas à nouveau.
    if (millis() - lastMqttAttempt < mqttAttemptInterval) {
        return;
    }
    
    lastMqttAttempt = millis(); // Enregistre le début de la nouvelle tentative
    
    Serial.print("Attempting MQTT connection...");
    WebSerial.print("Attempting MQTT connection...");

    // Tente de se connecter avec le ClientID, l'utilisateur et le mot de passe
    if (client.connect("PowerSensor", mqttUser, mqttPassword)) {
        Serial.println(" Connected!");
        WebSerial.println(" Connected!");

        
    } else {
        // Échec de la connexion
        Serial.print(" Failed, state: ");
        Serial.print(client.state());
        Serial.println(". Will try again in 5 seconds...");
        WebSerial.print(" Failed, state: ");
        WebSerial.print(client.state()); // PubSubClient retourne un code d'erreur (ex: -2, -5)
        WebSerial.println(". Will try again in 5 seconds...");
        
    }
}


void setup() {
  Serial.begin(115200);
  // Configuration explicite de l'ADC1 pour la mesure calibrée en mV
  analogReadResolution(12);
  analogSetPinAttenuation(ANALOGIN, ADC_11db);

  initWiFi();
  
  WebSerial.begin(&server);
  server.begin();
  Serial.println("Webserial started");

  ArduinoOTA.setHostname("PowerSensor"); // on donne une petit nom a notre module
  ArduinoOTA.begin(); // initialisation de l'OTA  
  Serial.println("OTA server started");
  
  initMqtt();

  Serial.println("ESP32 started GO!");
}


void loop() {
    // 1. Gérer les services système
    ArduinoOTA.handle();

    // 2. Gérer la reconnexion WiFi (NON-BLOQUANT)
    reconnectWiFi(); 
    if (WiFi.status() != WL_CONNECTED) {
        return; 
    }

    // 3. Gérer la reconnexion MQTT (NON-BLOQUANT)
    if (!client.connected()) {
        reconnectMqtt();
        return; 
    }
    client.loop(); // *Essentiel* pour le fonctionnement MQTT

    // 4. LOGIQUE APPLICATIVE (Publication) - Seulement si tout est OK

    if (millis() - lastPublish >= publishInterval) {
       lastPublish = millis();
       
    // ... Logique de lecture, conversion et publication
    double UI = emon1.calcVI(measurementWindowMs);
    char UIString[8];
    dtostrf(UI, 1, 0, UIString);

    if (!client.publish(MQTT_SERIAL_PUBLISH_CH, UIString)) {
        Serial.println("MQTT publish failed");
        WebSerial.println("MQTT publish failed");
    }
    Serial.print("Power UI : "); Serial.print(UI); Serial.println(" VA");
    WebSerial.print("Power UI : "); WebSerial.print(UI); WebSerial.println(" VA");
  
  }
 
}
