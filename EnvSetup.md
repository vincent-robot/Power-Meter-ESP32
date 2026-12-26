# Installation de l'environnement de développement

Guide de mise en place de l'environnement sous **Ubuntu 22.04** avec **Arduino IDE** pour compiler et téléverser le firmware sur ESP32.

---

## 1. Installer Arduino IDE

```bash
sudo snap install arduino
```

*(Vous pouvez également utiliser Arduino IDE 2.x téléchargé depuis le site officiel d'Arduino.)*

## 2. Ajouter le support des cartes ESP32

Dans Arduino IDE, installer le gestionnaire de cartes **ESP32** en suivant la procédure Random Nerd Tutorials :
[Installing the ESP32 Board in Arduino IDE](https://randomnerdtutorials.com/installing-the-esp32-board-in-arduino-ide-windows-instructions/)

Paramètres à sélectionner :

- **Port série** : `/dev/ttyUSB0` (à adapter selon votre système)
- **Vitesse du moniteur série** : `115200` bauds

## 3. Bibliothèques nécessaires

Le projet embarque déjà `PubSubClient.h` / `PubSubClient.cpp` dans `codeESP32/PowerSensor/`.

Les bibliothèques suivantes doivent être disponibles dans votre installation Arduino (gestionnaire de bibliothèques ou installation ZIP) :

- **WiFi**, **WiFiUdp**, **ArduinoOTA** (incluses avec le core ESP32)
- **AsyncTCP**
- **ESPAsyncWebServer**
- **WebSerial**

## 4. Configurer les identifiants (`secrets.h`)

Le fichier `secrets.h` est ignoré par Git (voir `.gitignore`) afin de ne pas publier d'identifiants réels.

1. Copier [`codeESP32/PowerSensor/secrets.h.example`](codeESP32/PowerSensor/secrets.h.example) vers `codeESP32/PowerSensor/secrets.h`.
2. Renseigner vos paramètres :

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* mqttServer = "192.168.1.100";
const int mqttPort = 1883;
const char* mqttUser = "YOUR_MQTT_USER";
const char* mqttPassword = "YOUR_MQTT_PASSWORD";
```

## 5. Téléversement et vérification

1. Ouvrir `codeESP32/PowerSensor/PowerSensor.ino`.
2. Compiler puis téléverser via USB.
3. Ouvrir le moniteur série à **`115200` bauds** pour vérifier :
   - le démarrage du Wi-Fi et l'adresse IP obtenue ;
   - le démarrage de **WebSerial** et d'**OTA** (`PowerSensor`) ;
   - la connexion au broker MQTT.
4. Une fois le module sur le réseau, les logs sont également accessibles dans un navigateur à l'adresse :
   `http://<IP_ESP32>/webserial`
