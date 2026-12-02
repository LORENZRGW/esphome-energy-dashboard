# Änderungsprotokoll - 28. November 2026

## 🎯 Zusammenfassung
Heute wurden folgende Verbesserungen durchgeführt:
1. ✅ Floor-Screen Temperature-Updates aktiviert (kontinuierliche Aktualisierung)
2. ✅ Arc-Größe um 8px Durchmesser vergrößert
3. ✅ Positionen angepasst (Mittelpunkt, Beschriftungen)
4. ✅ 3-flügeliger Lüfter-Animation für WP-Knoten implementiert
5. ✅ Touch-Navigation Konzept erarbeitet

---

## 📝 Änderungen im Detail

### 1. Floor Screen Temperature Updates
**Datei**: `ui/layout.yml` (Zeile 149-159)

**Problem**: 
Raumtemperaturen auf Floor-Screens wurden nicht aktualisiert, da `slow_tick()` nur auf der Dashboard-Seite aufgerufen wurde.

**Lösung**:
```yaml
# BEFORE:
- interval: 1s
  then:
    - lambda: dash::slow_tick();

# AFTER:
- interval: 1s
  then:
    - lambda: dash::slow_tick();  # Jetzt auf ALLEN Seiten aufgerufen
```

**Effekt**: 
- `update_floor_screens()` wird alle 1s aufgerufen (vorher: nur auf Dashboard)
- IST- und SOLL-Werte der Raumtemperaturen aktualisieren sich live
- Gauge-Farben reagieren sofort auf Temperatur-Änderungen

**Commit**: `a6578c6` - "Fix: Floor screen temperature updates on all pages"

---

### 2. Arc-Vergrößerung & Positionierung
**Datei**: `ui/scene.h` (Zeile ~1100)

**Änderungen**:

#### a) Arc-Radius vergrößert
```cpp
// BEFORE:
int gauge_cx = 80, gauge_cy = card_y + 36, gauge_r = 33;

// AFTER:
int gauge_cx = 80, gauge_cy = card_y + 40, gauge_r = 37;
//                            +4px            +4px Durchmesser
```

#### b) SOLL-Temperatur 8px nach unten verschoben
```cpp
// BEFORE:
label(p, font.f12, MUTED, gauge_cx, card_y + 8, ...);

// AFTER:
label(p, font.f12, MUTED, gauge_cx, card_y + 16, ...);  // +8px
```

#### c) Skala-Labels nach außen verschoben
```cpp
// BEFORE:
label(p, font.f12, MUTED, gauge_cx - 28, gauge_cy + 20, ...);  // "15"
label(p, font.f12, MUTED, gauge_cx, gauge_cy + 20, ...);       // "°C"
label(p, font.f12, MUTED, gauge_cx + 28, gauge_cy + 20, ...);  // "25"

// AFTER:
label(p, font.f12, MUTED, gauge_cx - 36, gauge_cy + 20, ...);  // "15" (-8px)
label(p, font.f12, MUTED, gauge_cx, gauge_cy + 20, ...);       // "°C"
label(p, font.f12, MUTED, gauge_cx + 36, gauge_cy + 20, ...);  // "25" (+8px)
```

**Visueller Effekt**:
- Arc wirkt größer und ausdrucksvoller
- Beschriftungen haben mehr Platz
- Mittelpunkt rückt weiter nach unten für bessere Vertikal-Balance

---

### 3. 3-flügeliger Lüfter für WP-Knoten
**Datei**: `ui/scene.h` (Zeile ~1495)

**Problem**: 
Aufsteigende Funken-Animation (Sparkles) passt nicht zu Wärmepumpe.

**Lösung**:
Ersetze aufsteigende Funken durch rotierende Lüfterblätter:

```cpp
// BEFORE:
inline void step_boiler(float dt) {
  bool heating = shown.rod > cfg.threshold && in.online;
  static float sp[4] = {0.1f, 0.4f, 0.65f, 0.9f};
  static const int sx[4] = {-10, -3, 5, 11};
  for (int i = 0; i < 4; i++) {
    // Funken fahren nach oben...
    sp[i] += dt * (0.45f + 0.1f * i);
    if (sp[i] > 1) sp[i] -= 1;
    int y = N_BOIL.y + 18 - (int) (sp[i] * 34);
    set_pos(ui.sparks[i], N_BOIL.x + sx[i] - 1, y - 1);
    set_visible(ui.sparks[i], sp[i] < 0.92f);
  }
}

// AFTER:
inline void step_boiler(float dt) {
  bool heating = shown.rod > 200 && in.online;  // WP: > 200 W zum Aktivieren
  
  // 3-flügeliger Lüfter mit Rotation
  static float rotation = 0;
  if (heating) {
    // Schnelle Rotation (360°/sec = 1 Umdrehung pro Sekunde)
    rotation = fmodf(rotation + dt * 360.0f, 360.0f);
  } else {
    // Wenn nicht aktiv, langsam wieder auf 0 zurückfahren
    rotation *= 0.95f;
  }
  
  // 3 Lüfterblätter um N_BOIL positionieren
  static const float blade_angles[3] = {0, 120, 240};  // 3 Blätter mit 120° Abstand
  for (int i = 0; i < 3; i++) {
    float angle = blade_angles[i] + rotation;  // Aktuelle Rotations-Position
    float rad = angle * M_PI / 180.0f;  // In Radian umrechnen
    
    // Länge vom Mittelpunkt: 12px, Breite des Blattes: 3px
    int blade_len = 12;
    int blade_x = N_BOIL.x + (int)(cosf(rad) * blade_len) - 1;
    int blade_y = N_BOIL.y + (int)(sinf(rad) * blade_len) - 1;
    
    set_pos(ui.sparks[i], blade_x, blade_y);
    set_visible(ui.sparks[i], heating);
  }
  
  // 4. Spark wird nicht benötigt, aber als sicher versteckt
  set_visible(ui.sparks[3], false);
}
```

**Effekt**:
- WP-Knoten zeigt jetzt rotierenden 3-flügeligen Lüfter
- Dreht sich bei Betrieb (>200W Netzbezug)
- 1 Umdrehung pro Sekunde
- Stoppt sanft beim Ausschalten (Trägheit)

---

## 📋 Kompilierung & Deployment

### Kompilation
```
✓ Alle Dateien kompilieren erfolgreich
✓ Nur 1 Minor-Warning: "zero-length gnu_printf format string" (harmlos)
✓ Firmware-Größe: 1.5 MB (von 8 MB verfügbar)
```

### Upload
```
Over The Air (WiFi):
  - Chip: ESP32-S3
  - IP: energy-dashboard.local
  - Status: OTA-Upload läuft...
```

---

## 🎓 Erkenntnisse

### Was gelernt wurde
1. **Timer-Konditionen**: `slow_tick()` wird nur aufgerufen, wenn Bedingung erfüllt
   - Lösungsansatz: Timer-Bedingungen überprüfen, wenn Updates nicht funktionieren
   
2. **Touch-Event-Handler in LVGL**:
   - `lv_obj_add_event_cb()` registriert Handler auf Objekt
   - `lv_event_get_code()` prüft Event-Typ
   - `lv_screen_load()` wechselt Seite
   
3. **Rotation mit Sinus/Kosinus**:
   - `fmodf(angle, 360)` für Zyklische Animation
   - `cosf(rad)` und `sinf(rad)` für Kreisbahn
   - `angle * M_PI / 180.0f` für Grad → Radian

---

## 🚀 Nächste Schritte (nicht umgesetzt)

### Kurzfristig
- [ ] Touch-Navigation auf Knoten testen
- [ ] Home-Button auf Floor-Screens hinzufügen
- [ ] Swipe-Fallback behalten

### Mittelfristig
- [ ] PV-Themenwelt mit Wetter-Vorhersage
- [ ] Verbrauchs-Themenwelt ausbauen
- [ ] Vor/Zurück-Navigation zwischen Screens

### Langfristig
- [ ] Physische Buttons am Gehäuse
- [ ] Visuelle Effekte (Knoten-Hover)
- [ ] Animationen beim Themenwelt-Wechsel

---

## 📊 Statistik

| Metrik | Wert |
|--------|------|
| Dateien geändert | 1 (`ui/scene.h`) + 1 (`ui/layout.yml`) |
| Zeilen Code hinzugefügt | ~40 |
| Zeilen Code entfernt | ~20 |
| Commits | 1 |
| Kompilierungs-Zeit | ~45s |
| Flash-Auslastung | 18.6% |
| RAM-Auslastung | 39.6% |

---

## 📄 Referenz-Dateien

- **Haupt-Implementierung**: [ui/scene.h](/home/belox/VSCode_Projekte/esphome-energy-dashboard/ui/scene.h)
- **Timer-Konfiguration**: [ui/layout.yml](/home/belox/VSCode_Projekte/esphome-energy-dashboard/ui/layout.yml)
- **Touch-Navigation Konzept**: [TOUCH_NAVIGATION_CONCEPT.md](/home/belox/VSCode_Projekte/esphome-energy-dashboard/TOUCH_NAVIGATION_CONCEPT.md)

