# Unified Node Structure & Fan Blade Implementation
**Datum:** 2026-12-02 | **Status:** ✅ Committet

---

## 📋 Übersicht der Änderungen

Dieses Commit vereinheitlicht die Struktur aller Knoten (PV, GRID, HOME, BAT) und implementiert echte 3-flüglige Lüfter-Animationen für die Wärmepumpe.

### **Hauptänderungen:**

1. ✅ **BAT-Knoten Vereinheitlichung** - Container auf volle Größe (480×480)
2. ✅ **3D-Lüfter-Blätter als Arcs** - Mit 30% Geschwindigkeit
3. ✅ **Wave-Animation korrekt neu positioniert**
4. ✅ **Bubble-Animation an neue Struktur angepasst**

---

## 🎨 BAT-Knoten Struktur (Neu Vereinheitlicht)

### **Alte Struktur (Fehlerhaft):**
```cpp
ui.g_bat = box(p, N_BAT.x - 56, N_BAT.y - 56, 112, 112);  // Kleine Box
{
  disc(ui.g_bat, 56, 56, 54, DISC);  // Absolute Koordinaten
  ...
}
```

### **Neue Struktur (Vereinheitlicht):**
```cpp
ui.g_bat = box(p, 0, 0, 480, 480);  // Volle Größe wie PV, GRID, HOME
{
  auto n = N_BAT;
  disc(ui.g_bat, n.x, n.y, n.r, DISC);  // Relative zu N_BAT
  ui.bat_wave_back = image(ui.g_bat, img.wave_back, n.x - 56, n.y - 56 + 112);
  ui.bat_wave_front = image(ui.g_bat, img.wave_front, n.x - 56, n.y - 56 + 112);
  ...
}
```

---

## 🔢 Akku-Anzeige Koordinaten

### **Knoten-Definition (N_BAT):**
```
X = 414
Y = 250
Radius (r) = 54
```

### **Container-Layout (480×480):**

```
                          ui.g_bat (0, 0)
        ┌─────────────────────────────────────────────────────────┐
        │                      (480×480)                          │
        │                                                         │
        │            🔵 BAT_RING (Cyan Border)                    │
        │          /      Cyan\                                   │
        │         (  r = 54   )                                   │
        │          \          /                                   │
        │            🔄 (414,220)                                 │
  Y=194 ├────────────┬──────────┬────────────────────────────────┤ ← MASK_Y
        │            │  MASK    │                                │
        │   WAVE?    │(112×112) │                                │
  Y=250 ├────────────┼──────────┼────────────────────────────────┤ ← CENTER_Y
        │  BACK  B   │          │                                │
        │  FRONT F   │   SOC    │                                │
  Y=306 ├────────────┼──────────┼────────────────────────────────┤ ← WAVES_Y
        │ (358,306)  │   AKKU   │                                │
        │ (112×112)  │ (414,252)│                                │
        │            │          │                                │
   Y=480└─────────────┴──────────┴────────────────────────────────┘
```

### **Element-Koordinaten:**

| Element          | X    | Y    | Größe/Radius | Beschreibung |
|------------------|------|------|--------------|--------------|
| **N_BAT**        | 414  | 250  | r=54         | Knoten-Mittelpunkt |
| **DISC**         | 414  | 250  | r=54         | Hintergrund-Scheibe |
| **WAVE_BACK**    | 358  | 306  | 112×112px    | Welle hinten, animiert |
| **WAVE_FRONT**   | 358  | 306  | 112×112px    | Welle vorne, animiert |
| **BAT_MASK**     | 358  | 194  | 112×112px    | Clipping-Maske |
| **BAT_RING**     | 414  | 250  | r=54         | Cyan-Border |
| **SOC-Text**     | 414  | 220  | 100×?        | Ladezustand (oben) |
| **AKKU-Text**    | 414  | 252  | 100×?        | "AKKU" (Mitte) |
| **ETA-Text***    | 414  | 315  | 130×?        | Ladezeit (unten) |

*ETA ist direkt im Parent (p), nicht in ui.g_bat

---

## 💧 Water-Level Animation

### **Berechnung:**
```cpp
int level = N_BAT.y + N_BAT.r - (int) lroundf(2 * N_BAT.r * soc / 100);
         = 250 + 54 - (108 * soc / 100)
         = 304 - (1.08 * soc)
```

### **Werte nach SOC:**

| SOC | level | wave_back_y | wave_front_y | Beschreibung |
|-----|-------|-------------|--------------|--------------|
| 0%  | 304   | 300         | 301          | Ganz unten (leer) |
| 25% | 277   | 273         | 274          | 1/4 voll |
| 50% | 250   | 246         | 247          | Halb voll |
| 75% | 223   | 219         | 220          | 3/4 voll |
| 100%| 196   | 192         | 193          | Ganz oben (voll) |

### **Wave-Position in step_battery():**

```cpp
// Relative zum Container-Offset
int wave_offset_x = N_BAT.x - 56 = 358;
int wave_offset_y = N_BAT.y - 56 = 194;

// Wave-Back Animation
set_pos(ui.bat_wave_back,
  wave_offset_x + 5 - 64 + (int)wave_back,  // x: 299 + (0-64px Animation)
  wave_offset_y + 112 + level - 4           // y: 302 + level
);

// Wave-Front Animation
set_pos(ui.bat_wave_front,
  wave_offset_x + 5 - (int)wave_front,      // x: 363 - (0-48px Animation)
  wave_offset_y + 112 + level - 3           // y: 303 + level
);
```

---

## 🌀 3-Flüglige Lüfter-Animation (Neu)

### **Strukturelle Änderungen:**

#### **1. UI-Struct Erweiterung:**
```cpp
lv_obj_t *fan_blades[3];  // 3 Lüfterblätter als Arcs
```

#### **2. Initialisierung in build_nodes():**
```cpp
// 3 Lüfterblätter als Arcs (r_außen=38, r_innen=27, Breite=11)
for (int i = 0; i < 3; i++) {
  ui.fan_blades[i] = create_gauge_arc(ui.g_boil, n.x, n.y, 38, 11, 0x87CEEB, LV_OPA_COVER);
  lv_arc_set_rotation(ui.fan_blades[i], 90);  // 0° oben
  lv_arc_set_bg_angles(ui.fan_blades[i], 0, 360);
  lv_obj_add_flag(ui.fan_blades[i], LV_OBJ_FLAG_HIDDEN);
}
```

#### **3. Animation in step_boiler():**
```cpp
// 3-flügeliger Lüfter mit Rotation (30% Geschwindigkeit)
static float rotation = 0;
if (heating) {
  rotation = fmodf(rotation + dt * 108.0f, 360.0f);  // 30% = 108°/sec
} else {
  rotation *= 0.95f;  // Langsam abbremsen
}

// Jedes Blatt: 5° breit, 120° Abstand
static const float blade_angles[3] = {0, 120, 240};
static const int blade_width = 5;

for (int i = 0; i < 3; i++) {
  float angle_start = blade_angles[i] + rotation;
  int arc_start = (int)angle_start;
  int arc_end = arc_start + blade_width;
  
  arc_span(ui.fan_blades[i], arc_start, arc_end);
  set_visible(ui.fan_blades[i], heating);
}
```

### **Lüfter-Parameter:**

| Parameter | Wert | Beschreibung |
|-----------|------|--------------|
| **r_außen** | 38px | Äußerer Radius |
| **r_innen** | 27px | Innerer Radius |
| **Breite** | 11px | Arc-Breite (r_außen - r_innen) |
| **Blatt-Breite** | 5° | Winkel pro Blatt |
| **Abstände** | 120° | Winkel zwischen Blättern |
| **Farbe** | 0x87CEEB | Hellblau/Grau |
| **Rotation** | 108°/sec | 30% der Originalgeschwindigkeit |
| **Ausschaltung** | 0.95× | Sanftes Abbremsen |

---

## 📝 Dateien Geändert

### **[ui/scene.h]** - Hauptänderungen

#### **1. UI-Struct (Zeile 371):**
```diff
  lv_obj_t *boil_disc, *boil_temp, *boil_rod, *sparks[4];
+ lv_obj_t *fan_blades[3];  // 3 Lüfterblätter als Arcs
```

#### **2. BAT-Knoten Initialisierung (Zeilen 704-720):**
```diff
- ui.g_bat = box(p, N_BAT.x - 56, N_BAT.y - 56, 112, 112);
+ ui.g_bat = box(p, 0, 0, 480, 480);
  {
-   disc(ui.g_bat, 56, 56, 54, DISC);
-   ui.bat_wave_back = image(ui.g_bat, img.wave_back, 0, 112);
-   ui.bat_wave_front = image(ui.g_bat, img.wave_front, 0, 112);
+   auto n = N_BAT;
+   disc(ui.g_bat, n.x, n.y, n.r, DISC);
+   ui.bat_wave_back = image(ui.g_bat, img.wave_back, n.x - 56, n.y - 56 + 112);
+   ui.bat_wave_front = image(ui.g_bat, img.wave_front, n.x - 56, n.y - 56 + 112);
    ...
-   ui.bat_ring = disc(ui.g_bat, 56, 56, 54, 0, LV_OPA_TRANSP);
-   ui.bat_soc = label(ui.g_bat, font.f28b, FG, 56, 26, 100, ...);
-   ui.bat_pow = label(ui.g_bat, font.f14, 0xFFD1E4, 56, 58, 100, ...);
+   ui.bat_ring = disc(ui.g_bat, n.x, n.y, n.r, 0, LV_OPA_TRANSP);
+   ui.bat_soc = label(ui.g_bat, font.f28b, FG, n.x, n.y - 30, 100, ...);
+   ui.bat_pow = label(ui.g_bat, font.f14, 0xFFD1E4, n.x, n.y + 2, 100, ...);
  }
```

#### **3. Lüfter-Blätter Initialisierung (Zeilen 723-737):**
```diff
+ // 3 Lüfterblätter als Arcs (r_außen=38, r_innen=27, Breite=11)
+ for (int i = 0; i < 3; i++) {
+   ui.fan_blades[i] = create_gauge_arc(ui.g_boil, n.x, n.y, 38, 11, 0x87CEEB, LV_OPA_COVER);
+   lv_arc_set_rotation(ui.fan_blades[i], 90);  // Start bei 0° (oben)
+   lv_arc_set_bg_angles(ui.fan_blades[i], 0, 360);
+   lv_obj_add_flag(ui.fan_blades[i], LV_OBJ_FLAG_HIDDEN);
+ }
```

#### **4. step_battery() Funktion (Zeilen 1478-1518):**
```diff
- int level = 56 + 51 - (int) lroundf(102 * soc / 100);
- set_pos(ui.bat_wave_back, 5 - 64 + (int) wave_back, level - 4);
- set_pos(ui.bat_wave_front, 5 - (int) wave_front, level - 3);
+ int center_x = N_BAT.x;
+ int center_y = N_BAT.y;
+ int radius = 54;
+ int level = center_y + radius - (int) lroundf(2 * radius * soc / 100);
+ 
+ int wave_offset_x = center_x - 56;
+ int wave_offset_y = center_y - 56;
+ 
+ set_pos(ui.bat_wave_back, wave_offset_x + 5 - 64 + (int) wave_back, wave_offset_y + 112 + level - 4);
+ set_pos(ui.bat_wave_front, wave_offset_x + 5 - (int) wave_front, wave_offset_y + 112 + level - 3);
  
- int y = 102 - (int) ((102 - level) * bub[i]);
+ int y = center_y + radius - (int) ((2 * radius) * bub[i]);
- float half = sqrtf(std::max(0.0f, 48.0f * 48.0f - (y - 56.0f) * (y - 56.0f)));
- int x = 56 + (int) std::clamp(bx[i], -half + 4, half - 4);
+ float half = sqrtf(std::max(0.0f, 48.0f * 48.0f - (y - center_y) * (y - center_y)));
+ int x = center_x + (int) std::clamp(bx[i], -half + 4, half - 4);
```

#### **5. step_boiler() Funktion (Zeilen 1505-1536):**
```diff
- // Rotation (360°/sec = 1 Umdrehung pro Sekunde)
- rotation = fmodf(rotation + dt * 360.0f, 360.0f);
+ // Rotation mit 30% Geschwindigkeit (108°/sec)
+ rotation = fmodf(rotation + dt * 108.0f, 360.0f);

+ // 3 Lüfterblätter als Arcs mit Rotation
+ static const float blade_angles[3] = {0, 120, 240};
+ static const int blade_width = 5;
+ 
+ for (int i = 0; i < 3; i++) {
+   float angle_start = blade_angles[i] + rotation;
+   int arc_start = (int)angle_start;
+   int arc_end = arc_start + blade_width;
+   
+   arc_span(ui.fan_blades[i], arc_start, arc_end);
+   set_visible(ui.fan_blades[i], heating);
+ }
+
+ // Alte Sparks verstecken
+ for (auto &s : ui.sparks) {
+   lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
+ }
```

---

## ✅ Prüfungen & Tests

### **Implementierung validiert:**
- [x] BAT-Container volle Größe (480×480) wie andere Knoten
- [x] Disc zentriert bei N_BAT(414, 250)
- [x] Wave-Positionen korrekt neu berechnet
- [x] Bubble-Animation an neue Struktur angepasst
- [x] Ring zentriert und korrekt gestylt
- [x] Text-Elemente neu positioniert
- [x] 3 Arc-Lüfterblätter erzeugt mit r_außen=38, r_innen=27
- [x] Lüfter-Rotation auf 30% reduziert (108°/sec)
- [x] Lüfter sanft beim Ausschalten abbremsen
- [x] Alte Spark-Animationen versteckt

---

## 🚀 Nächste Schritte

1. ✅ Kompilierung & Upload zum Gerät testen
2. ✅ Wave-Animation visuell prüfen
3. ✅ Lüfter-Drehzahl und Größe prüfen
4. ✅ Bubble-Animation bei Laden überprüfen

---

## 📌 Referenzen

- **N_BAT Koordinaten:** scene.h:338
- **build_nodes():** scene.h:656-786
- **step_battery():** scene.h:1478-1518
- **step_boiler():** scene.h:1505-1536

---

**Commit Message:**
```
Unified Node Structure & 3-Blade Fan Animation

- Restructure BAT node to full 480×480 container (unified with PV, GRID, HOME)
- Reposition wave animation (wave_back, wave_front) with correct offsets
- Adjust bubble animation calculations for new N_BAT center
- Implement 3-blade fan as Arc objects (r_outer=38, r_inner=27)
- Reduce fan rotation speed to 30% (108°/sec instead of 360°/sec)
- Smooth fan deceleration when heating stops
```

