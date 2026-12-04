# Projekt-Fortschritt: ESPHome Energy Dashboard

**Stand:** Freitag, 4. Dezember 2026, 09:44 CET

## Aktuelle Phase: Bedienlogik & Navigation

### ✅ Abgeschlossen

#### UI-Struktur
- **Page 1**: Dashboard (Energiefluss, Knoten)
- **Page 2**: Verbrauchsdiagramm (Tages-Trendlinie)
- **Page 3**: Temperaturdiagramm 36h (6 Sensoren)
- **Pages 4-7**: Etagen-Detailseiten (UG, EG, OG, DG) mit Gauge-Arcs pro Raum

#### Datenmodell
- `TemperatureHistory` Struktur mit 144-Sample Buffer (36h @ 15min)
- `Inputs` Struktur mit allen Climate-Sensoren (IST/SOLL pro Raum)
- Automatisches Sampling (`temp_hist_sample()`, `hist_sample()`)
- Persistierung via ESPHome Preferences

#### Event-Handler & Navigation
- **Knoten-Handler**: 
  - `pv_node_event_handler()` → PV-Themenwelt (TODO)
  - `home_node_event_handler()` → Page 2 (Verbrauch)
  - `wp_node_event_handler()` → Page 3 (Temperatur)
  
- **Button-Handler**: 
  - `back_btn_event_handler()` → Zurück
  - `back2_btn_event_handler()` → Rückwärts in Themenwelt
  - `next_btn_event_handler()` → Vorwärts in Themenwelt
  - `home_btn_event_handler()` → Zurück zum Dashboard

#### Bottom-Navigation
- 3 Buttons: ◄ Zurück | ⌂ Home | ► Weiter
- Auf allen Seiten 2-7 verfügbar
- `build_bottom_nav()` Integration in alle Seiten-Builder

#### Code-Organisation
- **Forward Declarations** (Zeile 60-67): Event-Handler & build_bottom_nav
- **Implementierungen** (nach `inline UI ui;` @ Zeile 423): Voller Zugriff auf `ui`
- **Helper-Funktionen** (Zeile 215-279): `arc()`, `create_gauge_arc()`, `rounded_btn()`

### ⚠️ In Progress / Noch nicht implementiert

- **PV-Themenwelt** (Screens 1-2): Wettervorhersage, PV-Info
- **Zusätzliche Screens**: Home-Themenwelt könnte Screen 2 (Einstellungen) haben
- **Visuelle Rückmeldung**: Aktive Button-Highlights, State-Indikatoren
- **Touch-Feedback**: Haptics, Sound-Effekte

### 🐛 Bekannte Probleme

- Nach Reset werden Menus nicht mehr sichtbar (braucht weitere Untersuchung)
- Enum-Zugriffe via `static_cast<dash::UI::Theme>(0)` - könnte eleganter sein
- Warning: Zero-length printf format string in `slow_tick()` (Zeile ~2292)

### 📋 Nächste Schritte

1. **Bedienlogik komplett testen**
   - Navigation durch alle Seiten
   - Button-Funktionalität überprüfen
   - State-Tracking (`active_theme`, `theme_screen`)

2. **PV-Themenwelt aufbauen** (optional)
   - Wettervorhersage anzeigen
   - Weitere PV-Statistiken

3. **Polish & Optimierung**
   - Visuelle Effekte verbessern
   - Performance-Checks
   - Error-Handling robuster machen

---

**Entwickler**: Claude Haiku 4.5  
**Dateiänderungen**: ui/scene.h (~2300 Zeilen)  
**Kompilierbar**: Ja ✅
