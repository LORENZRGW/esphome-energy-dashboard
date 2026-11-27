# Temperaturdiagramm-Screen (Seite 3) - Koordinaten und Layout

## Bildschirmauflösung
- **Breite:** 480 px
- **Höhe:** 480 px

## Bereiche und ihre Positionen

### Titel
- **Text:** "Temperatur"
- **Position:** (22, 14)
- **Font:** f24b (fett)
- **Farbe:** FG (0xEEF2F5)

### Floor-Buttons (4×1 Reihe - quadratisch)
Vier abgerundete Buttons in einer Reihe. Größe 94×94 px mit 12px Abstände.

| Button | X | Y | Größe | Text |
|--------|---|---|-------|------|
| UG (Untergeschoss) | 22 | 58 | 94×94 | "UG" |
| EG (Erdgeschoss) | 128 | 58 | 94×94 | "EG" |
| OG (Obergeschoss) | 234 | 58 | 94×94 | "OG" |
| DG (Dachgeschoss) | 340 | 58 | 94×94 | "DG" |

**Style:**
- Background: DISC (0x080A0D)
- Border: 1px, MUTED (0x8693A0), opa 100
- Border-radius: 8px
- Text: f20b (fett), FG

### Control-Buttons (Zoom & Settings)
Vier Steuer-Buttons in einer Reihe, direkt unter den Floor-Buttons.

| Button | X | Y | Größe | Text | Funktion |
|--------|---|---|-------|------|----------|
| Minus | 22 | 164 | 50×36 | "-" | Zoom out (zukünftig) |
| Plus | 78 | 164 | 50×36 | "+" | Zoom in (zukünftig) |
| Settings | 134 | 164 | 50×36 | "⚙" | Settings (zukünftig) |
| Info | 190 | 164 | 50×36 | "?" | Info (zukünftig) |

**Style:**
- Background: FAINT (0x4A5562)
- Border: 1px, MUTED, opa 100
- Border-radius: 8px
- Text: f20b, FG

### Temperaturdiagramm
**Diagrammbereich-Koordinaten:**
```
TX0 = 50    (linke Kante)
TX1 = 452   (rechte Kante)
TY0 = 425   (untere Kante - Basislinie)
TY1 = 215   (obere Kante)
```

**Temperaturbereich:**
- T_MIN = -15°C
- T_MAX = 65°C
- **Spanne:** 80°C

**Höhe des Diagramms:** 425 - 215 = 210 Pixel

### Y-Achsen-Skala (15er-Schritte mit °C)
Die Skalawerte werden mit °C-Einheit direkt an der Y-Achse beschriftet.

| Temperatur | Pixel-Y | Beschriftung |
|------------|---------|--------------|
| -15°C | 425 | "-15°C" |
| 0°C | 362 | "0°C" (Cyan-Linie, 2px breit) |
| 15°C | 299 | "15°C" |
| 30°C | 236 | "30°C" |
| 45°C | 173 | "45°C" |
| 60°C | 110 | "60°C" |

**Y-Achse-Labels Position:**
- X: TX0 - 8 = 42 (rechts-ausgerichtet, 30px breit)
- Y: (temp_chart_y - 8) für jede Temperatur
- Font: f14, MUTED
- Alignment: LV_TEXT_ALIGN_RIGHT

**Raster-Linien:**
- 0°C: 2px breit, Cyan (0x00CCFF), opa 80 (hervorgehoben)
- Andere: 1px breit, Weiß (0xFFFFFF), opa 16

### X-Achsen-Zeit-Labels
Zeit-Labels für 36-Stunden-Bereich.

| Zeit | Slot | X-Pixel | Label |
|------|------|---------|-------|
| Start | 0 | 50 | "0h" |
| +9h | 36 | 150 | "9h" |
| +18h | 72 | 251 | "18h" |
| +27h | 108 | 352 | "27h" |
| +36h | 144 | 452 | "36h" |

**X-Achse-Labels Position:**
- Y: TY0 + 2 = 427 (direkt unter der Diagrammbasis)
- Font: f14, MUTED
- Alignment: LV_TEXT_ALIGN_CENTER
- Breite: 50px

### Temperaturkurven (6 Linien)
Sechs Temperaturlinien mit Farbcodierung. Jede Linie speichert bis zu 144 Datenpunkte (jeden 15 Minuten).

| Nummer | Bezeichnung | Farbe | Hex-Code | HA Entity | Einheit |
|--------|-------------|-------|----------|-----------|---------|
| 0 | Boiler | Orange | 0xFF6A2B | sensor.lohome_domestic_hot_water_0_tank_temperature | °C |
| 1 | WÄPU VL | Gelb | 0xFFD700 | sensor.lohome_circuit_0_current_flow_temperature | °C |
| 2 | Außen | Cyan | 0x33D6FF | sensor.lohome_outdoor_temperature | °C |
| 3 | UG Bad | Grün | 0x2EE6A6 | climate.bad_ug_hm_bad_ug (current_temperature) | °C |
| 4 | EG Wohnen | Rot | 0xFF3D3D | climate.eg_wohnen_hm_eg_wohnen (current_temperature) | °C |
| 5 | DG Beratung | Lila | 0xB57BFF | climate.beratung_dg_hm_beratung_dg (current_temperature) | °C |

**Linienstyle:**
- Dicke: 2 Pixel
- Opacity: LV_OPA_COVER

### Legende (unten)
Live-Temperaturwerte der aktuellen Messwerte mit Farbmarkierungen.

**Position und Layout:**
- Farbboxen Y: 455 (unter dem Diagramm)
- Text-Labels Y: 450 (Textbaseline)
- Zeilenabstand (X-Stepping): 78 Pixel
- Startposition X: 10

| Index | Label-Start-X | Farb-Box-X | Wert-Width |
|-------|---------------|-----------|-----------|
| 0 (Boiler) | 24 | 10 | 70px |
| 1 (WÄPU VL) | 102 | 88 | 70px |
| 2 (Außen) | 180 | 166 | 70px |
| 3 (UG Bad) | 258 | 244 | 70px |
| 4 (EG Wohnen) | 336 | 322 | 70px |
| 5 (DG Beratung) | 414 | 400 | 70px |

**Farb-Box (Indikator):**
- Position Y: 455
- Größe: 10×2 px

**Text-Label (Live-Werte):**
- Font: f12
- Farbe: MUTED
- Alignment: LV_TEXT_ALIGN_LEFT
- Format: "Boiler: 45°C" (wird dynamisch aktualisiert)

## Datenhistorie (Temperaturpuffer)

### TemperatureHistory Struktur
```cpp
struct TemperatureHistory {
  uint32_t day;              // Tageschlüssel
  int8_t boiler[144];        // Boiler-Temperatur (-50..100°C)
  int8_t waepu_vl[144];      // WÄRMEPUMPE VL (-50..100°C)
  int8_t outdoor[144];       // Außentemperatur (-50..100°C)
  int8_t ug_bad[144];        // UG Bad Ist-Temperatur
  int8_t eg_wohnen[144];     // EG Wohnen Ist-Temperatur
  int8_t dg_beratung[144];   // DG Beratung Ist-Temperatur
  uint8_t valid[144];        // Gültig-Flag (0 oder 1)
  uint8_t zoom;              // Zoom-Level (0=36h, 1=12h, 2=4h)
};
```

- **Speicherung:** ESPHome Preferences (NVS Flash)
- **Preference-Key:** 0x544D5048UL ("TMPH")
- **Sampling-Intervall:** 15 Minuten (144 Slots = 36 Stunden)
- **Auflösung:** ±1°C (int8_t)
- **Bereich:** -50°C bis +100°C

## Farben (globale Palette)
```cpp
constexpr uint32_t 
  BG = 0x0B0D10,       // Hintergrund (sehr dunkelblau)
  DISC = 0x080A0D,     // Button-Fläche (schwarz)
  FG = 0xEEF2F5,       // Vordergrund/Text (hellgrau)
  MUTED = 0x8693A0,    // Sekundär-Text (dunkelgrau)
  FAINT = 0x4A5562;    // Feine Linien (graubraun)
```

## Interaktive Elemente (zukünftig)
- **Floor-Buttons (UG/EG/OG/DG):** Sprungnavigation zu Etagen-spezifischen Raumtemperaturen
- **Zoom +/-:** Skalierung des Zeitbereichs (36h → 12h → 4h)
- **Settings (⚙):** Konfigurationsseite
- **Info (?):** Hilfeinformationen

---

**Letzte Änderung:** 27.11.2026
**Autor:** ESPHome Energy Dashboard Team
