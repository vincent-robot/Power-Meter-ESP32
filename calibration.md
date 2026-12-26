# Procédure d'étalonnage (calibration)

Cette procédure permet de vérifier et d'ajuster le facteur `AVRATIO` dans [`codeESP32/PowerSensor/PowerUI.h`](codeESP32/PowerSensor/PowerUI.h) afin d'obtenir une mesure fiable.

---

## Matériel recommandé

- Une **charge purement résistive** de puissance connue (radiateur simple sans moteur, bouilloire, lampe halogène).
  - Sur ce type de charge, $\cos(\varphi) \approx 1$, donc la puissance apparente ($S$) est très proche de la puissance active ($P$).
- Un **wattmètre de prise** de référence (optionnel mais recommandé pour connaître la puissance réelle exacte).
- L'accès au **moniteur série** (`115200` bauds) ou à **WebSerial** (`http://<IP_ESP32>/webserial`).

---

## Étapes

1. **Vérifier le capteur utilisé**
   - `SCT-013-010` (10 A / 1 V) → point de départ `AVRATIO = 10`
   - `SCT-013-030` (30 A / 1 V) → point de départ `AVRATIO = 30`
   - `SCT-013-050` (50 A / 1 V) → point de départ `AVRATIO = 50`

2. **Mesure à vide (bruit de fond)**
   - Débrancher toute charge.
   - Relever la valeur affichée après quelques cycles (le filtre d'offset DC `offsetI` met quelques secondes à converger).
   - Cette valeur résiduelle correspond au bruit de l'ADC de l'ESP32 et de l'alimentation.

3. **Mesure en charge**
   - Brancher la charge résistive.
   - Passer la pince autour d'**un seul conducteur** (phase ou neutre).
   - Relever :
     - la puissance de référence $P_{\text{ref}}$ (wattmètre ou plaque signalétique) ;
     - la puissance moyenne affichée par l'ESP32 $P_{\text{mes}}$.

4. **Calculer le nouveau `AVRATIO`**

   $$\text{AVRATIO}_{\text{nouveau}} = \text{AVRATIO}_{\text{actuel}} \times \frac{P_{\text{ref}}}{P_{\text{mes}}}$$

   Exemple : si `AVRATIO` vaut `30`, que $P_{\text{ref}} = 1000\text{ W}$ et que l'ESP32 affiche $P_{\text{mes}} = 3000\text{ VA}$ :

   $$\text{AVRATIO}_{\text{nouveau}} = 30 \times \frac{1000}{3000} = 10$$

5. **Mettre à jour et valider**
   - Modifier `#define AVRATIO ...` dans [`codeESP32/PowerSensor/PowerUI.h`](codeESP32/PowerSensor/PowerUI.h).
   - Si votre tension réseau locale diffère sensiblement de 230 V, ajuster également `#define VOLTAGE ...`.
   - Recompiler, téléverser et vérifier avec au moins deux niveaux de puissance (ex. position 1 et position 2 du radiateur).

---

## Piste d'évolution : mesure de la puissance active réelle

Pour mesurer correctement les charges inductives ou capacitives ($\cos\varphi < 1$), il faudrait :

1. Ajouter un petit transformateur **AC-AC** (ex. 230 V / 9 V) relié via un pont diviseur à une seconde broche **ADC1** de l'ESP32 (ex. `GPIO 35`).
2. Échantillonner simultanément la tension $u_k$ et le courant $i_k$ dans `PowerUI::calcVI`.
3. Calculer la puissance active moyenne :

   $$P = \frac{1}{N} \sum_{k=1}^{N} u_k \cdot i_k$$

   ainsi que la puissance apparente $S = U_{\text{rms}} \cdot I_{\text{rms}}$ et le facteur de puissance $\cos\varphi = P / S$.
