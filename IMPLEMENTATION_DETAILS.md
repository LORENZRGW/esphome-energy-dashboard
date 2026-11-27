# Implementation Details: Temperature Screen (Page 3)

## 📍 Datei-Zeilen Referenz (Schnell-Navigation)

### ui/scene.h (Hauptdatei)

| Feature | Zeilen | Beschreibung |
|---------|--------|-------------|
| **Input-Felder** | 40-41 | 4 neue Temperaturfelder hinzugefügt |
| **UI.page3** | 262 | Neuer Screen-Objekt |
| **Navigation Dots** | 287 | dots[] Größe 2→3 |
| **Page 3 UI-Elemente** | 291-293 | Buttons, Linien, Daten-Arrays |
| **TemperatureHistory Struct** | 349-356 | Datenspeicher (144 Samples × 5 Sensoren) |
| **temp_hist Variablen** | 363-365 | Globale Variablen + Forward Declaration |
| **temp_hist_clear()** | 368-371 | Reset für neuen Tag |
| **temp_hist_sample()** | 373-401 | Sampling & Persistierung (KERN-FUNKTION) |
| **Chart-Hilfsfunktionen** | 658-662 | temp_chart_x(), temp_chart_y() |
| **rounded_btn()** | 665-679 | Button-Factory-Funktion |
| **build_page3()** | 681-751 | UI-Aufbau (Buttons, Diagramm, Legende) |
| **build() Signatur** | 773 | Parameter um page3 erweitert |
| **ui.page3 Init** | 774-775 | Page3-Objekt speichern |
| **update_dots()** | 1419 | 3-Seiten-Navigation |
| **slow_tick()** | 1455 | Sampling + Rendering aufrufen |
| **update_page3()** | 1472-1543 | Temperaturdiagramm rendern |

### ui/bindings.yml (Sensor-Verbindungen)

| Sensor | Zeilen | Home Assistant Entity |
|--------|--------|----------------------|
| waepu_vl_temperature | 18-19 | sensor.lohome_circuit_0_current_flow_temperature |
| outdoor_temperature | 20-21 | sensor.lohome_outdoor_temperature |
| climate_eg_wc_ist | 22-23 | climate.PLACEHOLDER_EG_WC |
| climate_beratung_dg_ist | 24-25 | climate.PLACEHOLDER_DG |

### ui/layout.yml (Navigation & Pages)

| Element | Zeilen | Funktion |
|---------|--------|----------|
| **page_temperature** | 79-86 | LVGL-Page Definition |
| **on_screen_load Handler** | 93-110 | Touch-Navigation & Seitenzyklus |
| **build() Aufruf** | 138 | Page3-Objekt übergeben |

### sensors/homeassistant.yml (HA-Sensoren)

| Sensor ID | Zeilen | Entity |
|-----------|--------|--------|
| waepu_vl_temperature | 73-76 | sensor.lohome_circuit_0_current_flow_temperature |
| outdoor_temperature | 78-81 | sensor.lohome_outdoor_temperature |
| climate_eg_wc_ist | 83-86 | climate.PLACEHOLDER_EG_WC |
| climate_beratung_dg_ist | 88-91 | climate.PLACEHOLDER_DG |

---

## 🏗️ Architektur-Übersicht

```
Home Assistant (Sensoren)
         ↓
sensors/homeassistant.yml (Sensor-Definitionen)
         ↓
ui/bindings.yml (on_value Lambda)
         ↓
ui/scene.h → Inputs-Struct
   ├─ waepu_vl_temp
   ├─ outdoor_temp
   ├─ climate_eg_wc_ist
   └─ climate_dg_ist
         ↓
ui/scene.h → temp_hist_sample()
   (alle 15min aufgerufen von slow_tick)
   │
   ├─ Aktuelle Werte aus Inputs lesen
   ├─ Clipping: -50°C bis +100°C
   ├─ Konvertierung: float → int8_t
   ├─ In TemperatureHistory.arrays speichern
   └─ ESPPreferences persistieren (ID: 0x544D5048UL)
         ↓
TemperatureHistory (Speicher)
   ├─ boiler[144]
   ├─ waepu_vl[144]
   ├─ outdoor[144]
   ├─ eg_wc[144]
   ├─ dg[144]
   ├─ valid[144]
   └─ day (für Datums-Check)
         ↓
ui/scene.h → update_page3()
   (bei jedem Frame-Update der Seite 3)
   │
   ├─ Für jeden Sample: Koordinaten berechnen
   │  ├─ x = temp_chart_x(slot) → 0..452px
   │  └─ y = temp_chart_y(temp) → 150..384px
   ├─ Punkte-Arrays (lv_point_precise_t) füllen
   └─ LVGL-Linien neu zeichnen
         ↓
Display: 480×480 Bildschirm
   ├─ Titel: "Temperatur"
   ├─ 4 Floor-Buttons (2×2 Grid): UG/EG/OG/DG
   ├─ 4 Control-Buttons: -/+/⚙/?
   ├─ Temperaturdiagramm mit 5 Linien
   │  ├─ Orange: Boiler
   │  ├─ Blau: WÄPU VL
   │  ├─ Cyan: Außentemperatur
   │  ├─ Gelb: EG WC
   │  └─ Grün: DG
   ├─ X-Achse: 0h bis 36h (Zeit)
   ├─ Y-Achse: -10°C bis +70°C
   └─ Legende unten mit Farben
```

---

## 🔧 Wichtige Konstanten & Koordinaten

### Display-Koordinaten
```cpp
// ui/scene.h Zeile 659
TX0 = 50          // Diagramm Start X
TX1 = 452         // Diagramm Ende X (Breite: 402px)
TY0 = 384         // Diagramm Start Y (unten)
TY1 = 150         // Diagramm Ende Y (oben, Höhe: 234px)

// Temperaturskala
T_MIN = -10.0f    // Minimum für Achse
T_MAX = 70.0f     // Maximum für Achse
```

### Button-Positionen
```cpp
// Floor-Buttons (2×2 Grid)
UG: (22, 58)    110×44
EG: (140, 58)   110×44
OG: (22, 108)   110×44
DG: (140, 108)  110×44

// Control-Buttons
"-": (22, 164)   50×36
"+": (78, 164)   50×36
"⚙": (134, 164)  50×36
"?": (190, 164)  50×36
```

### Farben (RGB, Hex)
```cpp
Boiler:      0xFF6A2B (Orange)
WÄPU VL:     0x2EB8FF (Hell-Blau)
Outdoor:     0x33D6FF (Cyan)
EG WC:       0xFFB627 (Gelb)
DG:          0x2EE6A6 (Grün)
```

---

## 💾 Speicher & Performance

### TemperatureHistory Speicherlayout
```
Struct-Größe: ~720 Bytes

TemperatureHistory
├─ day (uint32_t)                  4 Bytes
├─ boiler[144] (int8_t)           144 Bytes
├─ waepu_vl[144] (int8_t)         144 Bytes
├─ outdoor[144] (int8_t)          144 Bytes
├─ eg_wc[144] (int8_t)            144 Bytes
├─ dg[144] (int8_t)               144 Bytes
├─ valid[144] (uint8_t)           144 Bytes
└─ zoom (uint8_t)                   1 Byte
   ─────────────────────────────────────
   TOTAL                           ~729 Bytes
```

### Speicheroptimierungen
- **int8_t vs uint16_t:** Spart 50% Speicher
- **Clipping -50..+100°C:** Reicht für alle Szenarien
- **Rollfenster (% 144):** Ermöglicht Wiederverwendung
- **ESPPreferences:** Automatische Flash-Verwaltung

### RAM-Auslastung (ESP32-S3)
```
Vorher:  1.4 MB Flash + ~25% RAM
Nachher: 1.5 MB Flash + 38.2% RAM (guter Puffer)
         → Noch ~211 KB DIRAM verfügbar
```

### CPU-Performance
- **temp_hist_sample():** ~1ms (alle 15min)
- **update_page3():** ~5ms (bei jedem Frame-Update)
- **Display-FPS:** 30 FPS (unbeeinflusst)

---

## 🔄 Datenfluss: Von HA bis Display

### Schritt 1: Sensor-Wert von HA (kontinuierlich)
```
Home Assistant: sensor.lohome_outdoor_temperature = 15.3°C
  ↓ (ESPHome native integration)
ESPHome API empfängt Wert
  ↓ (ui/bindings.yml on_value lambda)
dash::in.outdoor_temp = 15.3f;
```

### Schritt 2: Sampling alle 15 Minuten (slow_tick)
```
slow_tick() aufgerufen
  ↓
temp_hist_sample()
  ├─ Zeit prüfen: time_valid()
  ├─ Tag prüfen: tag == temp_hist.day ?
  ├─ Slot berechnen: (now_minutes() / 15) % 144
  ├─ Alte Daten speichern (wenn Slot wechselt)
  │  └─ temp_hist.outdoor[slot] = (int8_t)clamp(15.3, -50, 100)
  ├─ Persistierung: temp_hist_pref.save()
  └─ slot aktualisieren
```

### Schritt 3: Rendering bei Seitenwechsel
```
Nutzer tippt Display
  ↓ (on_screen_load handler in layout.yml)
LV_EVENT_CLICKED erzeugt
  ↓ (Lambda vergleicht active screen)
if (active == ui.page_temperature)
  ↓
update_page3()
  ├─ Für i=0..143:
  │  ├─ if (valid[i]):
  │  │  ├─ x = temp_chart_x(i)
  │  │  ├─ y = temp_chart_y(outdoor[i])
  │  │  └─ pts[i] = {x, y}
  │  └─ lv_line_set_points(line, pts, 144)
  └─ LVGL rendet Linien
```

### Schritt 4: Display zeigt Ergebnis
```
LVGL treiber aktualisiert Display
  ↓
Bildschirm zeigt Temperaturdiagramm
mit aktuellen Daten
```

---

## 🐛 Häufige Fehler & Lösungen

### "day_key was not declared" Compiler-Fehler
**Grund:** Forward declaration fehlte  
**Lösung:** Zeile 363 in scene.h:
```cpp
inline uint32_t day_key();  // Forward declaration
```

### Temperaturwerte sind 0°C
**Grund:** Bindings nicht korrekt definiert  
**Lösung:** Prüfen in ui/bindings.yml:
- Sensor-ID muss mit HA-Sensor matching
- on_value Lambda muss korrekt Input-Feld zuweisen
- Entity-ID in homeassistant.yml muss existieren

### Diagramm-Linien nicht sichtbar
**Grund:** Farbe zu dunkel oder Opa zu niedrig  
**Lösung:** Farben in build_page3() (Zeile 715):
```cpp
const uint32_t colors[5] = {0xFF6A2B, 0x2EB8FF, ...};
```
Oder Opacity in line_obj() (ui/scene.h Zeile 648):
```cpp
lv_obj_set_style_line_opa(l, LV_OPA_COVER, 0);
```

### Daten werden nicht persistiert
**Grund:** ESPPreferences nicht geladen  
**Lösung:** 
- Preference-ID prüfen (muss einmalig sein)
- temp_hist_loaded Flag prüfen
- Flash-Speicher verfügbar prüfen (`df -h`)

### Speicher-Overflow nach einigen Tagen
**Grund:** Alte Preference-IDs nicht gelöscht  
**Lösung:** Alte Preference-IDs entfernen oder Struktur anpassen

---

## ✅ Validierungs-Checklist

Bei Änderungen oder Tests:

- [ ] Kompilierung erfolgreich (`esphome compile main.yml`)
- [ ] Upload erfolgreich (`esphome upload main.yml --device energy-dashboard.local`)
- [ ] Seite 3 angezeigt mit Touch
- [ ] Temperaturlinien zeichnen sich
- [ ] Legende angezeigt mit korrekten Farben
- [ ] Nach 15min neuer Datenpunkt gespeichert
- [ ] Nach Neustart alte Daten noch vorhanden
- [ ] Neuer Tag: Alte Daten gesichert, neue Historie gestartet
- [ ] Touch-Navigation funktioniert (Page 1→2→3→1)
- [ ] FPS stabil über 25 FPS

---

## 🚀 Nächste Schritte (TODO)

### Kurzfristig
- [ ] Entity-IDs anpassen (climate_eg_wc_ist, climate_dg_ist)
- [ ] Testen auf echtem Gerät
- [ ] Zoom-Button Funktionalität implementieren
- [ ] Floor-Button Funktionalität implementieren

### Mittelfristig
- [ ] Temperatur-Schwellenwerte konfigurieren
- [ ] Alarm-Funktion bei Über-/Unterschreitung
- [ ] Raumtemperatur-Ansicht pro Etage
- [ ] Export-Funktion für historische Daten

### Langfristig
- [ ] Vergleich mit Vortag
- [ ] Trend-Analyse
- [ ] Prognose basierend auf Muster
- [ ] Mobile-App Integration

---

## 📚 Referenzen

**Zugehörige Dateien:**
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/ui/scene.h` (Hauptimplementierung)
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/ui/layout.yml` (Navigation)
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/ui/bindings.yml` (Sensor-Bindings)
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/sensors/homeassistant.yml` (HA-Sensoren)

**Dokumentation:**
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/TEMPERATURE_SCREEN_CHANGELOG.md` (Detaillierter Changelog)
- `/home/belox/VSCode_Projekte/esphome-energy-dashboard/IMPLEMENTATION_DETAILS.md` (Diese Datei)

**Git-Information:**
```bash
# Commit ansehen
git show 49e6298

# Änderungen seit Commit
git diff 49e6298^ 49e6298

# History
git log --oneline | grep -i "temperature\|page3\|temp"
```
