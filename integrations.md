# Intégration domotique (OpenHAB & Home Assistant)

Le capteur publie la puissance apparente (en VA, format entier texte) sur le topic MQTT :

```text
powersensor/power
```

---

## Vérification préalable du flux MQTT

Avant d'intégrer le capteur dans votre système domotique, vous pouvez vérifier que les messages arrivent bien sur le broker :

```bash
mosquitto_sub -h <IP_BROKER> -p 1883 -u <USER> -P <PASSWORD> -t "powersensor/power" -v
```

Vous devriez voir apparaître des lignes de la forme :

```text
powersensor/power 1150
```

---

## OpenHAB (3.x / 4.x)

### 1. Configuration du Thing MQTT (`things/powersensor.things`)

```xtend
Bridge mqtt:broker:mosquitto "Mosquitto Broker" [ host="192.168.1.100", port=1883, username="YOUR_MQTT_USER", password="YOUR_MQTT_PASSWORD" ] {
    Thing topic powersensor "Capteur de puissance ESP32" {
        Channels:
            Type number : power "Puissance apparente" [ stateTopic="powersensor/power", unit="VA" ]
    }
}
```

### 2. Configuration de l'Item (`items/powersensor.items`)

```xtend
Number:Power PowerSensor_ApparentPower "Puissance mesurée [%.0f VA]" <energy> { channel="mqtt:topic:mosquitto:powersensor:power" }
```

*(Si vous préférez l'afficher comme une estimation en watts pour une charge résistive, vous pouvez utiliser `unit="W"`.)*

---

## Home Assistant

Dans `configuration.yaml` (section `mqtt:`) :

```yaml
mqtt:
  sensor:
    - name: "Puissance ESP32"
      unique_id: "power_meter_esp32_apparent_power"
      state_topic: "powersensor/power"
      unit_of_measurement: "VA"
      device_class: apparent_power
      state_class: measurement
      value_template: "{{ value | int(0) }}"
```

> [!NOTE]
> Comme le montage ne mesure pas la tension ni le déphasage ($\cos \varphi$), la grandeur mesurée est une **puissance apparente** (`VA`). Voir la section sur cette limite dans [README.md](README.md#limite-importante--absence-de-prise-en-compte-du-déphasage-cos-φ).
