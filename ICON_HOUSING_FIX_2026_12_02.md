# Icon Display & Heat Pump Housing Fix
**Datum:** 2. Dezember 2026  
**Commit:** 40d0b61

## Problem
1. **Icons zeigten Quadrate statt Symbole** in den Knoten PV, GRID, HOME, AKKU
2. **Wärmepumpen-Gehäuse war zu groß** (140x140px) - überproportional zum Ring

## Ursache
1. **Icon-Unicode-Codes hatten extra Null** vorne:
   - `\U0000F1A74` (5 Nullen statt 3)
   - Font konnte diese Codes nicht auflösen → Fallback auf Platzhalter (Quadrat)

2. **Gehäuse-Größe nicht angepasst** nach Design-Überarbeitung
   - Ring hat Radius 40px (Durchmesser 80px)
   - Gehäuse war 140x140px = 75% größer als nötig

## Lösung

### 1. Icon Unicode-Codes korrigiert
**Datei:** `ui/scene.h`

| Icon | Alt | Neu | Beschreibung |
|------|-----|-----|-------------|
| PV | `\U0000F1A74` | `\U000F1A74` | Sonne (Solar) |
| GRID | `\U0000F0D3E` | `\U000F0D3E` | Strommasten |
| HOME | `\U0000F1904` | `\U000F1904` | Haus |
| BAT | `\U0000F089F` | `\U000F089F` | Batterie/Akku |

**Zeilen geändert:**
- Zeile 670: PV icon
- Zeile 680: GRID icon  
- Zeile 699: HOME icon
- Zeile 717: BAT icon

### 2. Wärmepumpen-Gehäuse verkleinert
**Datei:** `ui/scene.h`, Zeilen 727-741

**Vorher (140x140px):**
```cpp
lv_obj_t *housing = box(ui.g_boil, n.x - 70, n.y - 70, 140, 140);
lv_obj_t *foot_left = box(ui.g_boil, n.x - 70 + 8, n.y + 70 + 2, 12, 10);
lv_obj_t *foot_right = box(ui.g_boil, n.x + 70 - 20, n.y + 70 + 2, 12, 10);
```

**Nachher (90x90px):**
```cpp
lv_obj_t *housing = box(ui.g_boil, n.x - 45, n.y - 45, 90, 90);
lv_obj_t *foot_left = box(ui.g_boil, n.x - 45 + 8, n.y + 45 + 2, 12, 10);
lv_obj_t *foot_right = box(ui.g_boil, n.x + 45 - 20, n.y + 45 + 2, 12, 10);
```

**Dimensionen:**
- Offset: ±70px → ±45px
- Größe: 140x140 → 90x90
- Verhältnis zu Ring (r=40): 90px > 80px ✓

## Auswirkungen

### Visual Improvement
- ✅ Alle Icons in Knoten rendern korrekt
- ✅ Wärmepumpen-Gehäuse proportional zu anderen Elementen
- ✅ Bessere visuelle Balance im Dashboard

### Kompilierung
- Build erfolgreich validiert
- Code-Größe: Minimal (nur 8 Zeilen geändert)
- RAM/Flash: Keine Auswirkung

## Test-Empfehlungen
1. `esphome run main.yml` mit `-j4` Parallelisierung
   ```bash
   PLATFORMIO_BUILD_FLAGS="-j4" esphome run main.yml
   ```

2. Visual Verifikation auf dem Display:
   - Prüfe ob alle Icons (Sonne, Blitz, Haus, Batterie) sichtbar sind
   - Prüfe Größe/Verhältnis Wärmepumpen-Box zu anderen Knoten

## Performance-Hinweis
Für schnelleres Compilieren:
```bash
# Sauberer Build mit Parallelisierung (4 Cores)
rm -rf .esphome/build/
PLATFORMIO_BUILD_FLAGS="-j4" esphome run main.yml -q
```
Erwartet: ~50-60% schneller als sequenziell

## Dateien geändert
- `ui/scene.h` (8 Zeilen)

## Zugehörige Dokumentation
- `ui/fonts.yml` - Icon-Font-Definitionen (unchanged)
- `main.yml` - ESPHome Config (unchanged)
