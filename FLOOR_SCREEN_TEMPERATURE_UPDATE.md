# Floor-Screen Temperature Display Implementation

## Problem
Die Raumtemperaturen (IST und SOLL) wurden auf den Floor-Screens nur mit 0.0° angezeigt, obwohl die Sensoren in Home Assistant korrekt funktionieren.

## Root Cause Analysis

### Datenpfad
```
Home Assistant (entity_id: climate.xxx)
    ↓ homeassistant.yml (Sensor-Definition mit platform: homeassistant)
    ↓ ui/bindings.yml (on_value Lambda: dash::in.climate_xxx_ist = x)
    ↓ ui/scene.h (in.climate_xxx_ist Variable in Inputs struct)
    ↓ build_floor_screen() (statische Labels beim Aufbau)
    ✗ PROBLEM: Nur einmalig beim Aufbau gelesen, nicht aktualisiert!
```

### Das Problem im Detail
Die ursprüngliche `build_floor_screen()` Funktion (Zeilen 1017-1027):
```cpp
// IST und SOLL (werden später in update Funktion aktualisiert)
char buf[32];
snprintf(buf, sizeof buf, "%.1f°", nz(*r.ist));
label(p, font.f12, FG, 200, y, 50, LV_TEXT_ALIGN_CENTER, buf);

snprintf(buf, sizeof buf, "%.1f°", nz(*r.soll));
label(p, font.f12, FG, 260, y, 50, LV_TEXT_ALIGN_CENTER, buf);
```

**Problem:** 
- Die Werte werden aus den Pointern gelesen, aber nur **einmal beim Aufbau der Seite**
- Die Labels zeigen diese statischen Werte an
- Wenn neue Sensordaten ankommen (via `on_value` in bindings.yml), werden die `dash::in.climate_xxx_ist`/`soll` Variablen aktualisiert
- Aber die angezeigten Labels werden **nicht** aktualisiert!

## Lösung: Dynamische Label-Updates

### 1. UI-Struktur erweitert (scene.h, Zeilen 377-381)
```cpp
// Floor-Screens (Seite 4-7): Raumtemperaturen (IST und SOLL)
// Struktur: floor_room_ist[floor][room], floor_room_soll[floor][room]
lv_obj_t *floor_room_ist[4][4];       // 4 Floors × 4 Räume (max), IST-Werte
lv_obj_t *floor_room_soll[4][4];      // 4 Floors × 4 Räume (max), SOLL-Werte
```

Speichert Verweise auf die Label-Objekte für spätere Updates.

### 2. build_floor_screen() angepasst (Zeilen 1021-1027)
```cpp
// IST und SOLL Labels speichern für dynamische Updates
ui.floor_room_ist[floor][i] = label(p, font.f12, FG, 200, y, 50, LV_TEXT_ALIGN_CENTER, "");
ui.floor_room_soll[floor][i] = label(p, font.f12, FG, 260, y, 50, LV_TEXT_ALIGN_CENTER, "");
```

**Änderungen:**
- Leere Labels erstellen (keine initialen Werte)
- Verweise in der UI-Struktur speichern
- Restliche Slots auf nullptr setzen

### 3. Neue Update-Funktion: `update_floor_screens()` (Zeilen 1750-1793)
```cpp
inline void update_floor_screens() {
  struct FloorRoomData {
    int floor;
    int room;
    float *ist;
    float *soll;
  };
  
  FloorRoomData rooms[] = {
    // UG (4 Räume)
    {0, 0, &in.climate_ug_bad_ist, &in.climate_ug_bad_soll},
    {0, 1, &in.climate_ug_basteln_ist, &in.climate_ug_basteln_soll},
    // ... weitere 9 Räume
  };
  
  char buf[32];
  for (const auto &r : rooms) {
    if (ui.floor_room_ist[r.floor][r.room]) {
      snprintf(buf, sizeof buf, "%.1f°", nz(*r.ist));
      set_text(ui.floor_room_ist[r.floor][r.room], buf);  // Label aktualisieren!
    }
    if (ui.floor_room_soll[r.floor][r.room]) {
      snprintf(buf, sizeof buf, "%.1f°", nz(*r.soll));
      set_text(ui.floor_room_soll[r.floor][r.room], buf); // Label aktualisieren!
    }
  }
}
```

**Wie es funktioniert:**
- Definiert eine Map aller 11 Räume mit ihren Daten
- **Wichtig:** `set_text()` nur aufrufen, wenn der Text sich **ändert** (siehe set_text() Implementierung in Zeile 177-179)
- Verhindert unnötige LVGL-Neuzeichnungen

### 4. Integration in `slow_tick()` (Zeile 1813)
```cpp
inline void slow_tick() {
  // ... andere Updates ...
  update_floor_screens();  // ← Hier! Wird jede Sekunde aufgerufen
  shown.bat_slow += (nz(in.bat) - shown.bat_slow) * 0.02f;
  // ...
}
```

Die `slow_tick()` Funktion wird jede Sekunde aufgerufen (siehe layout.yml Interval), daher werden die Temperaturwerte auch jede Sekunde aktualisiert.

## Datenpfad (Korrigiert)
```
Home Assistant (climate.ug_bad_hm_ug_bad)
    ↓
homeassistant.yml (id: climate_ug_bad_ist, attribute: current_temperature)
    ↓
ui/bindings.yml (on_value: dash::in.climate_ug_bad_ist = x)
    ↓
ui/scene.h → Inputs struct:
    float climate_ug_bad_ist = NAN;
    float climate_ug_bad_soll = NAN;
    ↓
ui/scene.h → build_floor_screen() [Einmalig beim Aufbau]:
    ui.floor_room_ist[0][0] = label(..., "");  // Leeres Label
    ↓
ui/scene.h → slow_tick() [Jede Sekunde]:
    update_floor_screens()
        ↓
    for (const auto &r : rooms) {
        snprintf(buf, "%.1f°", nz(*r.ist));  // Aktueller Wert aus in.climate_ug_bad_ist
        set_text(ui.floor_room_ist[0][0], buf);  // Label aktualisieren!
    }
    ↓
Display: "23.5°" angezeigt
```

## Raum-Zuordnung

```
UG (4 Räume):
  [0] = Bad           → climate_ug_bad_ist/soll
  [1] = Basteln       → climate_ug_basteln_ist/soll
  [2] = Gäste         → climate_ug_gaste_ist/soll
  [3] = Schlafen      → climate_ug_schlafen_ist/soll

EG (2 Räume):
  [0] = Wohnen        → climate_eg_wohnen_ist/soll
  [1] = WC            → climate_eg_wc_ist/soll

OG (4 Räume):
  [0] = Ankleide      → climate_og_ankleide_ist/soll
  [1] = Bad           → climate_og_bad_ist/soll
  [2] = Büro          → climate_og_buro_ist/soll
  [3] = Schlafen      → climate_og_schlafen_ist/soll

DG (1 Raum):
  [0] = Beratung      → climate_dg_beratung_ist/soll
```

## Performance-Optimierung

Die `set_text()` Funktion (Zeile 177-179):
```cpp
inline void set_text(lv_obj_t *l, const char *t) {
  if (l && strcmp(lv_label_get_text(l), t) != 0)
    lv_label_set_text(l, t);  // Nur wenn Text sich ändert!
}
```

Vergleicht den neuen Text mit dem aktuellen Text:
- Wenn gleich → nichts tun (LVGL zeichnet nicht neu)
- Wenn unterschiedlich → Label aktualisieren (LVGL zeichnet nur diesen Teil neu)

Dies ist **kritisch wichtig** für ein reibungsloses 30 FPS Display!

## Zusammenfassung der Änderungen

| Datei | Änderung | Zeilen |
|-------|----------|--------|
| ui/scene.h | UI-Struktur: `floor_room_ist/soll` hinzufügen | 377-381 |
| ui/scene.h | build_floor_screen(): Leere Labels + Speichern | 1021-1027 |
| ui/scene.h | Neue Funktion: `update_floor_screens()` | 1750-1793 |
| ui/scene.h | slow_tick(): `update_floor_screens()` aufrufen | 1813 |

## Nächste Schritte

1. ✅ Kompilierung erfolgreich
2. ✅ OTA-Upload durchgeführt
3. ⏳ Testen auf dem Device:
   - Floor-Screens zeigen korrekte IST/SOLL-Temperaturen an
   - Werte aktualisieren sich in Echtzeit (jede Sekunde)
4. 📋 Zukünftig: Farb-Codierung nach Temperatur-Abweichung (IST vs SOLL)
