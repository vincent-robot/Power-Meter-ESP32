# Description du code

Le firmware ESP32 se trouve dans [`codeESP32/PowerSensor/`](codeESP32/PowerSensor/).

---

## Structure des fichiers

| Fichier | Rôle |
| --- | --- |
| [`PowerSensor.ino`](codeESP32/PowerSensor/PowerSensor.ino) | Sketch principal : Wi-Fi, MQTT, OTA, WebSerial et boucle de publication. |
| [`PowerUI.h`](codeESP32/PowerSensor/PowerUI.h) | Déclaration de la classe `PowerUI` et des constantes matérielles/de calibration. |
| [`PowerUI.cpp`](codeESP32/PowerSensor/PowerUI.cpp) | Algorithme d'échantillonnage, suppression de l'offset DC et calcul de la puissance apparente. |
| `PubSubClient.h` / `PubSubClient.cpp` | Bibliothèque client MQTT embarquée dans le projet. |
| [`secrets.h.example`](codeESP32/PowerSensor/secrets.h.example) | Modèle pour `secrets.h` (identifiants Wi-Fi et MQTT, non versionné). |

---

## Déroulement du programme principal (`PowerSensor.ino`)

### Phase d'initialisation (`setup()`)

1. Ouvre la liaison série (`Serial.begin(115200)`).
2. Lance la connexion Wi-Fi en mode station (`initWiFi()`).
3. Démarre le serveur web asynchrone (port `80`) et **WebSerial** (`WebSerial.begin(&server)`).
4. Configure et démarre **ArduinoOTA** avec le nom d'hôte `PowerSensor`.
5. Configure le serveur et le port MQTT (`initMqtt()`).

### Boucle principale (`loop()`)

La boucle exécute les étapes suivantes à chaque passage :

```mermaid
flowchart TD
    A["ArduinoOTA.handle()"] --> B["reconnectWiFi() (non bloquant, 10 s)"]
    B --> C{"Wi-Fi connecté ?"}
    C -- Non --> Z["return"]
    C -- Oui --> D{"MQTT connecté ?"}
    D -- Non --> E["reconnectMqtt() (non bloquant, 5 s)"]
    E --> Z
    D -- Oui --> F["client.loop()"]
    F --> G{"millis() - lastPublish >= 5000 ?"}
    G -- Non --> Z
    G -- Oui --> H["emon1.calcVI(9997)"]
    H --> I["dtostrf(UI, 1, 0, UIString)"]
    I --> J["client.publish('powersensor/power', UIString)"]
    J --> K["Log WebSerial"]
```

- **Reconnexion Wi-Fi** (`reconnectWiFi`) : si la connexion est perdue, appelle `WiFi.reconnect()` au maximum toutes les `10 000 ms`.
- **Reconnexion MQTT** (`reconnectMqtt`) : en cas de déconnexion du broker, tente de se reconnecter avec le Client ID `"PowerSensor"` au maximum toutes les `5 000 ms`. En cas d'échec, le code d'erreur `client.state()` est affiché sur `Serial` et `WebSerial`.
- **Publication** : convertit le résultat `double UI` en chaîne entière via `dtostrf(UI, 1, 0, UIString)` puis le publie sur `powersensor/power`.

---

## Algorithme de mesure (`PowerUI`)

### Constantes de configuration (`PowerUI.h`)

| Constante | Valeur | Description |
| --- | --- | --- |
| `ANALOGIN` | `34` | Broche ADC utilisée (`GPIO 34`). |
| `SAMPLINGSCALE` | `4095` | Pleine échelle de l'ADC 12 bits de l'ESP32. |
| `ADCVOLTAGE` | `3.3` | Tension de référence de l'ADC (en V). |
| `AVRATIO` | `30` | Rapport ampères/volt du capteur **SCT-013-030** (30 A / 1 V). |
| `VOLTAGE` | `230` | Tension efficace supposée du réseau (en V). |

### Étapes de `PowerUI::calcVI(unsigned int timeout)`

La méthode mesure le courant efficace pendant `timeout` millisecondes :

1. **Échantillonnage** : lit la valeur brute de l'ADC (`analogRead(ANALOGIN)` → entier entre `0` et `4095`).
2. **Suppression de la composante continue (offset ~1,65 V)** via un filtre passe-bas numérique du premier ordre, initialisé à `offsetI = 2048.0` :

   $$\text{offsetI} \leftarrow \text{offsetI} + \frac{\text{sampleI} - \text{offsetI}}{1024}$$

   $$\text{filteredI} = \text{sampleI} - \text{offsetI}$$

   Le signal `filteredI` est ainsi recentré autour de `0`.
3. **Accumulation quadratique** : calcule la somme des carrés `sumI += filteredI * filteredI` et compte `numberOfSamples`.
4. **Calcul de $I_{\text{rms}}$** (avec protection si `numberOfSamples == 0`) :

   $$I_{\text{RATIO}} = \frac{\text{ADCVOLTAGE} \times \text{AVRATIO}}{\text{SAMPLINGSCALE}}$$

   $$I_{\text{rms}} = I_{\text{RATIO}} \times \sqrt{\frac{\text{sumI}}{\text{numberOfSamples}}}$$

5. **Calcul de la puissance apparente** :

   $$S = \text{VOLTAGE} \times I_{\text{rms}}$$

Cette valeur est retournée directement en watts / VA (voir la [limite sur le déphasage dans README.md](README.md#limite-importante--absence-de-prise-en-compte-du-déphasage-cos-φ)).

---

## Points d'attention identifiés

Lors de l'analyse du code actuel, quelques points méritent d'être notés :

1. **Durée de mesure bloquante (`calcVI(9997)`)** : bien que `publishInterval` soit fixé à `5 000 ms`, l'appel à `emon1.calcVI(9997)` bloque la boucle `loop()` pendant près de **10 secondes**. En pratique, une mesure est publiée environ toutes les 10 secondes, et `ArduinoOTA.handle()` / `client.loop()` ne sont pas exécutés pendant cette fenêtre.
2. **Buffer `UIString`** : `char UIString[8]` convient jusqu'à `9 999 999`, ce qui est largement suffisant pour un capteur domestique (quelques milliers de VA).
