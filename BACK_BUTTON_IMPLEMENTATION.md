# Back-Button und Floor-Screen Navigation Implementation

## Zusammenfassung
Diese Änderungen implementieren die Funktionalität der Floor-Screens (UG, EG, OG, DG) mit einem funktionierenden Back-Button, der zum Temperature-Screen zurücknavigiert. Die Implementierung nutzt globale Event-Handler, da LVGL keine Lambdas mit Captures akzeptiert.

## Änderungen in `ui/scene.h`

### 1. Include-Datei hinzugefügt
- **Zeile 14**: `#include <cstdint>` für `intptr_t`-Typ zur Speicherung von ganzzahligen Werten als void*

### 2. Globale Event-Handler Funktionen (Zeilen 30-67)

#### Globale Objekt-Referenzen (Zeilen 30-39)
```cpp
static int g_floor_button_index = -1;
lv_obj_t *g_page_floor_ug_obj = nullptr;
lv_obj_t *g_page_floor_eg_obj = nullptr;
lv_obj_t *g_page_floor_og_obj = nullptr;
lv_obj_t *g_page_floor_dg_obj = nullptr;
lv_obj_t *g_page_temperature_obj = nullptr;
```

Diese Variablen speichern Verweise auf die Seiten-Objekte, da Event-Handler als C-Funktionszeiger arbeiten müssen (nicht als Lambdas mit Captures).

#### `floor_btn_event_handler()` (Zeilen 41-67)
Diese Funktion wird aufgerufen, wenn ein Floor-Button geklickt wird:
- Prüft auf `LV_EVENT_RELEASED` oder `LV_EVENT_CLICKED`
- Extrahiert den Floor-Index (0-3) aus der `user_data` des Events
- Navigiert zur entsprechenden Floor-Screen (UG/EG/OG/DG)

#### `back_btn_event_handler()` (Zeilen 69-80)
Diese Funktion wird aufgerufen, wenn der Back-Button geklickt wird:
- Prüft auf Click/Released Events
- Navigiert zurück zum Temperature-Screen (page3)

### 3. `build_page3()` Funktion (Zeilen 877-889)
- **Zeile 887**: Event-Handler für Floor-Buttons registriert
  - Verwendet `floor_btn_event_handler` als globale Funktion
  - Übergibt Floor-Index (0, 1, 2, 3) als `user_data` über `(void*)(intptr_t)i`

### 4. Neue Funktion `build_floor_screen()` (Zeilen 948-1032)
Diese Funktion baut die Floor-Screens auf:

**Struktur:**
- **Titel**: Floor-Name (UG/EG/OG/DG) oben links
- **Back-Button**: "← Zurück" oben rechts (Position: 410, 14, Größe: 50×36)
- **Tabellen-Header**: "Raum", "IST", "SOLL"
- **Raum-Einträge**: Dynamische Liste der Räume mit IST/SOLL-Temperaturen

**Raum-Zuordnung:**
```
UG (4 Räume):   Bad, Basteln, Gäste, Schlafen
EG (2 Räume):   Wohnen, WC
OG (4 Räume):   Ankleide, Bad, Büro, Schlafen
DG (1 Raum):    Beratung
```

**Back-Button-Handler (Zeile 963):**
```cpp
lv_obj_add_event_cb(back_btn, back_btn_event_handler, LV_EVENT_RELEASED, nullptr);
```

### 5. `build()` Funktion Erweiterung (Zeilen 1140-1145)
Am Anfang der `build()` Funktion werden die globalen Referenzen gesetzt:
```cpp
g_page_temperature_obj = page3;
g_page_floor_ug_obj = page_ug;
g_page_floor_eg_obj = page_eg;
g_page_floor_og_obj = page_og;
g_page_floor_dg_obj = page_dg;
```

Dies ermöglicht den Event-Handlern, die Seiten-Navigation durchzuführen.

## Änderungen in `ui/layout.yml`

### 1. Floor-Screens hinzugefügt (Zeilen 86-111)
```yaml
- id: page_floor_ug     # Untergeschoss
- id: page_floor_eg     # Erdgeschoss
- id: page_floor_og     # Obergeschoss
- id: page_floor_dg     # Dachgeschoss
```

Jede Seite hat:
- Eindeutige ID für LVGL-Referenzen
- Hintergrundfarbe: 0x0B0D10 (dunkles Grau wie andere Screens)
- Leere Widget-Platzhalter

### 2. Touch-Handler entfernt (Zeilen 118-170 gelöscht)
Der alte Touch-Handler wurde entfernt, da die Button-Navigation jetzt über explizite Event-Callback funktioniert (nicht über Koordinaten-Parsing).

### 3. `build()` Aufruf erweitert (Zeilen 148-149)
```yaml
dash::build(id(page_dashboard).obj, id(page_today).obj, id(page_temperature).obj,
            id(page_floor_ug).obj, id(page_floor_eg).obj, id(page_floor_og).obj, id(page_floor_dg).obj);
```

## Warum globale Event-Handler?

LVGL erlaubt nur C-Funktionszeiger als Event-Handler, nicht C++ Lambdas mit Captures. Der frühere Versuch:
```cpp
lv_obj_add_event_cb(button, [i](lv_event_t *e) { ... }, LV_EVENT_RELEASED, nullptr);
```
führte zu Kompilierungsfehler: "cannot convert lambda to function pointer".

Lösung:
1. Globale Funktionen ohne Captures
2. Globale Variablen für Seiten-Referenzen
3. `user_data` Parameter nutzen, um Kontext (z.B. Floor-Index) zu übergeben

## Navigation Flow

```
Temperature-Screen (page3)
    ↓ (Click auf UG/EG/OG/DG Button)
    ↓ → floor_btn_event_handler() aufgerufen
    ↓ → user_data = Floor-Index (0-3)
Floor-Screen (page_floor_ug/eg/og/dg)
    ↓ (Click auf "← Zurück" Button)
    ↓ → back_btn_event_handler() aufgerufen
    ↓
Temperature-Screen (page3)
```

## Nächste Schritte

1. ✅ Kompilierung erfolgreich
2. ✅ OTA-Upload durchgeführt
3. ⏳ Testen auf dem Device:
   - Floor-Button Klicks funktionieren → zu Floor-Screen navigiert
   - Back-Button funktioniert → zurück zu Temperature-Screen
   - Raumtemperaturen werden korrekt angezeigt
4. 📋 Zukünftig: Dynamische Temperatur-Updates in Floor-Screens implementieren
