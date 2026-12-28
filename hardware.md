# Matériel (Hardware)

Cette page décrit les composants utilisés, le schéma d'adaptation du signal pour l'entrée analogique de l'ESP32 et les relevés effectués à l'oscilloscope.

---

## Liste des composants

| Composant | Rôle | Ordre de prix |
| --- | --- | --- |
| **ESP32** (ex. DevKit v1) | Acquisition analogique, calcul $I_{\text{rms}}$, Wi-Fi, MQTT, OTA, WebSerial | < 10 € |
| **Capteur SCT-013-030** (30 A / 1 V) | Pince ampèremétrique non invasive délivrant une tension proportionnelle au courant | ~ 10 € |
| **2 × résistances 10 kΩ** | Pont diviseur de tension pour créer une masse virtuelle à ~1,65 V | < 0,10 € |
| **1 × condensateur 10 µF** | Découplage de la masse virtuelle | < 0,10 € |
| **Adaptateur secteur (optionnel)** | Permet de séparer phase et neutre pour y passer facilement la pince | — |

> [!WARNING]
> **Sécurité secteur (230 V)** : ne jamais dénuder un câble sous tension. La pince SCT-013 doit entourer **un seul conducteur** (phase **ou** neutre), jamais le câble complet contenant les deux fils (leurs champs magnétiques s'annuleraient).

> [!IMPORTANT]
> **Variante du capteur** : ce projet utilise un capteur **SCT-013-030 (30 A / 1 V)**, correspondant à `#define AVRATIO 30` dans [`codeESP32/PowerSensor/PowerUI.h`](codeESP32/PowerSensor/PowerUI.h). Si vous utilisez un autre modèle (ex. 10 A / 1 V ou 50 A / 1 V), adaptez `AVRATIO` en conséquence.

---

## Capteur de courant SCT-013-030

La version **SCT-013-030** délivre une tension alternative proportionnelle au courant traversant la pince, avec un rapport de **1 V pour 30 A**.

Un adaptateur secteur a été réalisé afin de pouvoir brancher facilement n'importe quelle charge et passer la pince autour d'un seul fil :

![Adaptateur pour pince ampèremétrique](images/current-sensor-adapter.jpg)

### Relevé à la sortie directe du capteur

Sur un radiateur d'appoint annoncé à 1600 W, la sortie directe du capteur présente une pseudo-sinusoïde à **50 Hz**, centrée autour de **0 V**, d'une amplitude d'environ **1 V crête-à-crête** (0,5 V crête) :

![Signal brut à l'oscilloscope](images/scope-full-power.jpg)

> Note : lors du test initial (schéma annoté `STC13-10` à l'époque), l'écart observé entre la puissance annoncée (1600 W) et l'estimation calculée (1150 W) n'a pas été investigué en détail. Lors du passage du radiateur en puissance réduite, la tension mesurée est divisée par deux, ce qui confirme la proportionnalité de la mesure. Avec un capteur **SCT-013-030** (30 A/V), une sinusoïde pure de 1 V crête-à-crête correspond à une tension efficace $V_{\text{rms}} = \frac{0{,}5}{\sqrt{2}} \approx 0{,}354\text{ V}$, soit $I_{\text{rms}} \approx 10{,}6\text{ A}$.

---

## Circuit d'adaptation vers l'ESP32 (masse virtuelle)

L'entrée analogique (ADC) de l'ESP32 accepte une tension comprise entre **0 V et 3,3 V**. Or la sortie du SCT-013 est centrée autour de **0 V** et devient donc négative pendant une demi-alternance.

Pour rendre le signal entièrement positif sans écrêtage ni risque pour l'ADC, on décale sa composante continue (offset) à **1,65 V** (la moitié de 3,3 V) à l'aide d'un pont diviseur et d'un condensateur de découplage :

- Deux résistances de **10 kΩ** entre `3.3V` et `GND` forment une masse virtuelle à ~1,65 V.
- Un condensateur de **10 µF** entre cette masse virtuelle et `GND` stabilise la référence en alternatif.
- Une borne du capteur SCT-013 est reliée à la masse virtuelle.
- L'autre borne du capteur est reliée à l'entrée analogique **`GPIO 34`** (`ANALOGIN` dans `PowerUI.h`).

![Schéma du circuit de polarisation](images/rectifier-schematics.svg)

---

## Câblage vers l'ESP32

| Signal | Broche ESP32 |
| --- | --- |
| Alimentation du pont diviseur | `3V3` |
| Masse commune | `GND` |
| Sortie signal décalé (SCT-013) | `GPIO 34` (ADC1_CH6, entrée seule) |

> [!TIP]
> Le **GPIO 34** appartient à **ADC1**, ce qui est recommandé sur ESP32 : **ADC2** ne peut pas être utilisé simultanément avec le Wi-Fi.

---

## Signal final après polarisation

Après ajout du pont diviseur et du condensateur de découplage, on obtient toujours une pseudo-sinusoïde de **1 V crête-à-crête**, mais désormais centrée autour de **~1,6 V**, parfaitement dans la plage de mesure `0–3,3 V` de l'ESP32 :

![Signal polarisé à l'oscilloscope](images/scope-with-rectifier.jpg)
