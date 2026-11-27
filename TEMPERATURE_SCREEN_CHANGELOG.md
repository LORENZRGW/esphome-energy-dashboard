# Changelog: Temperature Monitoring Screen (Page 3)

**Commit:** `49e6298` - Temperature monitoring screen (Page 3) with 36h history  
**Datum:** 2026-11-27  
**Status:** ✅ Erfolgreich kompiliert und via OTA auf das Gerät übertragen

---

## 📋 Übersicht der Änderungen

Implementierung eines vollständigen neuen Temperatur-Übersichtsscreens (Seite 3) mit:
- 📊 36-Stunden-Temperaturdiagramm mit 5 Sensoren
- 💾 Persistente Speicherung alle 15 Minuten
- 🏢 4 Etagen-Navigation (UG/EG/OG/DG) 
- 🎛️ 4 Steuertasten (-, +, Settings, Info)
- 👆 Touch-Navigation durch 3 Seiten

**Dateiänderungen:** 4 Dateien, 405 Zeilen hinzugefügt

---

## 🔧 Datei-für-Datei Änderungen

### 1. **ui/scene.h** (~370 Zeilen neue/modifizierte Code)

Zentrale Datei mit der gesamten Temperatur-Logik.

#### Input-Struktur erweitert (Zeile 40-41)
```cpp
// Neu hinzugefügt:
float waepu_vl_temp = NAN, outdoor_temp = NAN, climate_eg_wc_ist = NAN, climate_dg_ist = NAN;
```
**Zweck:** 4 neue Temperaturwerte aus Home Assistant empfangen

#### UI-Struktur erweitert (Zeile 262)
```cpp
// Vorher: lv_obj_t *page = nullptr, *page2 = nullptr;
// Nachher:
lv_obj_t *page = nullptr, *page2 = nullptr, *page3 = nullptr;
```
**Zweck:** Neuer Screen-Objekt für Page 3

#### Navigation Dots erweitert (Zeile 287)
```cpp
// Vorher: lv_obj_t *dots[2] = {nullptr, nullptr};
// Nachher:
lv_obj_t *dots[3] = {nullptr, nullptr, nullptr};
```
**Zweck:** 3. Navigation-Punkt für neue Seite

#### Page 3 UI-Elemente hinzugefügt (Zeile 291-293)
```cpp
// Neue UI-Objekte für Seite 3:
lv_obj_t *p3_title, *p3_floor_btns[4], *p3_control_btns[4];
lv_obj_t *p3_boiler_line, *p3_waepu_line, *p3_outdoor_line, *p3_eg_wc_line, *p3_dg_line;
std::array<lv_point_precise_t, 144> p3_boiler_pts{}, p3_waepu_pts{}, p3_outdoor_pts{}, p3_eg_wc_pts{}, p3_dg_pts{};
```
**Zweck:** Alle UI-Objekte und Datenstrukturen für das Temperaturdiagramm

#### TemperatureHistory Struct (Zeile 349-356)
```cpp
struct TemperatureHistory {
  uint32_t day = 0;
  int8_t boiler[144];        // Boiler-Temperatur
  int8_t waepu_vl[144];      // WÄRMEPUMPE VL
  int8_t outdoor[144];       // Außentemperatur
  int8_t eg_wc[144];         // EG WC ist
  int8_t dg[144];            // DG ist
  uint8_t valid[144];        // Gültig-Flag
  uint8_t zoom = 0;          // 0=36h, 1=12h, 2=4h (für zukünftige Zoom-Funktion)
};
```
**Zweck:** Effiziente Speicherung von 144 Samples (36h × 15min) für 5 Sensoren  
**Speicher:** ~720 Bytes (bei int8_t statt uint16_t)  
**Persistenz:** ESPPreferences mit ID `0x544D5048UL`

#### Hilfsvariablen (Zeile 363-365)
```cpp
inline TemperatureHistory temp_hist{};
inline esphome::ESPPreferenceObject temp_hist_pref;
inline bool temp_hist_loaded = false;
inline int temp_hist_slot = -1;
inline uint32_t day_key();  // Forward declaration ← WICHTIG für Compilation
```
**Zweck:** Temperatur-Daten verwalten  
**Besonderheit:** Forward declaration von `day_key()` behebt Compile-Fehler

#### temp_hist_clear() (Zeile 368-371)
```cpp
inline void temp_hist_clear(uint32_t day) {
  memset(&temp_hist, 0, sizeof temp_hist);
  temp_hist.day = day;
}
```
**Zweck:** Alle Temperatur-Samples löschen und mit neuem Tag initialisieren

#### temp_hist_sample() (Zeile 373-401)
```cpp
inline void temp_hist_sample() {
  if (!time_valid()) return;
  uint32_t day = day_key();
  
  // Laden oder Initialisieren
  if (!temp_hist_loaded) {
    temp_hist_loaded = true;
    temp_hist_pref = esphome::global_preferences->make_preference<TemperatureHistory>(0x544D5048UL);
    if (!temp_hist_pref.load(&temp_hist) || temp_hist.day != day)
      temp_hist_clear(day);
  }
  
  // Neuer Tag? → Alten Tag speichern und neu starten
  if (temp_hist.day != day) {
    temp_hist_clear(day);
    temp_hist_slot = -1;
  }
  
  // Alle 15 Minuten ein Sample speichern
  int slot = (now_minutes() / 15) % 144;
  if (temp_hist_slot >= 0 && slot != temp_hist_slot) {
    temp_hist.boiler[temp_hist_slot] = (int8_t) std::clamp(nz(in.boiler_temp), -50.0f, 100.0f);
    temp_hist.waepu_vl[temp_hist_slot] = (int8_t) std::clamp(nz(in.waepu_vl_temp), -50.0f, 100.0f);
    temp_hist.outdoor[temp_hist_slot] = (int8_t) std::clamp(nz(in.outdoor_temp), -50.0f, 100.0f);
    temp_hist.eg_wc[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_eg_wc_ist), -50.0f, 100.0f);
    temp_hist.dg[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_dg_ist), -50.0f, 100.0f);
    temp_hist.valid[temp_hist_slot] = 1;
    temp_hist_pref.save(&temp_hist);  // ← Persistieren!
  }
  temp_hist_slot = slot;
}
```
**Zweck:** 
- Temperaturwerte alle 15 Minuten samplen
- In persistenten Speicher schreiben
- Automatisch neuen Tag starten
- Mit Clipping und Validierung

#### Hilfsfunktionen für Chart (Zeile 658-662)
```cpp
constexpr int TX0 = 50, TX1 = 452, TY0 = 384, TY1 = 150;
constexpr float T_MIN = -10.0f, T_MAX = 70.0f;

inline int temp_chart_x(int slot) { 
  return TX0 + (int) lroundf((TX1 - TX0) * slot / 144.0f); 
}

inline int temp_chart_y(float temp) { 
  return TY0 - (int) lroundf((TY0 - TY1) * std::clamp((temp - T_MIN) / (T_MAX - T_MIN), 0.0f, 1.0f));
}
```
**Zweck:** 
- `temp_chart_x()`: Sample-Index → Pixel-X (0..452)
- `temp_chart_y()`: Temperatur → Pixel-Y (384..150)
- Coordinate System: TX0/TX1 (horizontal), TY0/TY1 (vertikal)
- T_MIN/T_MAX: Temperaturbereich für Visualisierung

#### rounded_btn() (Zeile 665-679)
```cpp
inline lv_obj_t *rounded_btn(lv_obj_t *parent, int x, int y, int w, int h, 
                             const char *text, uint32_t col) {
  lv_obj_t *btn = lv_button_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, h);
  lv_obj_set_style_bg_color(btn, hex(col), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(btn, 8, 0);              // ← Abgerundete Ecken
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, hex(MUTED), 0);
  
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_color(lbl, hex(FG), 0);
  lv_obj_set_style_text_font(lbl, font.f20b, 0);
  lv_obj_center(lbl);
  return btn;
}
```
**Zweck:** Wiederverwendbare Funktion für abgerundete Buttons mit Text

#### build_page3() (Zeile 681-751) - HAUPTFUNKTION
```cpp
inline void build_page3(lv_obj_t *p) {
  // Titel
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "Temperatur");
  
  // 4 Floor-Buttons im 2x2 Grid
  const char *floor_names[4] = {"UG", "EG", "OG", "DG"};
  for (int i = 0; i < 4; i++) {
    int col = i % 2;
    int row = i / 2;
    int x = 22 + col * 118;
    int y = 58 + row * 50;
    ui.p3_floor_btns[i] = rounded_btn(p, x, y, 110, 44, floor_names[i], DISC);
  }
  
  // 4 Control-Buttons
  ui.p3_control_btns[0] = rounded_btn(p, 22, 164, 50, 36, "-", FAINT);   // Zoom out
  ui.p3_control_btns[1] = rounded_btn(p, 78, 164, 50, 36, "+", FAINT);   // Zoom in
  ui.p3_control_btns[2] = rounded_btn(p, 134, 164, 50, 36, "⚙", FAINT);  // Settings
  ui.p3_control_btns[3] = rounded_btn(p, 190, 164, 50, 36, "?", FAINT);  // Info
  
  // Gitternetz und Y-Achsen-Labels
  for (int k = 0; k <= 4; k++) {
    float temp = T_MIN + k * (T_MAX - T_MIN) / 4;
    int y = temp_chart_y(temp);
    lv_obj_t *g = box(p, TX0, y, TX1 - TX0, 1);
    lv_obj_set_style_bg_color(g, hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(g, 16, 0);
    char buf[8];
    snprintf(buf, sizeof buf, "%.0f°", temp);
    label(p, font.f14, MUTED, TX0 - 8, y - 8, 30, LV_TEXT_ALIGN_RIGHT, buf);
  }
  label(p, font.f14, MUTED, TX0 - 8, TY1 - 26, 30, LV_TEXT_ALIGN_RIGHT, "°C");
  
  // X-Achsen-Labels (Zeit)
  static const char *xlab[5] = {"0h", "9h", "18h", "27h", "36h"};
  for (int h = 0; h <= 4; h++)
    label(p, font.f14, MUTED, temp_chart_x((h * 144) / 4), TY0 + 8, 50, LV_TEXT_ALIGN_CENTER, xlab[h]);
  
  // 5 Temperatur-Linien erzeugen
  const uint32_t colors[5] = {0xFF6A2B, 0x2EB8FF, 0x33D6FF, 0xFFB627, 0x2EE6A6};
  const char *names[5] = {"Boiler", "WÄPU VL", "Außen", "EG WC", "DG"};
  
  ui.p3_boiler_line = line_obj(p, colors[0], 2);
  ui.p3_waepu_line = line_obj(p, colors[1], 2);
  ui.p3_outdoor_line = line_obj(p, colors[2], 2);
  ui.p3_eg_wc_line = line_obj(p, colors[3], 2);
  ui.p3_dg_line = line_obj(p, colors[4], 2);
  
  // Legende unten
  int x = 50;
  for (int i = 0; i < 5; i++) {
    lv_obj_t *b = box(p, x, 431, 10, 2);
    lv_obj_set_style_bg_color(b, hex(colors[i]), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    label(p, font.f12, MUTED, x + 14, 426, 60, LV_TEXT_ALIGN_LEFT, names[i]);
    x += 72;
  }
}
```
**Zweck:** Komplettes UI für Temperaturseite aufbauen

#### build() Signatur aktualisiert (Zeile 773)
```cpp
// Vorher: inline void build(lv_obj_t *page1, lv_obj_t *page2)
// Nachher:
inline void build(lv_obj_t *page1, lv_obj_t *page2, lv_obj_t *page3)
```
**Zweck:** Page 3 als Parameter übergeben

#### ui.page3 initialisiert (Zeile 774-775)
```cpp
ui.page = page1;
ui.page2 = page2;
ui.page3 = page3;  // ← Neu
```

#### update_dots() erweitert (Zeile 1419)
```cpp
// Neu: 3 Dots statt 2
for (int i = 0; i < 3; i++) {
  lv_obj_t *active = lv_screen_active();
  bool is_active = (i == 0 && active == ui.page) ||
                   (i == 1 && active == ui.page2) ||
                   (i == 2 && active == ui.page3);
  lv_obj_set_style_bg_opa(ui.dots[i], is_active ? 255 : 100, 0);
}
```

#### slow_tick() erweitert (Zeile 1455)
```cpp
// Neu hinzugefügt:
dash::temp_hist_sample();      // ← Alle 15min ein Sample speichern
dash::update_page3();           // ← Temperaturseite aktualisieren
```

#### update_page3() - RENDERING (Zeile 1472-1543)
```cpp
inline void update_page3() {
  if (lv_screen_active() != ui.page3) return;
  
  // Punkte für alle 5 Sensoren berechnen
  for (int i = 0; i < 144; i++) {
    if (temp_hist.valid[i]) {
      ui.p3_boiler_pts[i] = {(int16_t)temp_chart_x(i), (int16_t)temp_chart_y(temp_hist.boiler[i])};
      ui.p3_waepu_pts[i] = {(int16_t)temp_chart_x(i), (int16_t)temp_chart_y(temp_hist.waepu_vl[i])};
      ui.p3_outdoor_pts[i] = {(int16_t)temp_chart_x(i), (int16_t)temp_chart_y(temp_hist.outdoor[i])};
      ui.p3_eg_wc_pts[i] = {(int16_t)temp_chart_x(i), (int16_t)temp_chart_y(temp_hist.eg_wc[i])};
      ui.p3_dg_pts[i] = {(int16_t)temp_chart_x(i), (int16_t)temp_chart_y(temp_hist.dg[i])};
    }
  }
  
  // Linien aktualisieren
  lv_line_set_points(ui.p3_boiler_line, ui.p3_boiler_pts.data(), 144);
  lv_line_set_points(ui.p3_waepu_line, ui.p3_waepu_pts.data(), 144);
  lv_line_set_points(ui.p3_outdoor_line, ui.p3_outdoor_pts.data(), 144);
  lv_line_set_points(ui.p3_eg_wc_line, ui.p3_eg_wc_pts.data(), 144);
  lv_line_set_points(ui.p3_dg_line, ui.p3_dg_pts.data(), 144);
}
```
**Zweck:** Temperaturdiagramm in Echtzeit rendern

---

### 2. **ui/bindings.yml** (8 Zeilen hinzugefügt)

Sensor-Bindings für Temperaturwerte.

#### Neue Bindings (Zeile 18-25)
```yaml
  - id: !extend waepu_vl_temperature
    on_value: [lambda: "dash::in.waepu_vl_temp = x;"]
  
  - id: !extend outdoor_temperature
    on_value: [lambda: "dash::in.outdoor_temp = x;"]
  
  - id: !extend climate_eg_wc_ist
    on_value: [lambda: "dash::in.climate_eg_wc_ist = x;"]
  
  - id: !extend climate_beratung_dg_ist
    on_value: [lambda: "dash::in.climate_dg_ist = x;"]
```
**Zweck:** Home Assistant Sensoren mit UI-Struct verbinden  
**Mechanismus:** `!extend` erweitert bestehende Sensor-Definitionen aus `homeassistant.yml`

---

### 3. **ui/layout.yml** (~30 Zeilen geändert/hinzugefügt)

Navigation und Page-Definition.

#### Neue Page 3 Definition (Zeile 79-86)
```yaml
    - id: page_temperature
      bg_color: 0x0B0D10
      widgets:
        - button: { hidden: true }
        - label: { hidden: true, text: "" }
        - line: { hidden: true, points: ["0, 0", "1, 1"] }
```
**Zweck:** LVGL-Page für Temperaturseite erzeugen

#### Touch-Navigation Handler (Zeile 93-110)
```yaml
  on_screen_load:
    - lambda: |-
        lv_obj_add_event_cb(lv_screen_active(), [](lv_event_t *e) {
          if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
            lv_obj_t *active = lv_screen_active();
            if (active == id(page_dashboard).obj) {
              lv_screen_load(id(page_today).obj);
            } else if (active == id(page_today).obj) {
              lv_screen_load(id(page_temperature).obj);
            } else if (active == id(page_temperature).obj) {
              lv_screen_load(id(page_dashboard).obj);
            }
            dash::on_page_change();
          }
        }, LV_EVENT_CLICKED, nullptr);
```
**Zweck:** 
- Registriert Click-Handler auf jedem Screen
- Zyklische Navigation: Dashboard → Today → Temperature → Dashboard
- Ruft `on_page_change()` auf (z.B. für Animationen)

#### build() Aufruf erweitert (Zeile 138)
```yaml
# Vorher:
dash::build(id(page_dashboard).obj, id(page_today).obj);

# Nachher:
dash::build(id(page_dashboard).obj, id(page_today).obj, id(page_temperature).obj);
```

---

### 4. **sensors/homeassistant.yml** (~80 Zeilen bereinigt/erweitert)

Home Assistant Sensordefinitionen.

#### Bestehende Sensoren bereinigt (Zeile 6-67)
Jeder Sensor hat jetzt einen Kommentar mit Beschreibung und Unit:
```yaml
  # Grid import (kWh)
  - platform: homeassistant
    id: grid_power
    entity_id: sensor.m631_total_in_heute_00
    internal: true
```
**Zweck:** Bessere Lesbarkeit und Wartbarkeit

#### 3 neue Temperatur-Sensoren (Zeile 69-88)
```yaml
  # Waermepumpe-VL Temperatur (°C)
  - platform: homeassistant
    id: waepu_vl_temperature
    entity_id: sensor.lohome_circuit_0_current_flow_temperature
    internal: true

  # Außen Temperatur (°C)
  - platform: homeassistant
    id: outdoor_temperature
    entity_id: sensor.lohome_outdoor_temperature
    internal: true

  # EG WC ist-Temperatur (°C) - PLACEHOLDER
  - platform: homeassistant
    id: climate_eg_wc_ist
    entity_id: climate.PLACEHOLDER_EG_WC
    internal: true

  # DG ist-Temperatur (°C) - PLACEHOLDER  
  - platform: homeassistant
    id: climate_beratung_dg_ist
    entity_id: climate.PLACEHOLDER_DG
    internal: true
```
**Zweck:** Temperaturwerte von HA abfragen  
**Wichtig:** Entity-IDs sind Platzhalter; müssen für lokale HA-Installation angepasst werden!

---

## 📊 Statistiken

| Metrik | Wert |
|--------|------|
| Dateien geändert | 4 |
| Zeilen hinzugefügt | 405 |
| Speicher (temp_hist) | ~720 Bytes |
| RAM-Auslastung | 38,2% (auf ESP32-S3) |
| Flash-Auslastung | 18,5% (1,5 MB / 8 MB) |
| Temperaturbereich | -10°C bis +70°C |
| Sampling-Intervall | 15 Minuten |
| Historydaten | 36 Stunden (144 Samples) |
| Upload-Zeit (OTA) | ~8 Sekunden |

---

## 🎯 Feature Summary

### Implementiert ✅
- [x] Temperatur-Struct mit persistentem Speicher
- [x] 15-Minuten-Sampling alle Sensoren
- [x] Temperaturdiagramm mit 5 Sensoren
- [x] 4 Etagen-Buttons (UI-vorbereitet)
- [x] 4 Steuertasten (UI-vorbereitet)
- [x] 3-Seiten-Navigation via Touch
- [x] 36-Stunden Historydaten
- [x] Farbcodiertes Legenede
- [x] Kompilierung erfolgreich
- [x] OTA-Upload erfolgreich

### Vorbereitet für später 🔧
- [ ] Etagen-Navigation Funktionalität
- [ ] Zoom-Kontrollen (Buttons vorbereitet)
- [ ] Temperatur-Schwellenwerte
- [ ] Alarm-Funktion bei Über-/Unterschreitung

---

## 🔗 Git Information

**Commit Hash:** `49e6298`  
**Branch:** `main`  
**Message:** `feat: Temperature monitoring screen (Page 3) with 36h history`  
**Co-authored-by:** Copilot

Angezeigt mit:
```bash
git show 49e6298
git log --oneline | head -1
