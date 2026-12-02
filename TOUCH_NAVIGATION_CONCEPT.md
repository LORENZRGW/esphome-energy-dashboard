# Touch-Bedienkonzept - Analyse und Vorschlag

## Aktuelle Struktur (Dezember 2026)

### Seiten im System
- **Page 1 (Dashboard)**: Energiefluss-Übersicht (PV, Haus, Netz, Akku, WP)
- **Page 2 (Today)**: Leistungsdiagramme und Statistiken
- **Page 3 (Temperature)**: Temperaturdiagramm 36h + Floor-Temperatur-Übersicht (4 Buttons: UG, EG, OG, DG)
- **Page 4-7 (Floor)**: Detailseiten für einzelne Etagen (mit Back-Button zurück zu Page 3)

### Aktuelle Touch-Navigation
```
Seite wechsel durch Tippen auf Displaybereich:
  - Links/Mitte: Seite ZURÜCK
  - Rechts: Seite VOR

Page 1 (Dashboard)
   ↕ (Links/Rechts tippen)
Page 2 (Today-Diagramme)
   ↕ (Links/Rechts tippen)
Page 3 (Temperature + Floor-Übersicht)
   ↓ (Tippen auf UG/EG/OG/DG Button)
Page 4-7 (Floor-Detailseiten)
   ↑ (Back-Button)
```

---

## 🎯 Dein Vorschlag: Knoten-Navigation

### Konzept
Statt horizontales Blättern → **Kontextuelle Themenwelten** durch Tippen auf Knoten:

```
DASHBOARD (Page 1)
│
├─→ Tippen auf [PV-Knoten]
│   └─→ PV-Themenwelt
│       └─ Screen 1: Wettervorhersage (nicht vorhanden)
│       └─ Screen 2: Weitere PV-Info
│       └─ Vor/Zurück zum Navigieren
│       └─ [Home-Button] → zurück zu Dashboard
│
├─→ Tippen auf [Haus-Knoten]
│   └─→ Verbrauch-Themenwelt
│       └─ Screen 1: Verbrauchsdiagramm (aktuell Page 2)
│       └─ Screen 2: Weitere Verbrauchs-Info
│       └─ Vor/Zurück zum Navigieren
│       └─ [Home-Button] → zurück zu Dashboard
│
└─→ Tippen auf [WP-Knoten]
    └─→ Temperatur-Themenwelt
        └─ Screen 1: Temperaturdiagramm 36h (aktuell Page 3)
        └─ Screen 2: Floor-Temperatur-Übersicht (4 Etagen)
        └─ Screen 3-6: Einzelne Etagen-Detailseiten
        └─ Vor/Zurück zum Navigieren
        └─ [Home-Button] → zurück zu Dashboard
```

---

## ✅ Bewertung: Dein Konzept

### Vorteile
✓ **Intuitiv**: Knoten repräsentiert den Themenbereich → logische Ergonomie
✓ **Hierarchisch**: Dashboard als Zentrum, Themenwelten als Unterbereiche
✓ **Erweiterbar**: Einfach neue Screens pro Themenwelt hinzufügen
✓ **Konsistent**: Gleiche Vor/Zurück-Navigation in allen Themenwelten
✓ **Fokussiert**: Jede Themenwelt nur relevante Daten

### Nachteile
✗ **Touch-Genauigkeit**: Knoten-Positionen müssen korrekt als Touch-Zonen definiert werden
✗ **Hitzekarte-Problem**: 4+ Themenwelten → unklar, wo noch tippen kann
✗ **Neu lernen**: Benutzer müssen von horizontalem Blättern auf Kontext-Tippen umlernen

---

## 🛠️ Alternative Konzepte

### Alternative A: Hybrid-Navigation
```
Oben: 3 Tabs (Dashboard | Verbrauch | Temperatur)
      └─ Tippen auf Tab wechselt Bereich

Dashboard:
  - Knoten-Layout (wie aktuell)
  - Zusätzliche Info bei Knoten-Tippen (Tooltip/Popup)
  - [Detail-Buttons] unter jedem Knoten → Themenwelt

Verbrauch (Page 2):
  - Leistungsdiagramm heute
  - [Vor] [Zurück] Buttons → ältere Tage
  - [Home] → Dashboard

Temperatur (Page 3):
  - Temperaturdiagramm 36h
  - 4 Floor-Buttons
  - [Vor] [Zurück] Buttons → Zeitfenster ändern
  - [Home] → Dashboard
```

**Vorteile**: Weniger Lernkurve, Tab-Navigation vertraut
**Nachteile**: Reicht nicht auf kleinem Display, mehr UI-Elemente

---

### Alternative B: Swipe + Context Menu
```
Swipe horizontal (wie aktuell) ABER:
  - Links: Zurück
  - Rechts: Vor
  - Long-Press (>1s): Kontext-Menü

Dashboard + Long-Press auf Knoten:
  ┌─────────────────┐
  │ [Detail]        │
  │ [Info]          │
  │ [Settings]      │
  └─────────────────┘

Oder: Double-Tap für Detail-View
```

**Vorteile**: Vertraut (Swipe funktioniert), Long-Press ist Standard
**Nachteile**: Kontext-Menü braucht UI-Space, Double-Tap kann fehleranfällig sein

---

### Alternative C: Buttons im Gehäuse
```
Hardwarelösung:
  - 3 physische Buttons neben dem Display
  - [←] [Home] [→]

Navigation:
  - [Home]: Zurück zu Dashboard
  - [←] [→]: Seiten/Screens wechseln
  - Long-Press auf Knoten-Bereich: Enters Themenwelt

Vorteil: Zuverlässig, nicht versehentliche Touches
Nachteil: Muss Gehäuse ändern
```

---

## 🎓 Empfehlung: Dein Konzept + Verbesserungen

**Ich empfehle: Dein Vorschlag mit folgenden Anpassungen:**

### Implementierung
1. **Knoten als Touch-Zonen** mit Hit-Area (z.B. ±20px um Knoten-Mittelpunkt)
2. **Visuelle Rückmeldung**: Knoten färbt sich bei Hover/Touch (z.B. 10% heller)
3. **Fallback Navigation**: Zusätzlich Swipe-Gesten beibehalten für Zurück
4. **Home-Button** auf jeder Themenwelt (fest oben rechts oder Swipe nach unten)

### Navigation-Struktur
```
BUILD:
├─ Page 0: Dashboard (home)
│   ├─ [PV-Knoten] → themedworld_pv_start
│   ├─ [Haus-Knoten] → themedworld_home_start
│   └─ [WP-Knoten] → themedworld_wp_start
│
├─ Pages 1-5: PV-Themenwelt
│   └─ 1: Weather Forecast
│   └─ 2-5: Weitere PV-Screens
│   └─ [Home] → Dashboard
│
├─ Pages 6-8: Verbrauch-Themenwelt
│   └─ 6: Today-Diagram (Page 2 jetzt)
│   └─ 7-8: Weitere Verbrauchs-Screens
│   └─ [Home] → Dashboard
│
└─ Pages 9-15: Temperatur-Themenwelt
    └─ 9: Temperature 36h (Page 3 jetzt)
    └─ 10: Floor-Übersicht (Page 3 jetzt - Buttons)
    └─ 11-14: Floor-Details (Pages 4-7 jetzt)
    └─ 15: Weitere Temp-Screens
    └─ [Home] → Dashboard
```

---

## 📋 Umsetzungs-Checklist

Wenn wir dein Konzept implementieren:

- [ ] Touch-Handler für Knoten schreiben (PV, Haus, WP)
- [ ] Hit-Area um jeden Knoten definieren (±20px)
- [ ] `themeworldPV_start`, `themeworldHome_start`, `themeworldWP_start` Pages erstellen
- [ ] Vor/Zurück-Navigation innerhalb jeder Themenwelt (mit `page_index` tracken)
- [ ] Home-Button auf jeder Themenwelt (immer sichtbar, fest positioniert)
- [ ] Visuelle Rückmeldung bei Knoten-Tippen (Farbe/Glow)
- [ ] Tastatur-Fallback (z.B. ESC → Home)


---

## 🔧 Technische Details: Aktuelle Implementierung

### Aktuelle Event-Handler in `ui/scene.h`

#### Floor-Button Handler (Zeile 39-57)
```cpp
static void floor_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && 
      lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  
  int floor = (intptr_t) lv_event_get_user_data(e);
  
  lv_obj_t *floor_pages[4] = {
    g_page_floor_ug_obj,
    g_page_floor_eg_obj,
    g_page_floor_og_obj,
    g_page_floor_dg_obj
  };
  
  if (floor >= 0 && floor < 4 && floor_pages[floor]) {
    lv_screen_load(floor_pages[floor]);
  }
}
```

**Wie es funktioniert:**
- Event wird an Button gebunden: `lv_obj_add_event_cb(button, floor_btn_event_handler, ...)`
- `user_data` speichert die Floor-ID (0-3)
- LV_EVENT_RELEASED oder LV_EVENT_CLICKED auslöst den Wechsel
- `lv_screen_load()` wechselt die Seite

#### Back-Button Handler (Zeile 60-67)
```cpp
static void back_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && 
      lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  
  if (g_page_temperature_obj) {
    lv_screen_load(g_page_temperature_obj);
  }
}
```

---

## 🎯 Wie man Knoten-Touch implementiert

### Schritt 1: Global Nodes definieren
```cpp
// In ui/scene.h, nach den Page-Definitionen (nach Zeile 36)
lv_obj_t *g_node_pv = nullptr;
lv_obj_t *g_node_home = nullptr;
lv_obj_t *g_node_wp = nullptr;

lv_obj_t *g_page_pv_start = nullptr;      // Erste PV-Seite
lv_obj_t *g_page_home_start = nullptr;    // Erste Verbrauch-Seite
lv_obj_t *g_page_wp_start = nullptr;      // Erste Temperatur-Seite
```

### Schritt 2: Event-Handler schreiben
```cpp
static void node_pv_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && 
      lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (g_page_pv_start) {
    lv_screen_load(g_page_pv_start);
  }
}

static void node_home_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && 
      lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (g_page_home_start) {
    lv_screen_load(g_page_home_start);
  }
}

static void node_wp_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && 
      lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (g_page_wp_start) {
    lv_screen_load(g_page_wp_start);
  }
}
```

### Schritt 3: Knoten als Touch-Zone registrieren
In der `build_nodes()` Funktion (~ Zeile 715):
```cpp
inline void build_nodes(lv_obj_t *p) {
  // ... existing code ...
  
  // Nach Erstellung der Knoten-Discs:
  ui.pv_disc = disc(ui.g_grid, N_PV.x, N_PV.y, N_PV.r, C_PV);
  
  // 👇 Neu: Touch-Handler registrieren
  lv_obj_add_event_cb(ui.pv_disc, node_pv_event_handler, 
                      LV_EVENT_RELEASED, nullptr);
  
  // Gleich für andere Knoten:
  ui.boil_disc = disc(ui.g_boil, N_BOIL.x, N_BOIL.y, N_BOIL.r, DISC);
  lv_obj_add_event_cb(ui.boil_disc, node_wp_event_handler, 
                      LV_EVENT_RELEASED, nullptr);
  
  ui.home_disc = disc(ui.g_home, N_HOME.x, N_HOME.y, N_HOME.r, DISC);
  lv_obj_add_event_cb(ui.home_disc, node_home_event_handler, 
                      LV_EVENT_RELEASED, nullptr);
}
```

### Schritt 4: Themenwelt-Seiten erstellen
```cpp
// In build() Funktion (Zeile 1287):
inline void build(lv_obj_t *page1, lv_obj_t *page2, lv_obj_t *page3,
                  lv_obj_t *page_pv_start, 
                  lv_obj_t *page_home_start,
                  lv_obj_t *page_wp_start,
                  lv_obj_t *page_ug, lv_obj_t *page_eg, 
                  lv_obj_t *page_og, lv_obj_t *page_dg) {
  
  // Globale Referenzen setzen
  g_page_pv_start = page_pv_start;
  g_page_home_start = page_home_start;
  g_page_wp_start = page_wp_start;
  
  // ... rest of function ...
}
```

---

## 📊 Page-Nummerierung (neue Struktur)

Nach Implementierung:

```
Page 0  → Dashboard (Home)
         └ [PV-Knoten] [Haus-Knoten] [WP-Knoten]

Page 1  → PV-Themenwelt Start (Weather Forecast)
Page 2  → PV Seite 2
...
Page 5  → PV Seite 5

Page 6  → Verbrauch-Themenwelt (Today-Diagram)
Page 7  → Verbrauch Seite 2
Page 8  → Verbrauch Seite 3

Page 9  → Temperatur Start (36h Chart)
Page 10 → Temperatur Floor-Übersicht (UG/EG/OG/DG Buttons)
Page 11 → Floor UG Detail
Page 12 → Floor EG Detail
Page 13 → Floor OG Detail
Page 14 → Floor DG Detail
Page 15 → Temperatur Seite 5
```

---

## 🚀 Implementierungs-Reihenfolge

1. **Phase 1 (Minimal)**: Nur WP-Knoten → Temperatur-Themenwelt
   - Knoten-Touch zu Page 3 (Temperature)
   - [Home-Button] auf Page 3 → zurück zu Dashboard
   
2. **Phase 2**: PV- und Haus-Knoten hinzufügen
   - PV-Knoten → Weather (neue Seite)
   - Haus-Knoten → Today (bisherige Page 2, jetzt als Themenwelt)
   
3. **Phase 3**: Erweiterte Navigation
   - [Vor]/[Zurück] Buttons zwischen Seiten in Themenwelten
   - Swipe-Fallback behalten

4. **Phase 4**: Polish
   - Visuelle Effekte (Knoten-Hover, Glow)
   - Animationen beim Themenwelt-Wechsel

