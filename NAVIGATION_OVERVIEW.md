# Navigationsstruktur – Energie Dashboard (LVGL)

> Generiert aus `ui/scene.h` – Stand: Implementierung mit Disc-only Click-Handler

---

## 📐 Gesamthierarchie

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          DASHBOARD (page1)                                   │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐                          │
│  │  ⭐ PV      │  │  🏠 HOME    │  │  🌡️ WP     │                          │
│  │  (Disc)    │  │  (Disc)    │  │  (Disc)    │                          │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘                          │
│         │                │                │                                  │
│         ▼                ▼                ▼                                  │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐                          │
│  │ PV-THEMENWELT│  │VERBRAUCH-   │  │TEMPERATUR-  │                          │
│  │  (THEME_PV) │  │ THEMENWELT  │  │ THEMENWELT  │                          │
│  │             │  │ (THEME_HOME)│  │ (THEME_TEMP)│                          │
│  └─────────────┘  └─────────────┘  └─────────────┘                          │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 🎯 DASHBOARD (page1) – Entry Points

| Knoten | Click-Target | Event Handler | Ziel | Theme | Screen |
|--------|--------------|---------------|------|-------|--------|
| ⭐ **PV** | `ui.pv_disc` | `pv_node_event_handler` | `pv_wetter` | `THEME_PV (1)` | 0 |
| 🏠 **HOME** | `ui.home_disc` | `home_node_event_handler` | `verbrauch_diagram` | `THEME_HOME (2)` | 0 |
| 🌡️ **WP** | `ui.boil_disc` | `wp_node_event_handler` | `temp_diagram` | `THEME_TEMP (3)` | 0 |

> **Technisch:** Nur die Discs (Kreise) sind `LV_OBJ_FLAG_CLICKABLE`; die full-screen Container (`g_pv`, `g_home`, `g_boil`) sind **nicht** clickable → **kein Z-Order-Konflikt**.

---

## ☀️ PV-THEMENWELT (THEME_PV) – 2 Screens

```
┌─────────────────────────────────────────────────────────────────┐
│                    PV-THEMENWELT (2 Screens)                     │
│                                                                  │
│   ┌─────────────────┐       ◄  Zurück        ┌─────────────────┐│
│   │  pv_wetter      │ ◄───────────────────── │  pv_diagram     ││
│   │  (screen 0)     │       ►  Vor           │  (screen 1)     ││
│   │  build_pv_wetter│ ─────────────────────► │  build_pv_diagram││
│   └────────┬────────┘                         └────────┬────────┘│
│            │                                            │         │
│            │         ┌──────────────────────────┐       │         │
│            └────────► │     ⌂ HOME (any)        │ ◄─────┘         │
│                      │  home_btn_event_handler  │                 │
│                      │  → Dashboard (page1)     │                 │
│                      │  ui.active_theme = NONE  │                 │
│                      └──────────────────────────┘                 │
└─────────────────────────────────────────────────────────────────┘
```

| Screen | Builder | Globale Ref | Inhalt |
|--------|---------|-------------|--------|
| 0 | `build_pv_wetter()` | `g_page_pv_wetter_obj` | Platzhalter "PV Wetter" |
| 1 | `build_pv_diagram()` | `g_page_pv_diagram_obj` | Platzhalter "PV Diagramm" |

**Navigation Loop:**
- `►` (next): `pv_wetter` → `pv_diagram` → `pv_wetter` …
- `◄` (back): `pv_diagram` → `pv_wetter` → `pv_diagram` …
- `⌂` (home): **Jeder Screen** → Dashboard, `active_theme = THEME_NONE`

---

## 🏠 VERBRAUCH-THEMENWELT (THEME_HOME) – 2 Screens

| Screen | Builder | Globale Ref | Inhalt |
|--------|---------|-------------|--------|
| 0 | build_verbrauch_diagram() | ui.verbrauch_diagram | Tagesverlauf mit Daten |
| 1 | build_v_einstellung() | g_page_v_einstellung_obj | Platzhalter |

Navigation Loop:
- Next: verbrauch_diagram -> v_einstellung -> verbrauch_diagram
- Back: v_einstellung -> verbrauch_diagram -> v_einstellung
- Home: Jeder Screen -> Dashboard, active_theme = THEME_NONE

---

## TEMPERATUR-THEMENWELT (THEME_TEMP) - 5 Screens

| Screen | Index | Builder | Globale Ref | Raume |
|--------|-------|---------|-------------|-------|
| temp_diagram | 0 | build_temp_diagram() | ui.temp_diagram | 36h Diagramm |
| temp_ug | 1 | build_floor_screen(p, 0) | g_page_temp_ug_obj | 4 Raume |
| temp_eg | 2 | build_floor_screen(p, 1) | g_page_temp_eg_obj | 2 Raume |
| temp_og | 3 | build_floor_screen(p, 2) | g_page_temp_og_obj | 4 Raume |
| temp_dg | 4 | build_floor_screen(p, 3) | g_page_temp_dg_obj | 1 Raum |

Navigation Loop (Next): 0->1->2->3->4->0
Navigation Loop (Back): 0<-1<-2<-3<-4<-0
Home: Jeder Screen -> Dashboard

---

## BOTTOM NAVIGATION

| Button | Handler | Aktion |
|--------|---------|--------|
| Zuruck | back2_btn_event_handler | Ruckwarts in Loop |
| Home | home_btn_event_handler | Dashboard, theme=NONE |
| Vor | next_btn_event_handler | Vorwarts in Loop |

Erstellt durch: build_bottom_nav() in jedem Screen-Builder

---

## GLOBALE SCREEN-REFERENZEN

- g_page_temp_ug_obj, g_page_temp_eg_obj, g_page_temp_og_obj, g_page_temp_dg_obj
- g_page_temp_diagram_obj
- g_page_pv_wetter_obj, g_page_pv_diagram_obj
- g_page_v_einstellung_obj
- ui.verbrauch_diagram, ui.temp_diagram
- ui.bottom_nav, ui.active_theme, ui.theme_screen

---

## EVENT-HANDLER

| Handler | Trigger | Aktion |
|---------|---------|--------|
| pv_node_event_handler | PV-Disc Click | pv_wetter, THEME_PV, screen=0 |
| home_node_event_handler | Home-Disc Click | verbrauch_diagram, THEME_HOME, screen=0 |
| wp_node_event_handler | WP-Disc Click | temp_diagram, THEME_TEMP, screen=0 |
| home_btn_event_handler | Home Button | Dashboard, THEME_NONE |
| next_btn_event_handler | Next Button | Vorwarts in Themenwelt |
| back2_btn_event_handler | Back Button | Ruckwarts in Themenwelt |
| floor_btn_event_handler | Floor-Button | UG/EG/OG/DG |

---

## STATUS

| Bereich | Implementiert | Getestet |
|---------|---------------|----------|
| Dashboard Knoten (Disc-only) | YES | YES |
| PV-Themenwelt (2 Screens + Loop) | YES | YES |
| Verbrauch-Themenwelt (2 Screens + Loop) | YES | YES |
| Temperatur-Themenwelt (5 Screens + Loop) | YES | YES |
| Bottom-Nav auf allen Screens | YES | YES |
| Floor-Popups aus Temp-Diagramm | YES | YES |
| Home-Button -> Dashboard (Theme Reset) | YES | YES |
