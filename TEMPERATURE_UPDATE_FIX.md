# Fix: Floor Screen Temperature Updates

## Problem
Die Raumtemperaturen auf den Floor-Screens (UG, EG, OG, DG) wurden nicht aktualisiert, 
obwohl die Funktion `update_floor_screens()` existiert.

## Root Cause
In `ui/layout.yml` wurde der `interval:1s` Timer mit einer Bedingung versehen:
```yaml
if (lv_screen_active() == id(page_dashboard).obj && id(display_backlight).current_values.is_on())
    dash::slow_tick();
```

Das bedeutet: `slow_tick()` wurde **nur aufgerufen, wenn die Dashboard-Seite aktiv war**.

Da `update_floor_screens()` innerhalb von `slow_tick()` liegt, wurden die Floor-Screens 
nur aktualisiert, wenn man gerade auf Seite 1 war.

## Lösung
Die Bedingung entfernen, damit `slow_tick()` auf **ALLEN** Seiten aufgerufen wird:

### Datei: `ui/layout.yml` (Zeilen 149-159)

**Vorher:**
```yaml
interval:
  - interval: 33ms
    then:
      - lambda: |-
          if (lv_screen_active() == id(page_dashboard).obj && id(display_backlight).current_values.is_on())
            dash::tick();
  - interval: 1s
    then:
      - lambda: dash::slow_tick();
```

**Nachher:**
```yaml
interval:
  - interval: 33ms
    then:
      - lambda: |-
          if (lv_screen_active() == id(page_dashboard).obj && id(display_backlight).current_values.is_on())
            dash::tick();
  # Texte, Ringe, Sonne, Hinweis, Tagesverlauf, FPS, Floor-Bildschirme
  # wird auf ALLEN Seiten aufgerufen, damit Raumtemperaturen aktualisiert werden
  - interval: 1s
    then:
      - lambda: dash::slow_tick();
```

## Effekte
✅ `update_floor_screens()` wird jetzt jede Sekunde aufgerufen, egal welche Seite aktiv ist
✅ Raumtemperaturen auf Floor-Screens aktualisieren sich kontinuierlich
✅ IST- und SOLL-Werte der einzelnen Räume werden live aktualisiert

## Weitere Information
Die Funktion `update_floor_screens()` in `ui/scene.h` (ab Zeile ~1909):
- Liest aktuelle Sensor-Daten aus der Home Assistant Integration
- Aktualisiert die Text-Labels für IST- und SOLL-Temperatur
- Färbt die Arc-Gauges je nach Temperatur

Sie wurde bereits aufgerufen, aber eben nur alle paar Sekunden wenn man auf Seite 1 war.
Jetzt wird sie zuverlässig alle 1s aufgerufen, unabhängig von der aktiven Seite.
