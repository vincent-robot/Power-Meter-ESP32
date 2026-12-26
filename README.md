# Power-Meter-ESP32

Capteur de puissance électrique en temps réel basé sur un **ESP32** et une pince ampèremétrique **SCT-013**, transmettant les mesures par **Wi-Fi** vers un broker **MQTT** (par exemple pour une intégration avec **OpenHAB** ou **Home Assistant**).

---

## Description fonctionnelle

L'objectif du projet est de mesurer de manière non invasive la consommation électrique sur un câble secteur monophasé (230 V / 50 Hz) et de publier la puissance mesurée sur un topic MQTT à intervalles réguliers.

### Fonctionnalités principales

- **Mesure non invasive** du courant par pince ampèremétrique autour d'un seul conducteur (phase **ou** neutre).
- **Calcul du courant efficace ($I_{\text{rms}}$)** par échantillonnage analogique continu sur l'ESP32.
- **Publication MQTT** de la puissance (en watts / VA, arrondie à l'entier) sur le topic `powersensor/power`.
- **Reconnexion automatique non bloquante** au Wi-Fi et au broker MQTT en cas de coupure.
- **Mise à jour Over-The-Air (OTA)** via `ArduinoOTA` (nom d'hôte : `PowerSensor`).
- **Diagnostic à distance** grâce à une interface **WebSerial** accessible sur le port 80.

### Architecture globale

```mermaid
flowchart LR
    A["Câble secteur (phase ou neutre)"] --> B["Pince SCT-013"]
    B --> C["Pont diviseur 3,3 V / 1,65 V + découplage"]
    C --> D["ESP32 (GPIO 34 - ADC 12 bits)"]
    D --> E["Wi-Fi"]
    E --> F["Broker MQTT (powersensor/power)"]
    F --> G["OpenHAB / Home Assistant"]
    D -.-> H["WebSerial (port 80) & OTA"]
```

### Limite importante : absence de prise en compte du déphasage ($\cos \varphi$)

Ce montage mesure uniquement le **courant** et multiplie la valeur efficace obtenue par une **tension secteur supposée constante** ($U = 230\text{ V}$) :

$$S = U \times I_{\text{rms}}$$

Comme la tension n'est pas mesurée en parallèle du courant, le **déphasage $\varphi$** entre la tension et le courant n'est pas pris en compte. Le projet calcule donc la **puissance apparente $S$** (en **VA**) et non la **puissance active réelle $P$** (en **W**), qui vaut :

$$P = U \times I_{\text{rms}} \times \cos(\varphi)$$

**Conséquences pratiques :**

- Sur une **charge purement résistive** (radiateur simple, bouilloire, ampoule à incandescence), $\cos(\varphi) \approx 1$ : la mesure est proche de la puissance réelle.
- Sur une **charge inductive ou capacitive** (moteur, compresseur de réfrigérateur, pompe, alimentation à découpage sans PFC), $\cos(\varphi) < 1$ : la valeur publiée **surestime** la puissance réellement consommée (et facturée par le fournisseur).
- De même, si la tension réelle du réseau s'écarte de 230 V, l'erreur se répercute directement sur la puissance estimée.

---

## Documentation associée

| Document | Contenu |
| --- | --- |
| [hardware.md](hardware.md) | Matériel, capteur SCT-013, schéma d'adaptation 0–3,3 V, relevés à l'oscilloscope et précautions secteur. |
| [software.md](software.md) | Architecture du code (`PowerSensor.ino`, `PowerUI`), filtrage DC, calcul RMS, MQTT, OTA et WebSerial. |
| [EnvSetup.md](EnvSetup.md) | Installation d'Arduino IDE, support ESP32, bibliothèques requises et configuration de `secrets.h`. |
| [calibration.md](calibration.md) | Procédure d'étalonnage de `AVRATIO` et piste d'évolution vers la mesure de puissance active. |
| [integrations.md](integrations.md) | Exemples de configuration MQTT pour **OpenHAB** et **Home Assistant**. |

---

## Démarrage rapide

1. **Matériel** : réaliser le circuit de polarisation (pont diviseur 2 × 10 kΩ + condensateur 10 µF) et raccorder la sortie sur le `GPIO 34` de l'ESP32 (voir [hardware.md](hardware.md)).
2. **Environnement** : installer Arduino IDE, la carte ESP32 et les bibliothèques listées dans [EnvSetup.md](EnvSetup.md).
3. **Secrets** : copier [`codeESP32/PowerSensor/secrets.h.example`](codeESP32/PowerSensor/secrets.h.example) vers `codeESP32/PowerSensor/secrets.h` et renseigner vos identifiants Wi-Fi et MQTT.
4. **Calibration** : la constante `AVRATIO` dans [`codeESP32/PowerSensor/PowerUI.h`](codeESP32/PowerSensor/PowerUI.h) est réglée sur `30` pour un capteur **SCT-013-030 (30 A / 1 V)**. Voir [calibration.md](calibration.md) pour un étalonnage fin.
5. **Téléversement** : ouvrir `codeESP32/PowerSensor/PowerSensor.ino`, sélectionner le port série (`/dev/ttyUSB0`) et téléverser (moniteur série à `115200` bauds).

---

## Configuration MQTT

| Paramètre | Valeur actuelle | Fichier |
| --- | --- | --- |
| Client ID | `PowerSensor` | `PowerSensor.ino` |
| Topic publié | `powersensor/power` | `PowerSensor.ino` |
| Format payload | Nombre entier en texte (ex. `1150`) | `PowerSensor.ino` |
| Serveur / Port / Auth | Configurés via `mqttServer`, `mqttPort`, `mqttUser`, `mqttPassword` | `secrets.h` |

Exemple de vérification rapide avec `mosquitto_sub` :

```bash
mosquitto_sub -h <IP_BROKER> -u <USER> -P <PASSWORD> -t "powersensor/power"
```

---

## Licence

Ce projet est distribué sous licence [MIT](LICENSE).

---

## Pistes d'évolutions restantes

- **Schéma KiCad / Fritzing & liste BOM** : remplacer le schéma manuscrit par un schéma propre avec les références exactes des composants (bornier jack 3,5 mm, boîtier, alimentation 5 V).
- **Mesure de la tension (puissance active réelle)** : ajouter un petit transformateur AC-AC (ex. 230 V / 9 V) sur une seconde entrée ADC1 afin d'échantillonner $u(t)$ et $i(t)$ simultanément et de calculer $P$, $S$ et $\cos(\varphi)$.
- **Évolution firmware** : rendre l'acquisition non bloquante pour `ArduinoOTA.handle()` et `client.loop()`, publier en JSON (`{"power": ..., "irms": ...}`) et ajouter un message **Last Will and Testament (LWT)** MQTT.
