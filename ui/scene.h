// Darstellung des Energie Dashboards (LVGL 9).
//
// Seite 1 "Energiefluss": Haus in der Mitte (Live-Leistung, Tagesmix-Ring, Autarkie),
// PV oben mit Sonnenbogen, Netz links, Akku rechts (Welle), Warmwasser unten,
// Kometen auf den Leitungen, Hinweis unten. Seite 2 "Heute": Tagesverlauf.
//
// Für flüssige Bilder auf dem ESP32-S3 gilt: pro Bild bewegen sich nur kleine
// Objekte. Glow, Sonne, Akku-Welle und Akku-Maske sind fertige Bilder (images/),
// LVGL rechnet keine Schatten, Masken oder Transparenz-Ebenen. Große Flächen
// (Himmel-Stimmung) ändern sich nur selten.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <vector>
#include <cmath>  // für log10f
#include <lvgl.h>
#include "src/display/lv_display_private.h"  // inv_areas: wirklich neu gezeichnete Fläche
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/core/preferences.h"
#include "esphome/core/time.h"
#include "dashboard.h"
#include "debug.h"

namespace dash {

using dashboard::fmt_power;
using dashboard::nz;

// Globale Daten für Event-Handler (keine Lambdas mit captures möglich)
static int g_floor_button_index = -1;
lv_obj_t *g_page_temp_ug_obj = nullptr;
lv_obj_t *g_page_temp_eg_obj = nullptr;
lv_obj_t *g_page_temp_og_obj = nullptr;
lv_obj_t *g_page_temp_dg_obj = nullptr;
lv_obj_t *g_page_temp_diagram_obj = nullptr;
lv_obj_t *g_page_pv_wetter_obj = nullptr;
lv_obj_t *g_page_pv_diagram_obj = nullptr;
lv_obj_t *g_page_v_einstellung_obj = nullptr;

// Event Handler für Floor-Buttons (braucht globale Daten, da LVGL keine Lambdas mit captures akzeptiert)
static void floor_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }

  int floor = (intptr_t) lv_event_get_user_data(e);

  lv_obj_t *floor_pages[4] = {
    g_page_temp_ug_obj,
    g_page_temp_eg_obj,
    g_page_temp_og_obj,
    g_page_temp_dg_obj
  };

  if (floor >= 0 && floor < 4 && floor_pages[floor]) {
    lv_screen_load(floor_pages[floor]);
  } else {
    ESP_LOGW("dash", "floor_btn: invalid floor=%d or page=nullptr", floor);
  }
}

// Forward declarations für Event-Handler (Implementierung nach ui-Deklaration)
static void back_btn_event_handler(lv_event_t *e);
static void home_btn_event_handler(lv_event_t *e);
static void next_btn_event_handler(lv_event_t *e);
static void back2_btn_event_handler(lv_event_t *e);
static void pv_node_event_handler(lv_event_t *e);
static void home_node_event_handler(lv_event_t *e);
static void wp_node_event_handler(lv_event_t *e);
inline void build_bottom_nav(lv_obj_t *page, bool show = true);


// ---------------------------------------------------------------------------
// Eingänge: werden von ui/bindings.yml gesetzt
// ---------------------------------------------------------------------------
struct Inputs {
  // Leistung (W): grid + Bezug / - Einspeisung, bat + Entladen / - Laden
  float pv = NAN, grid = NAN, bat = NAN, home = NAN, rod = NAN;
  float soc = NAN;
  float soc2 = NAN;  // Zweiter Akku (Solarbank 2)
  // SH5 PV-Leistung (W) – eigene Integration zu Tages-kWh
  float sh5_pv_power = NAN;
  // Zweiter Akku: Entlade-/Ladeleistung (W) – eigene Integration zu Tages-kWh
  float bat2_discharge_power = NAN;
  float bat2_charge_power = NAN;
  // Zweiter Akku: Live-Leistung (signed: negativ=Entladen, positiv=Laden)
  float bat2_power = NAN;
  // Tageswerte (kWh bzw. m³) - starten bei 0, nicht NAN (damit Monotonie-Check x > val funktioniert)
  float pv_day = 0, hoy_day = 0, import_day = 0, export_day = 0, home_day = 0;
  float charge_day = 0, discharge_day = 0, rod_day = 0, gas_day = 0, water_day = 0;
  // Zweiter Akku Tageswerte
  float bat2_charge_day = 0, bat2_discharge_day = 0;
  // SH5 Hausverbrauch-Komponenten (für korrekte home_day Berechnung)
  float home_pv_direct = 0;          // PV-Direktverbrauch
  float home_bat_discharge = 0;      // Batterie-Entladung → Haus
  float home_pv_via_bat = 0;         // PV-über-Batterie-Entladung → Haus
  float home_sb2_house = 0;          // Solarbank 2 Hausverbrauch
  float forecast_today = NAN, forecast_tomorrow = NAN;
  // System-Temperaturen (°C)
  float waepu_vl_temp = NAN, outdoor_temp = NAN;
  float boiler_temp = NAN;
  // Wärmepumpe und Warmwasser (Erneuerbare Energien)
  float hoy_domestic_hot_water_temp = NAN;
  float import_grid_kwh = NAN;
  // Neue Tageswerte für Grid-Knoten (in kWh)
  float grid_imported_day = 0, grid_exported_day = 0;
  
  // Alle Raum-Temperaturen (IST und SOLL) für Floor-Popups
  // UG (4 Räume)
  float climate_ug_bad_ist = NAN, climate_ug_bad_soll = NAN;
  float climate_ug_basteln_ist = NAN, climate_ug_basteln_soll = NAN;
  float climate_ug_gaste_ist = NAN, climate_ug_gaste_soll = NAN;
  float climate_ug_schlafen_ist = NAN, climate_ug_schlafen_soll = NAN;
  // EG (2 Räume)
  float climate_eg_wohnen_ist = NAN, climate_eg_wohnen_soll = NAN;
  float climate_eg_wc_ist = NAN, climate_eg_wc_soll = NAN;
  // OG (4 Räume)
  float climate_og_ankleide_ist = NAN, climate_og_ankleide_soll = NAN;
  float climate_og_bad_ist = NAN, climate_og_bad_soll = NAN;
  float climate_og_buro_ist = NAN, climate_og_buro_soll = NAN;
  float climate_og_schlafen_ist = NAN, climate_og_schlafen_soll = NAN;
  // DG (1 Raum)
  float climate_dg_beratung_ist = NAN, climate_dg_beratung_soll = NAN;
  
  std::string next_rising, next_setting;
  bool online = false;
};
inline Inputs in;

struct Config {
  float threshold = 20, full_speed = 5000;
  float capacity_kwh = 9, reserve = 20;
  // Zweiter Akku (Solarbank 2)
  float battery2_capacity_kwh = 1.6;
  float battery2_reserve_soc = 5;
  float battery2_usable_kwh = 1.52;
  // PV-Felder Maximalerträge (W)
  float pv_max_south_w = 4500;
  float pv_max_north_w = 2500;
  float pv_max_balcony_w = 1700;
  float price_import = 0.30f, price_export = 0.08f;
  bool show_fps = true;
};
inline Config cfg;

// Zeit: von YAML gesetzt (HA-Zeit). Für die Vorschau überschreibbar.
inline std::function<esphome::ESPTime()> now_fn;
inline int demo_minutes = -1;

struct Fonts {
  const lv_font_t *f36b, *f32b, *f28b, *f24b, *f20b, *f16, *f14, *f12, *f10b, *i28, *i24, *i20, *i20_arrows, *i16;
};
inline Fonts font{};

enum Dot { D_PV, D_GRID, D_EXP, D_BAT, D_BOIL, D_WHITE, D_COUNT };
struct Images {
  const lv_image_dsc_t *dot[D_COUNT];
  const lv_image_dsc_t *sun, *moon, *home_glow, *wave_front, *wave_back, *bat_mask;
};
inline Images img{};

// Farben
constexpr uint32_t BG = 0x0B0D10, DISC = 0x080A0D, FG = 0xEEF2F5, MUTED = 0x8693A0, FAINT = 0x4A5562;
constexpr uint32_t C_PV = 0xFFB627, C_GRID = 0x2EB8FF, C_EXP = 0xB57BFF, C_BAT = 0xFF3D8B, C_HOME = 0x2EE6A6,
                   C_BOIL = 0xFF6A2B, C_GAS = 0xFF7A6B, C_WATER = 0x33D6FF, C_MONEY = 0x7FF0C4;

inline lv_color_t hex(uint32_t c) { return lv_color_hex(c); }

// ---------------------------------------------------------------------------
// Kleine Bausteine
// ---------------------------------------------------------------------------
inline lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_remove_flag(o, (lv_obj_flag_t) (LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
  return o;
}

inline lv_obj_t *disc(lv_obj_t *parent, int cx, int cy, int r, uint32_t fill, lv_opa_t fill_opa = LV_OPA_COVER) {
  lv_obj_t *o = box(parent, cx - r, cy - r, 2 * r, 2 * r);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(o, hex(fill), 0);
  lv_obj_set_style_bg_opa(o, fill_opa, 0);
  return o;
}

inline void ring_border(lv_obj_t *o, uint32_t col, lv_opa_t opa, int w = 2) {
  lv_obj_set_style_border_color(o, hex(col), 0);
  lv_obj_set_style_border_opa(o, opa, 0);
  lv_obj_set_style_border_width(o, w, 0);
}

// Label mit Ankerpunkt x: LEFT = linke Kante, CENTER = Mitte, RIGHT = rechte Kante
inline lv_obj_t *label(lv_obj_t *parent, const lv_font_t *f, uint32_t col, int x, int y, int w,
                       lv_text_align_t align, const char *t, int letter_space = 0) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_width(l, w);
  int left = align == LV_TEXT_ALIGN_CENTER ? x - w / 2 : align == LV_TEXT_ALIGN_RIGHT ? x - w : x;
  lv_obj_set_pos(l, left, y);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, hex(col), 0);
  lv_obj_set_style_text_align(l, align, 0);
  if (letter_space)
    lv_obj_set_style_text_letter_space(l, letter_space, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);
  lv_label_set_text(l, t);
  lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
  return l;
}

// Text nur setzen, wenn er sich ändert (sonst zeichnet LVGL unnötig neu)
inline void set_text(lv_obj_t *l, const char *t) {
  if (l && strcmp(lv_label_get_text(l), t) != 0)
    lv_label_set_text(l, t);
}

inline void set_visible(lv_obj_t *o, bool v) {
  bool hidden = lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN);
  if (v && hidden)
    lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else if (!v && !hidden)
    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

inline void set_pos(lv_obj_t *o, int x, int y) {
  if (lv_obj_get_x(o) != x || lv_obj_get_y(o) != y)
    lv_obj_set_pos(o, x, y);
}

inline lv_obj_t *image(lv_obj_t *parent, const lv_image_dsc_t *src, int x, int y) {
  lv_obj_t *o = lv_image_create(parent);
  lv_image_set_src(o, src);
  lv_obj_set_pos(o, x, y);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

inline lv_obj_t *arc(lv_obj_t *parent, int cx, int cy, int r, int width, uint32_t col, lv_opa_t opa) {
  lv_obj_t *a = lv_arc_create(parent);
  lv_obj_remove_style_all(a);
  lv_obj_set_pos(a, cx - r, cy - r);
  lv_obj_set_size(a, 2 * r, 2 * r);
  lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_rotation(a, 270);
  lv_arc_set_bg_angles(a, 0, 360);
  lv_arc_set_angles(a, 0, 0);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(a, hex(col), LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(a, opa, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(a, false, LV_PART_INDICATOR);
  return a;
}

inline void arc_span(lv_obj_t *a, int start, int end) {
  if (end - start < 2) {
    set_visible(a, false);
    return;
  }
  set_visible(a, true);
  if (lv_arc_get_angle_start(a) != start || lv_arc_get_angle_end(a) != end)
    lv_arc_set_angles(a, start, end);
}

// Create a 270° Gauge Arc (from 1:30 to 10:30, right to left)
inline lv_obj_t *create_gauge_arc(lv_obj_t *parent, int cx, int cy, int r, int width, uint32_t col, lv_opa_t opa) {
  lv_obj_t *a = lv_arc_create(parent);
  lv_obj_remove_style_all(a);
  lv_obj_set_pos(a, cx - r, cy - r);
  lv_obj_set_size(a, 2 * r, 2 * r);
  lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_rotation(a, 135);  // Rotation: 135° = Start bei 1:30 Uhr
  lv_arc_set_bg_angles(a, 0, 270);  // Skala: 270° (nicht volle 360°)
  lv_arc_set_angles(a, 0, 0);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(a, hex(col), LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(a, opa, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(a, false, LV_PART_INDICATOR);
  return a;
}

inline lv_obj_t *rounded_btn(lv_obj_t *parent, int x, int y, int w, int h, const char *text, uint32_t col) {
  lv_obj_t *btn = lv_button_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, h);
  lv_obj_set_style_bg_color(btn, hex(col), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(btn, 8, 0);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_color(btn, hex(MUTED), 0);
  lv_obj_set_style_border_opa(btn, 100, 0);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_color(lbl, hex(FG), 0);
  lv_obj_set_style_text_font(lbl, font.f20b, 0);
  lv_obj_center(lbl);
  return btn;
}

// ---------------------------------------------------------------------------
// Leitungen und Kometen
// ---------------------------------------------------------------------------
struct Path {
  std::vector<float> x, y, cum;
  std::vector<lv_point_precise_t> pts;
  float len = 0;
  lv_obj_t *line = nullptr, *glow = nullptr;
  int shown = -1;           // sichtbare Punkte (Startanimation)
  int state = -1;           // 0 = ruhig, 1 = aktiv
  uint32_t color = 0;
};

inline void path_finish(Path &p) {
  p.cum.assign(p.x.size(), 0);
  for (size_t i = 1; i < p.x.size(); i++)
    p.cum[i] = p.cum[i - 1] + std::hypot(p.x[i] - p.x[i - 1], p.y[i] - p.y[i - 1]);
  p.len = p.cum.back();
  p.pts.resize(p.x.size());
  for (size_t i = 0; i < p.x.size(); i++)
    p.pts[i] = {(lv_value_precise_t) lroundf(p.x[i]), (lv_value_precise_t) lroundf(p.y[i])};
}

inline Path make_line(float x0, float y0, float x1, float y1, int n = 8) {
  Path p;
  for (int i = 0; i <= n; i++) {
    float t = (float) i / n;
    p.x.push_back(x0 + (x1 - x0) * t);
    p.y.push_back(y0 + (y1 - y0) * t);
  }
  path_finish(p);
  return p;
}

inline Path make_cubic(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, int n = 24) {
  Path p;
  for (int i = 0; i <= n; i++) {
    float t = (float) i / n, u = 1 - t;
    p.x.push_back(u * u * u * ax + 3 * u * u * t * bx + 3 * u * t * t * cx + t * t * t * dx);
    p.y.push_back(u * u * u * ay + 3 * u * u * t * by + 3 * u * t * t * cy + t * t * t * dy);
  }
  path_finish(p);
  return p;
}

inline void path_at(const Path &p, float d, float &x, float &y) {
  d = std::clamp(d, 0.0f, p.len);
  size_t i = 1;
  while (i < p.cum.size() - 1 && p.cum[i] < d)
    i++;
  float seg = p.cum[i] - p.cum[i - 1];
  float t = seg > 0 ? (d - p.cum[i - 1]) / seg : 0;
  x = p.x[i - 1] + (p.x[i] - p.x[i - 1]) * t;
  y = p.y[i - 1] + (p.y[i] - p.y[i - 1]) * t;
}

struct Comet {
  lv_obj_t *head = nullptr, *tail = nullptr;
};

struct Flow {
  int path;
  bool rev;
  Dot dot;
  uint32_t color;
  float power = 0, ofs = 0;
  bool on = false;
  std::vector<Comet> comets;
};

enum PathId { P_PV_HOME, P_PV_GRID, P_PV_BAT, P_GRID_HOME, P_BAT_HOME, P_GRID_BAT, P_HOME_BOIL, P_COUNT };

// ---------------------------------------------------------------------------
// Zustand der Oberfläche
// ---------------------------------------------------------------------------
struct Node {
  int x, y, r;
};
constexpr Node N_PV{240, 96, 48}, N_GRID{66, 250, 54}, N_HOME{240, 250, 72}, N_BAT{414, 250, 54}, N_BOIL{240, 392, 40};

struct Particle {
  lv_obj_t *o;
  float x, y, vx, vy, life;
};

// Floor-Popup: Raumliste für eine Etage
struct FloorPopup {
  lv_obj_t *obj = nullptr;      // Popup-Hintergrund
  int floor_id = -1;            // 0=UG, 1=EG, 2=OG, 3=DG
  lv_obj_t *room_labels[4];     // Maximal 4 Raum-Einträge
  int room_count = 0;           // Anzahl der Räume in dieser Etage
};
inline FloorPopup floor_popup;

struct UI {
  lv_obj_t *page = nullptr, *verbrauch_diagram = nullptr, *temp_diagram = nullptr;
  // Himmel
  lv_obj_t *sky = nullptr, *arc_full = nullptr, *arc_done = nullptr, *sun = nullptr, *moon = nullptr;
  lv_obj_t *rise_lbl = nullptr, *set_lbl = nullptr;
  lv_obj_t *fc_today_lbl = nullptr, *fc_tomorrow_lbl = nullptr;
  lv_obj_t *fc_today_txt = nullptr, *fc_tomorrow_txt = nullptr;
  std::array<lv_point_precise_t, 41> sky_pts{};
  // Kopf
  lv_obj_t *clock = nullptr, *date = nullptr, *weekday = nullptr, *money = nullptr, *money_sub = nullptr;
  // Knoten
  lv_obj_t *g_pv = nullptr, *g_grid = nullptr, *g_home = nullptr, *g_bat = nullptr, *g_boil = nullptr, *g_util = nullptr;
  lv_obj_t *pv_disc, *pv_ring, *pv_util_gauge, *pv_icon, *pv_val, *pv_day;
  lv_obj_t *grid_disc, *grid_icon, *grid_val, *grid_state, *grid_in, *grid_out;
  lv_obj_t *home_icon, *home_mix[3], *home_val, *home_aut, *home_disc;
  lv_obj_t *bat_wave_back, *bat_wave_front, *bat_ring, *bat_icon, *bat_soc, *bat_pow, *bat_eta;
  lv_obj_t *bubbles[5];
  lv_obj_t *boil_disc, *boil_temp, *boil_rod, *sparks[4];
  lv_obj_t *fan_blades[3];  // 3 Lüfterblätter als Arcs
  lv_obj_t *gas_icon, *gas_val, *water_icon, *water_val;
  // Hinweis
  lv_obj_t *banner = nullptr, *banner_dot = nullptr, *banner_lbl = nullptr;
  // Partikel bei "Akku voll"
  std::array<Particle, 24> burst{};
  lv_obj_t *shock = nullptr;
  float shock_t = -1;
  // Seitenpunkte, FPS
  lv_obj_t *dots[3] = {nullptr, nullptr, nullptr};
  lv_obj_t *fps = nullptr;
  // Seite 2
  lv_obj_t *p2_sub, *p2_val[4], *p2_bars[96], *p2_now, *p2_now_lbl, *p2_soc_lbl;
  lv_obj_t *p2_pv_line, *p2_home_line, *p2_grid_in_line, *p2_grid_out_line, *p2_soc_line;
  std::array<lv_point_precise_t, 96> p2_pv_pts{}, p2_home_pts{}, p2_grid_in_pts{}, p2_grid_out_pts{}, p2_soc_pts{};
  // Seite 3 (Temperatur)
  lv_obj_t *p3_title, *p3_floor_btns[4], *p3_control_btns[4];
  lv_obj_t *p3_boiler_line, *p3_waepu_line, *p3_outdoor_line, *p3_ug_bad_line, *p3_eg_wohnen_line, *p3_dg_beratung_line;
  lv_obj_t *p3_legend_labels[6];  // Für Live-Temperatur-Werte in der Legende
  std::array<lv_point_precise_t, 144> p3_boiler_pts{}, p3_waepu_pts{}, p3_outdoor_pts{}, p3_ug_bad_pts{}, p3_eg_wohnen_pts{}, p3_dg_beratung_pts{};
  
  // Floor-Popups (Raumlisten)
  lv_obj_t *popup_obj = nullptr;        // Aktives Popup-Fenster
  lv_obj_t *popup_title = nullptr;      // Titel (z. B. "UG")
  lv_obj_t *popup_room_labels[4];       // 4 Raum-Einträge
  lv_obj_t *popup_back_btn = nullptr;   // "← Zurück" Button
  int popup_active_floor = -1;          // -1 = kein Popup, 0=UG, 1=EG, 2=OG, 3=DG
  
  // Floor-Screens (Seite 4-7): Raumtemperaturen mit Gauges
  lv_obj_t *floor_room_arc[4][4];       // 4 Floors × 4 Räume, Gauge Arcs
  lv_obj_t *floor_room_ist_label[4][4]; // IST-Temperatur Text
  lv_obj_t *floor_room_soll_label[4][4]; // SOLL-Temperatur Text
  lv_obj_t *floor_room_ist[4][4];       // Keep for compatibility
  lv_obj_t *floor_room_soll[4][4];      // Keep for compatibility

  // Navigation Buttons (unten auf jeder Seite)
  struct BottomNav {
    lv_obj_t *back_btn = nullptr;
    lv_obj_t *home_btn = nullptr;
    lv_obj_t *next_btn = nullptr;
  };
  BottomNav bottom_nav;

  // Navigation-Kontext: welche "Themenwelt" aktiv ist
  enum Theme { THEME_NONE = 0, THEME_PV = 1, THEME_HOME = 2, THEME_TEMP = 3 };
  Theme active_theme = THEME_NONE;
  int theme_screen = 0;  // Screen innerhalb der Themenwelt (0-based)

};
inline UI ui;

// Event Handler Implementierungen (nach ui-Deklaration, damit ui im Scope ist)
static void back_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (g_page_temp_diagram_obj) {
    lv_screen_load(g_page_temp_diagram_obj);
  }
}

static void home_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (ui.page) {
    lv_screen_load(ui.page);
    ui.active_theme = static_cast<dash::UI::Theme>(0);
  }
}

static void next_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  lv_obj_t *active = lv_screen_active();

  // PV-Themenwelt Loop
  if (active == g_page_pv_wetter_obj && g_page_pv_diagram_obj) {
    lv_screen_load(g_page_pv_diagram_obj);
    ui.theme_screen = 1;
  } else if (active == g_page_pv_diagram_obj && g_page_pv_wetter_obj) {
    lv_screen_load(g_page_pv_wetter_obj);
    ui.theme_screen = 0;
  }
  // Verbrauch-Themenwelt Loop
  else if (active == ui.verbrauch_diagram && g_page_v_einstellung_obj) {
    lv_screen_load(g_page_v_einstellung_obj);
    ui.theme_screen = 1;
  } else if (active == g_page_v_einstellung_obj && ui.verbrauch_diagram) {
    lv_screen_load(ui.verbrauch_diagram);
    ui.theme_screen = 0;
  }
  // Temperatur-Themenwelt Loop
  else if (active == ui.temp_diagram && g_page_temp_ug_obj) {
    lv_screen_load(g_page_temp_ug_obj);
    ui.theme_screen = 1;
  } else if (active == g_page_temp_ug_obj && g_page_temp_eg_obj) {
    lv_screen_load(g_page_temp_eg_obj);
    ui.theme_screen = 2;
  } else if (active == g_page_temp_eg_obj && g_page_temp_og_obj) {
    lv_screen_load(g_page_temp_og_obj);
    ui.theme_screen = 3;
  } else if (active == g_page_temp_og_obj && g_page_temp_dg_obj) {
    lv_screen_load(g_page_temp_dg_obj);
    ui.theme_screen = 4;
  } else if (active == g_page_temp_dg_obj && ui.temp_diagram) {
    lv_screen_load(ui.temp_diagram);
    ui.theme_screen = 0;
  }
}

static void back2_btn_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  lv_obj_t *active = lv_screen_active();

  // PV-Themenwelt Loop (rückwärts)
  if (active == g_page_pv_diagram_obj && g_page_pv_wetter_obj) {
    lv_screen_load(g_page_pv_wetter_obj);
    ui.theme_screen = 0;
  } else if (active == g_page_pv_wetter_obj && g_page_pv_diagram_obj) {
    lv_screen_load(g_page_pv_diagram_obj);
    ui.theme_screen = 1;
  }
  // Verbrauch-Themenwelt Loop (rückwärts)
  else if (active == g_page_v_einstellung_obj && ui.verbrauch_diagram) {
    lv_screen_load(ui.verbrauch_diagram);
    ui.theme_screen = 0;
  } else if (active == ui.verbrauch_diagram && g_page_v_einstellung_obj) {
    lv_screen_load(g_page_v_einstellung_obj);
    ui.theme_screen = 1;
  }
  // Temperatur-Themenwelt Loop (rückwärts)
  else if (active == g_page_temp_dg_obj && g_page_temp_og_obj) {
    lv_screen_load(g_page_temp_og_obj);
    ui.theme_screen = 3;
  } else if (active == g_page_temp_og_obj && g_page_temp_eg_obj) {
    lv_screen_load(g_page_temp_eg_obj);
    ui.theme_screen = 2;
  } else if (active == g_page_temp_eg_obj && g_page_temp_ug_obj) {
    lv_screen_load(g_page_temp_ug_obj);
    ui.theme_screen = 1;
  } else if (active == g_page_temp_ug_obj && ui.temp_diagram) {
    lv_screen_load(ui.temp_diagram);
    ui.theme_screen = 0;
  }
}

static void pv_node_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (g_page_pv_wetter_obj) {
    lv_screen_load(g_page_pv_wetter_obj);
    ui.active_theme = static_cast<dash::UI::Theme>(1);
    ui.theme_screen = 0;
  }
}

static void home_node_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (ui.verbrauch_diagram) {
    lv_screen_load(ui.verbrauch_diagram);
    ui.active_theme = static_cast<dash::UI::Theme>(2);
    ui.theme_screen = 0;
  }
}

static void wp_node_event_handler(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_RELEASED && lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  if (ui.temp_diagram) {
    lv_screen_load(ui.temp_diagram);
    ui.active_theme = static_cast<dash::UI::Theme>(3);
    ui.theme_screen = 0;
  }
}

inline void build_bottom_nav(lv_obj_t *page, bool show) {
  if (!show) return;
  int btn_y = 444, btn_h = 36;
  ui.bottom_nav.back_btn = rounded_btn(page, 10, btn_y, 50, btn_h, "◄", FAINT);
  lv_obj_add_event_cb(ui.bottom_nav.back_btn, back2_btn_event_handler, LV_EVENT_RELEASED, nullptr);
  ui.bottom_nav.home_btn = rounded_btn(page, 215, btn_y, 50, btn_h, "⌂", FAINT);
  lv_obj_add_event_cb(ui.bottom_nav.home_btn, home_btn_event_handler, LV_EVENT_RELEASED, nullptr);
  ui.bottom_nav.next_btn = rounded_btn(page, 420, btn_y, 50, btn_h, "►", FAINT);
  lv_obj_add_event_cb(ui.bottom_nav.next_btn, next_btn_event_handler, LV_EVENT_RELEASED, nullptr);
}


inline std::array<Path, P_COUNT> paths;
inline std::vector<Flow> flows;

// Angezeigte (weich nachgeführte) Werte
struct Shown {
  float pv = 0, grid = 0, bat = 0, home = 0, rod = 0, soc = 0;
  float soc2 = 0;  // Zweiter Akku SOC
  float bat_slow = 0;  // für die Akku-Prognose, stark geglättet
};
inline Shown shown;

inline float boot_t = 99;  // Sekunden seit Start der Startanimation
inline bool booting = false;
inline float wave_front = 0, wave_back = 0;
inline uint32_t last_tick = 0;

// ---------------------------------------------------------------------------
// Zeit
// ---------------------------------------------------------------------------
inline bool time_valid() {
  if (demo_minutes >= 0)
    return true;
  return now_fn && now_fn().is_valid();
}
inline int now_minutes() {
  if (demo_minutes >= 0)
    return demo_minutes;
  if (!now_fn)
    return 0;
  auto t = now_fn();
  return t.is_valid() ? t.hour * 60 + t.minute : 0;
}

// ---------------------------------------------------------------------------
// Tagesverlauf (Seite 2): alle 15 min ein Mittelwert, übersteht Neustarts
// ---------------------------------------------------------------------------
struct History {
  uint32_t day = 0;
  uint16_t pv[96];
  uint16_t home[96];
  uint8_t soc[96];
  uint8_t valid[96];
};
inline History hist{};
inline esphome::ESPPreferenceObject hist_pref;
inline bool hist_loaded = false;
inline int hist_slot = -1;
inline float acc_pv = 0, acc_home = 0;
inline int acc_n = 0;

// ---------------------------------------------------------------------------
// Temperatur-Historie: alle 15 min ein Sample, speichert 36h (144 Samples)
// ---------------------------------------------------------------------------
struct TemperatureHistory {
  uint32_t day = 0;
  int8_t boiler[144];        // Boiler-Temperatur
  int8_t waepu_vl[144];      // WÄRMEPUMPE VL
  int8_t outdoor[144];       // Außentemperatur
  int8_t ug_bad[144];        // UG Bad ist
  int8_t ug_basteln[144];    // UG Basteln ist
  int8_t ug_gaste[144];      // UG Gäste ist
  int8_t ug_schlafen[144];   // UG Schlafen ist
  int8_t eg_wohnen[144];     // EG Wohnen ist
  int8_t eg_wc[144];         // EG WC ist
  int8_t og_ankleide[144];   // OG Ankleide ist
  int8_t og_bad[144];        // OG Bad ist
  int8_t og_buro[144];       // OG Büro ist
  int8_t og_schlafen[144];   // OG Schlafen ist
  int8_t dg_beratung[144];   // DG Beratung ist
  uint8_t valid[144];        // Gültig-Flag
  uint8_t zoom = 0;          // 0=36h, 1=12h, 2=4h (für zukünftige Zoom-Funktion)
};
inline TemperatureHistory temp_hist{};
inline esphome::ESPPreferenceObject temp_hist_pref;
inline bool temp_hist_loaded = false;
inline int temp_hist_slot = -1;

inline uint32_t day_key();  // Forward declaration

inline void temp_hist_clear(uint32_t day) {
  memset(&temp_hist, 0, sizeof temp_hist);
  temp_hist.day = day;
}

inline void temp_hist_sample() {
  if (!time_valid())
    return;
  uint32_t day = day_key();
  if (!temp_hist_loaded) {
    temp_hist_loaded = true;
    temp_hist_pref = esphome::global_preferences->make_preference<TemperatureHistory>(0x544D5048UL);
    if (!temp_hist_pref.load(&temp_hist) || temp_hist.day != day)
      temp_hist_clear(day);
  }
  if (temp_hist.day != day) {
    temp_hist_clear(day);
    temp_hist_slot = -1;
  }
  int slot = (now_minutes() / 15) % 144;
  if (temp_hist_slot >= 0 && slot != temp_hist_slot) {
    // System-Temperaturen
    temp_hist.boiler[temp_hist_slot] = (int8_t) std::clamp(nz(in.boiler_temp), -50.0f, 100.0f);
    temp_hist.waepu_vl[temp_hist_slot] = (int8_t) std::clamp(nz(in.waepu_vl_temp), -50.0f, 100.0f);
    temp_hist.outdoor[temp_hist_slot] = (int8_t) std::clamp(nz(in.outdoor_temp), -50.0f, 100.0f);
    
    // UG (4 Räume)
    temp_hist.ug_bad[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_ug_bad_ist), -50.0f, 100.0f);
    temp_hist.ug_basteln[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_ug_basteln_ist), -50.0f, 100.0f);
    temp_hist.ug_gaste[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_ug_gaste_ist), -50.0f, 100.0f);
    temp_hist.ug_schlafen[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_ug_schlafen_ist), -50.0f, 100.0f);
    
    // EG (2 Räume)
    temp_hist.eg_wohnen[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_eg_wohnen_ist), -50.0f, 100.0f);
    temp_hist.eg_wc[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_eg_wc_ist), -50.0f, 100.0f);
    
    // OG (4 Räume)
    temp_hist.og_ankleide[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_og_ankleide_ist), -50.0f, 100.0f);
    temp_hist.og_bad[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_og_bad_ist), -50.0f, 100.0f);
    temp_hist.og_buro[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_og_buro_ist), -50.0f, 100.0f);
    temp_hist.og_schlafen[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_og_schlafen_ist), -50.0f, 100.0f);
    
    // DG (1 Raum)
    temp_hist.dg_beratung[temp_hist_slot] = (int8_t) std::clamp(nz(in.climate_dg_beratung_ist), -50.0f, 100.0f);
    
    temp_hist.valid[temp_hist_slot] = 1;
    temp_hist_pref.save(&temp_hist);
  }
  temp_hist_slot = slot;
}

inline uint32_t day_key() {
  if (demo_minutes >= 0)
    return 1;
  auto t = now_fn();
  return t.year * 1000 + t.day_of_year;
}

inline void hist_clear(uint32_t day) {
  memset(&hist, 0, sizeof hist);
  hist.day = day;
}

inline void hist_sample() {
  if (!time_valid())
    return;
  uint32_t day = day_key();
  if (!hist_loaded) {
    hist_loaded = true;
    hist_pref = esphome::global_preferences->make_preference<History>(0x45484953UL);
    if (!hist_pref.load(&hist) || hist.day != day)
      hist_clear(day);
  }
  if (hist.day != day) {
    hist_clear(day);
    hist_slot = -1;
  }
  int slot = now_minutes() / 15;
  if (hist_slot >= 0 && slot != hist_slot && acc_n > 0) {
    hist.pv[hist_slot] = (uint16_t) std::clamp(acc_pv / acc_n, 0.0f, 60000.0f);
    hist.home[hist_slot] = (uint16_t) std::clamp(acc_home / acc_n, 0.0f, 60000.0f);
    hist.soc[hist_slot] = (uint8_t) std::clamp(nz(in.soc), 0.0f, 100.0f);
    hist.valid[hist_slot] = 1;
    hist_pref.save(&hist);
    acc_pv = acc_home = 0;
    acc_n = 0;
  }
  hist_slot = slot;
  if (in.online && !std::isnan(in.pv)) {
    acc_pv += std::max(in.pv, 0.0f);
    acc_home += std::max(nz(in.home), 0.0f);
    acc_n++;
  }
}

// ---------------------------------------------------------------------------
// Aufbau Seite 1
// ---------------------------------------------------------------------------
inline void build_sky(lv_obj_t *p) {
  ui.sky = box(p, 0, 0, 480, 200);
  lv_obj_set_style_bg_opa(ui.sky, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(ui.sky, hex(0x14171C), 0);
  lv_obj_set_style_bg_grad_color(ui.sky, hex(BG), 0);
  lv_obj_set_style_bg_grad_dir(ui.sky, LV_GRAD_DIR_VER, 0);

  for (int i = 0; i <= 40; i++) {
    float th = M_PI * (1 - i / 40.0f);
    ui.sky_pts[i] = {(lv_value_precise_t) lroundf(240 + 190 * cosf(th)), (lv_value_precise_t) lroundf(150 - 105 * sinf(th))};
  }
  ui.arc_full = lv_line_create(p);
  lv_line_set_points(ui.arc_full, ui.sky_pts.data(), 41);
  lv_obj_set_style_line_width(ui.arc_full, 1, 0);
  lv_obj_set_style_line_color(ui.arc_full, hex(C_PV), 0);
  lv_obj_set_style_line_opa(ui.arc_full, 50, 0);
  ui.arc_done = lv_line_create(p);
  lv_line_set_points(ui.arc_done, ui.sky_pts.data(), 1);
  lv_obj_set_style_line_width(ui.arc_done, 2, 0);
  lv_obj_set_style_line_color(ui.arc_done, hex(C_PV), 0);
  lv_obj_set_style_line_opa(ui.arc_done, 120, 0);
  lv_obj_set_style_line_rounded(ui.arc_done, true, 0);
  // Sonnenaufgang/Untergang nach oben auf PV-TAG-Höhe (y=112)
  ui.rise_lbl = label(p, font.f14, MUTED, 34, 112, 50, LV_TEXT_ALIGN_CENTER, "--:--");
  ui.set_lbl = label(p, font.f14, MUTED, 446, 112, 50, LV_TEXT_ALIGN_CENTER, "--:--");
  // Forecast today/tomorrow an alter Sonnenaufgang/Untergang-Position (y=158), grau wie Sonnenaufgang
  // today: linksbündig (x=34), tomorrow: rechtsbündig (x=471)
  ui.fc_today_lbl = label(p, font.f14, MUTED, 34, 158, 80, LV_TEXT_ALIGN_LEFT, "");
  ui.fc_tomorrow_lbl = label(p, font.f14, MUTED, 471, 158, 80, LV_TEXT_ALIGN_RIGHT, "");
  // Labels "heute"/"morgen" darunter (y=172), gleiche Ausrichtung
  ui.fc_today_txt = label(p, font.f10b, MUTED, 34, 172, 80, LV_TEXT_ALIGN_LEFT, "heute");
  ui.fc_tomorrow_txt = label(p, font.f10b, MUTED, 471, 172, 80, LV_TEXT_ALIGN_RIGHT, "morgen");
  ui.sun = image(p, img.sun, 0, 0);
  ui.moon = image(p, img.moon, 0, 0);
  lv_obj_add_flag(ui.moon, LV_OBJ_FLAG_HIDDEN);
}

inline void build_paths(lv_obj_t *p) {
  // Angepasst an neue Radien: PV.r=48, GRID.r=54, HOME.r=72, BAT.r=54, BOIL.r=40
  paths[P_PV_HOME] = make_line(240, 144, 240, 178);      // PV bottom (96+48) → Home top (250-72)
  paths[P_PV_GRID] = make_cubic(192, 96, 140, 96, 66, 150, 66, 196);  // PV left (240-48) → Grid right-top (66, 250-54)
  paths[P_PV_BAT] = make_cubic(288, 96, 360, 96, 414, 150, 414, 196);  // PV right (240+48) → Bat left-top (414, 250-54)
  paths[P_GRID_HOME] = make_line(120, 250, 168, 250);    // Grid right (66+54) → Home left (240-72)
  paths[P_BAT_HOME] = make_line(360, 250, 312, 250);     // Bat left (414-54) → Home right (240+72)
  paths[P_GRID_BAT] = make_cubic(66, 304, 66, 374, 414, 374, 414, 304); // Grid bottom (250+54) → Bat bottom (250+54)
  paths[P_HOME_BOIL] = make_line(240, 322, 240, 352);    // Home bottom (250+72) → Boil top (392-40)
  for (auto &pa : paths) {
    pa.glow = lv_line_create(p);
    lv_line_set_points(pa.glow, pa.pts.data(), pa.pts.size());
    lv_obj_set_style_line_width(pa.glow, 9, 0);
    lv_obj_set_style_line_rounded(pa.glow, true, 0);
    lv_obj_set_style_line_opa(pa.glow, 0, 0);
    pa.line = lv_line_create(p);
    lv_line_set_points(pa.line, pa.pts.data(), pa.pts.size());
    lv_obj_set_style_line_rounded(pa.line, true, 0);
  }
  flows = {
      {P_PV_HOME, false, D_PV, C_PV},       {P_PV_GRID, false, D_EXP, C_EXP},   {P_PV_BAT, false, D_PV, C_PV},
      {P_GRID_HOME, false, D_GRID, C_GRID}, {P_BAT_HOME, false, D_BAT, C_BAT},  {P_GRID_BAT, false, D_WHITE, 0xFFFFFF},
      {P_GRID_BAT, true, D_BAT, C_BAT},     {P_HOME_BOIL, false, D_BOIL, C_BOIL},
  };
  for (auto &f : flows) {
    int n = std::clamp((int) (paths[f.path].len / 34), 1, 6);
    for (int i = 0; i < n; i++) {
      Comet c;
      c.tail = disc(p, 0, 0, 2, f.color, 130);
      c.head = image(p, img.dot[f.dot], 0, 0);
      lv_obj_add_flag(c.tail, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(c.head, LV_OBJ_FLAG_HIDDEN);
      f.comets.push_back(c);
    }
  }
}

inline void build_nodes(lv_obj_t *p) {
  // PV
  ui.g_pv = box(p, 0, 0, 480, 480);
  lv_obj_remove_flag(ui.g_pv, LV_OBJ_FLAG_CLICKABLE);  // Container NICHT clickable (vermeidet Overlap-Probleme)
  {
    auto n = N_PV;
    ui.pv_disc = disc(ui.g_pv, n.x, n.y, n.r, DISC);
    ring_border(ui.pv_disc, C_PV, 50, 2);
    ui.pv_ring = arc(ui.g_pv, n.x, n.y, n.r, 4, C_PV, LV_OPA_COVER);
    // PV-Auslastungs-Gauge: äußerer Ring (Radius n.r + 8, Breite 6)
    ui.pv_util_gauge = arc(ui.g_pv, n.x, n.y, n.r + 8, 6, 0xFFFFFF, 40);
    lv_arc_set_rotation(ui.pv_util_gauge, 270);
    lv_arc_set_bg_angles(ui.pv_util_gauge, 0, 360);
    lv_arc_set_angles(ui.pv_util_gauge, 0, 0);
    lv_obj_set_style_arc_rounded(ui.pv_util_gauge, false, LV_PART_INDICATOR);
    ui.pv_icon = label(ui.g_pv, font.i28, C_PV, n.x, n.y - 42, 36, LV_TEXT_ALIGN_CENTER, "\U000F1A74");  // Sonne (i24→i28, y -38→-42)
    ui.pv_val = label(ui.g_pv, font.f24b, FG, n.x, n.y - 10, 90, LV_TEXT_ALIGN_CENTER, "--");  // f20b→f24b, w 76→90
    ui.pv_day = label(ui.g_pv, font.f12, MUTED, n.x, n.y + 16, 80, LV_TEXT_ALIGN_CENTER, "");  // f10b→f12, y +14→+16, w 70→80
    // PV-Knoten: NUR der Disc (Kreis) ist clickable
    lv_obj_add_flag(ui.pv_disc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.pv_disc, pv_node_event_handler, LV_EVENT_RELEASED, nullptr);
  }
  // Netz
  ui.g_grid = box(p, 0, 0, 480, 480);
  {
    auto n = N_GRID;
    ui.grid_disc = disc(ui.g_grid, n.x, n.y, n.r, DISC);
    ring_border(ui.grid_disc, C_GRID, 120, 2);
    ui.grid_icon = label(ui.g_grid, font.i24, C_GRID, n.x, n.y - 38, 36, LV_TEXT_ALIGN_CENTER, "\U000F0D3E");  // Blitz
    ui.grid_val = label(ui.g_grid, font.f24b, FG, n.x, n.y - 10, 100, LV_TEXT_ALIGN_CENTER, "--");  // f20b→f24b, w 88→100
    ui.grid_state = label(ui.g_grid, font.f12, MUTED, n.x, n.y + 16, 100, LV_TEXT_ALIGN_CENTER, "", 1);  // f10b→f12, y +14→+16, w 88→100
    label(ui.g_grid, font.i20_arrows, C_GRID, 14, n.y + n.r + 10, 20, LV_TEXT_ALIGN_LEFT, "\U000F0045");  // i16→i20_arrows, y +8→+10, w 16→20
    ui.grid_in = label(ui.g_grid, font.f14, MUTED, 34, n.y + n.r + 11, 44, LV_TEXT_ALIGN_LEFT, "--");  // f12→f14, x 30→34, y +9→+11, w 40→44
    label(ui.g_grid, font.i20_arrows, C_EXP, 66, n.y + n.r + 10, 20, LV_TEXT_ALIGN_LEFT, "\U000F005D");  // i16→i20_arrows, y +8→+10, w 16→20
    ui.grid_out = label(ui.g_grid, font.f14, MUTED, 86, n.y + n.r + 11, 66, LV_TEXT_ALIGN_LEFT, "--");  // f12→f14, x 82→86, y +9→+11, w 60→66
  }
  // Haus
  ui.g_home = box(p, 0, 0, 480, 480);
  lv_obj_remove_flag(ui.g_home, LV_OBJ_FLAG_CLICKABLE);  // Container NICHT clickable
  {
    auto n = N_HOME;
    image(ui.g_home, img.home_glow, n.x - 110, n.y - 110);  // -100→-110 für größeren Radius
    ui.home_disc = disc(ui.g_home, n.x, n.y, n.r, DISC);  // Speichern für Click-Handler
    lv_obj_t *bg = arc(ui.g_home, n.x, n.y, n.r - 1, 6, 0xFFFFFF, 16);
    lv_arc_set_angles(bg, 0, 360);
    const uint32_t cols[3] = {C_PV, C_BAT, C_GRID};
    for (int i = 0; i < 3; i++)
      ui.home_mix[i] = arc(ui.g_home, n.x, n.y, n.r - 1, 6, cols[i], LV_OPA_COVER);
    ui.home_icon = label(ui.g_home, font.i28, C_HOME, n.x, n.y - 42, 36, LV_TEXT_ALIGN_CENTER, "\U000F1904");  // Haus (i24→i28, y -38→-42)
    ui.home_val = label(ui.g_home, font.f24b, FG, n.x, n.y - 10, 130, LV_TEXT_ALIGN_CENTER, "--");  // f32b→f24b, y -19→-10, w 116→130
    ui.home_aut = label(ui.g_home, font.f12, MUTED, n.x, n.y + 16, 110, LV_TEXT_ALIGN_CENTER, "");  // f14→f12, y +22→+16, w 100→110
    // Haus-Knoten: NUR der Disc (Kreis) ist clickable
    lv_obj_add_flag(ui.home_disc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.home_disc, home_node_event_handler, LV_EVENT_RELEASED, nullptr);
  }
  // Akku (vereinheitlichte Struktur)
  ui.g_bat = box(p, 0, 0, 480, 480);
  {
    auto n = N_BAT;
    disc(ui.g_bat, n.x, n.y, n.r, DISC);
    ui.bat_wave_back = image(ui.g_bat, img.wave_back, n.x - 56, n.y - 56 + 112);  // Positionierung für volle Größe
    ui.bat_wave_front = image(ui.g_bat, img.wave_front, n.x - 56, n.y - 56 + 112);  // Positionierung für volle Größe
    for (auto &b : ui.bubbles) {
      b = disc(ui.g_bat, 0, 0, 2, 0xFFDCEB, 140);
      lv_obj_add_flag(b, LV_OBJ_FLAG_HIDDEN);
    }
    image(ui.g_bat, img.bat_mask, n.x - 56, n.y - 56);  // Maske für Clipping
    ui.bat_ring = disc(ui.g_bat, n.x, n.y, n.r, 0, LV_OPA_TRANSP);
    ring_border(ui.bat_ring, C_BAT, 140, 2);
    ui.bat_icon = label(ui.g_bat, font.i28, C_BAT, n.x, n.y - 42, 36, LV_TEXT_ALIGN_CENTER, "\U000F089F");  // Batterie (i24→i28, y -38→-42)
    ui.bat_soc = label(ui.g_bat, font.f24b, FG, n.x, n.y - 10, 100, LV_TEXT_ALIGN_CENTER, "--");  // f28b→f24b, y -30→-10, w 90→100
    ui.bat_pow = label(ui.g_bat, font.f12, MUTED, n.x, n.y + 16, 100, LV_TEXT_ALIGN_CENTER, "AKKU");  // f14→f12, y 2→+16, w 90→100
  }
  ui.bat_eta = label(p, font.f14, MUTED, N_BAT.x - 2, N_BAT.y + N_BAT.r + 11, 130, LV_TEXT_ALIGN_CENTER, "");  // f12→f14, y +9→+11, w 120→130
  // Warmwasser / Wärmepumpe
  ui.g_boil = box(p, 0, 0, 480, 480);
  lv_obj_remove_flag(ui.g_boil, LV_OBJ_FLAG_CLICKABLE);  // Container NICHT clickable
  {
    auto n = N_BOIL;
    
    // Gehäuse-Rahmen (Quadrat mit Rand) - 90x90 (n.x ± 45, n.y ± 45)
    lv_obj_t *housing = box(ui.g_boil, n.x - 45, n.y - 45, 90, 90);  // Quadrat um Knoten
    lv_obj_set_style_radius(housing, 8, 0);  // Leicht abgerundete Ecken
    lv_obj_set_style_bg_color(housing, hex(DISC), 0);  // Hintergrund
    lv_obj_set_style_border_color(housing, hex(C_BOIL), 0);  // Orange Rahmen
    lv_obj_set_style_border_width(housing, 2, 0);
    lv_obj_remove_flag(housing, LV_OBJ_FLAG_CLICKABLE);
    
    // Füße unten links
    lv_obj_t *foot_left = box(ui.g_boil, n.x - 45 + 8, n.y + 45 + 2, 12, 10);  // Kleines Quadrat
    lv_obj_set_style_radius(foot_left, 2, 0);
    lv_obj_set_style_bg_color(foot_left, hex(C_BOIL), 0);  // Orange
    lv_obj_remove_flag(foot_left, LV_OBJ_FLAG_CLICKABLE);
    
    // Füße unten rechts
    lv_obj_t *foot_right = box(ui.g_boil, n.x + 45 - 20, n.y + 45 + 2, 12, 10);  // Kleines Quadrat
    lv_obj_set_style_radius(foot_right, 2, 0);
    lv_obj_set_style_bg_color(foot_right, hex(C_BOIL), 0);  // Orange
    lv_obj_remove_flag(foot_right, LV_OBJ_FLAG_CLICKABLE);
    
    ui.boil_disc = disc(ui.g_boil, n.x, n.y, n.r, DISC);
    lv_obj_set_style_bg_grad_dir(ui.boil_disc, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_grad_color(ui.boil_disc, hex(DISC), 0);
    ring_border(ui.boil_disc, C_BOIL, 110, 2);
    
    // 3 Lüfterblätter als Arcs (r_außen=38, r_innen=27, Breite=11)
    for (int i = 0; i < 3; i++) {
      ui.fan_blades[i] = create_gauge_arc(ui.g_boil, n.x, n.y, 38, 11, 0x87CEEB, LV_OPA_COVER);  // hellblau/grau
      lv_arc_set_rotation(ui.fan_blades[i], 90);  // Start bei 0° (oben)
      lv_arc_set_bg_angles(ui.fan_blades[i], 0, 360);
      lv_obj_add_flag(ui.fan_blades[i], LV_OBJ_FLAG_HIDDEN);
    }
    
    for (auto &s : ui.sparks) {
      s = disc(ui.g_boil, 0, 0, 1, 0xFFC878, 200);
      lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
    }
    ui.boil_temp = label(ui.g_boil, font.f24b, FG, n.x + 2, n.y - 12, 70, LV_TEXT_ALIGN_CENTER, "--");  // f20b→f24b, w 60→70
    label(ui.g_boil, font.f12, MUTED, n.x + n.r + 12, n.y - 14, 80, LV_TEXT_ALIGN_LEFT, "WP", 1);  // f10b→f12, w 70→80
    ui.boil_rod = label(ui.g_boil, font.f14, MUTED, n.x + n.r + 12, n.y - 1, 80, LV_TEXT_ALIGN_LEFT, "");  // w 70→80
    // WP-Knoten: NUR der Disc (Kreis) ist clickable
    lv_obj_add_flag(ui.boil_disc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.boil_disc, wp_node_event_handler, LV_EVENT_RELEASED, nullptr);
  }
  // Wärmepumpe Heizung und Warmwasser Speicher (untere Ecken - kein Ring)
  ui.g_util = box(p, 0, 0, 480, 480);
  {
    ui.gas_icon = label(ui.g_util, font.i24, C_BOIL, 18, 382, 28, LV_TEXT_ALIGN_LEFT, "\U000F1AAF");  // Flamme (WP Heizung)
    ui.gas_val = label(ui.g_util, font.f24b, FG, 46, 376, 90, LV_TEXT_ALIGN_LEFT, "--");  // f16→f24b, y 380→376, w 80→90
    label(ui.g_util, font.f12, MUTED, 46, 398, 90, LV_TEXT_ALIGN_LEFT, "WP HEIZUNG", 1);  // f10b→f12
    ui.water_icon = label(ui.g_util, font.i24, C_WATER, 462, 382, 28, LV_TEXT_ALIGN_RIGHT, "\U000F09A0");  // Boiler (WW Speicher)
    ui.water_val = label(ui.g_util, font.f24b, FG, 434, 376, 90, LV_TEXT_ALIGN_RIGHT, "--");  // f16→f24b, y 380→376, w 80→90
    label(ui.g_util, font.f12, MUTED, 434, 398, 100, LV_TEXT_ALIGN_RIGHT, "WW SPEICHER", 1);  // f10b→f12
  }
}

inline void build_touch_handlers(lv_obj_t *p) {
  // OBSOLET: Event-Handler sind jetzt direkt in build_nodes() implementiert
  // Diese Funktion wird nicht mehr benötigt
}

inline void build_header(lv_obj_t *p) {
  // Uhrzeit: f36b (36px), links
  ui.clock = label(p, font.f36b, FG, 20, 8, 150, LV_TEXT_ALIGN_LEFT, "--:--");
  // Wochentag: f16 (16px), zentriert, grau
  ui.weekday = label(p, font.f16, MUTED, 240, 8, 280, LV_TEXT_ALIGN_CENTER, "");
  // Datum: f36b (36px), rechtsbündig, weiß
  ui.date = label(p, font.f36b, FG, 460, 8, 180, LV_TEXT_ALIGN_RIGHT, "");
  //ui.money = label(p, font.f24b, C_MONEY, 460, 12, 150, LV_TEXT_ALIGN_RIGHT, "");
  //ui.money_sub = label(p, font.f14, MUTED, 460, 42, 150, LV_TEXT_ALIGN_RIGHT, "heute gespart");
}

inline void build_banner(lv_obj_t *p) {
  ui.banner = box(p, 40, 480, 400, 28);
  lv_obj_set_style_radius(ui.banner, 14, 0);
  lv_obj_set_style_bg_color(ui.banner, hex(0x101318), 0);
  lv_obj_set_style_bg_opa(ui.banner, LV_OPA_COVER, 0);
  ring_border(ui.banner, C_PV, 110, 1);
  ui.banner_dot = disc(ui.banner, 16, 14, 3, C_PV);
  ui.banner_lbl = label(ui.banner, font.f14, FG, 28, 5, 360, LV_TEXT_ALIGN_LEFT, "");
}

inline void build_burst(lv_obj_t *p) {
  const uint32_t cols[5] = {C_BAT, C_PV, 0xFFFFFF, C_HOME, C_EXP};
  for (size_t i = 0; i < ui.burst.size(); i++) {
    ui.burst[i].o = disc(p, 0, 0, 2, cols[i % 5]);
    ui.burst[i].life = 0;
    lv_obj_add_flag(ui.burst[i].o, LV_OBJ_FLAG_HIDDEN);
  }
  ui.shock = disc(p, N_BAT.x, N_BAT.y, N_BAT.r, 0, LV_OPA_TRANSP);
  ring_border(ui.shock, C_BAT, 200, 3);
  lv_obj_add_flag(ui.shock, LV_OBJ_FLAG_HIDDEN);
}

// ---------------------------------------------------------------------------
// Aufbau Seite 2
// ---------------------------------------------------------------------------
// Y-Achse: symmetrisch-logarithmisch (symlog) von -5 kW bis +30 kW
// 0-Linie bei 0 kW, SOC: 0% = 0 kW, 100% = 30 kW
constexpr int CX0 = 50, CX1 = 452, CY0 = 359, CY1 = 150;
constexpr float CHART_KW_MIN = -5.0f;   // -5 kW (Einspeisung)
constexpr float CHART_KW_MAX = 30.0f;   // +30 kW (Bezug/Erzeugung)
constexpr float CHART_LINTHRESH = 0.1f; // linearer Bereich um 0 (±0.1 kW)

// Symlog-Transformation: log10(|x| + 1) mit Vorzeichen, skaliert auf [-5, 30]
inline float symlog_scale(float kw) {
  if (kw >= 0)
    return log10f(kw + 1.0f);
  else
    return -log10f(-kw + 1.0f);
}
inline float symlog_max() { return log10f(CHART_KW_MAX + 1.0f); }
inline float symlog_min() { return -log10f(-CHART_KW_MIN + 1.0f); }
inline float symlog_range() { return symlog_max() - symlog_min(); }

inline int chart_x(float slot) { return CX0 + (int) lroundf((CX1 - CX0) * slot / 96.0f); }

// kW -> Pixel-Y (symlog, -5 bis +30 kW)
inline int chart_y_kw(float kw) {
  float s = symlog_scale(std::clamp(kw, CHART_KW_MIN, CHART_KW_MAX));
  float t = (s - symlog_min()) / symlog_range(); // 0..1
  return CY0 - (int) lroundf((CY0 - CY1) * t);
}

// SOC 0..100% -> Pixel-Y (0% = 0 kW, 100% = 30 kW auf gleicher Skala)
inline int chart_ys(float soc) {
  float kw = std::clamp(soc, 0.0f, 100.0f) / 100.0f * CHART_KW_MAX; // 0..30 kW
  return chart_y_kw(kw);
}

// 0-Linie (0 kW) in Pixel-Y
inline int chart_y_zero() { return chart_y_kw(0.0f); }

inline lv_obj_t *line_obj(lv_obj_t *p, uint32_t col, int w, lv_opa_t opa = LV_OPA_COVER) {
  lv_obj_t *l = lv_line_create(p);
  lv_obj_set_style_line_width(l, w, 0);
  lv_obj_set_style_line_color(l, hex(col), 0);
  lv_obj_set_style_line_opa(l, opa, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  return l;
}

// ---------------------------------------------------------------------------
// Aufbau Seite 3: Temperaturdiagramm über 36h
// ---------------------------------------------------------------------------
constexpr int TX0 = 50, TX1 = 452, TY0 = 425, TY1 = 215;
constexpr float T_MIN = -15.0f, T_MAX = 65.0f;  // Temperaturbereich für das Diagramm
inline int temp_chart_x(int slot) { return TX0 + (int) lroundf((TX1 - TX0) * slot / 144.0f); }
inline int temp_chart_y(float temp) { 
  return TY0 - (int) lroundf((TY0 - TY1) * std::clamp((temp - T_MIN) / (T_MAX - T_MIN), 0.0f, 1.0f));
}

// Floor-Popup schließen
inline void close_floor_popup() {
  if (ui.popup_obj) {
    lv_obj_delete(ui.popup_obj);
    ui.popup_obj = nullptr;
    ui.popup_active_floor = -1;
  }
}

// Floor-Popup öffnen für eine bestimmte Etage (0=UG, 1=EG, 2=OG, 3=DG)
inline void show_floor_popup(int floor) {
  close_floor_popup();
  
  // Raum-Daten für jede Etage: {name, ist_wert, soll_wert}
  struct RoomData {
    const char *name;
    float *ist;
    float *soll;
  };
  
  RoomData rooms[4][4] = {
    // UG (4 Räume)
    {
      {"UG Bad", &in.climate_ug_bad_ist, &in.climate_ug_bad_soll},
      {"UG Basteln", &in.climate_ug_basteln_ist, &in.climate_ug_basteln_soll},
      {"UG Gäste", &in.climate_ug_gaste_ist, &in.climate_ug_gaste_soll},
      {"UG Schlafen", &in.climate_ug_schlafen_ist, &in.climate_ug_schlafen_soll}
    },
    // EG (2 Räume)
    {
      {"EG Wohnen", &in.climate_eg_wohnen_ist, &in.climate_eg_wohnen_soll},
      {"EG WC", &in.climate_eg_wc_ist, &in.climate_eg_wc_soll},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr}
    },
    // OG (4 Räume)
    {
      {"OG Ankleide", &in.climate_og_ankleide_ist, &in.climate_og_ankleide_soll},
      {"OG Bad", &in.climate_og_bad_ist, &in.climate_og_bad_soll},
      {"OG Büro", &in.climate_og_buro_ist, &in.climate_og_buro_soll},
      {"OG Schlafen", &in.climate_og_schlafen_ist, &in.climate_og_schlafen_soll}
    },
    // DG (1 Raum)
    {
      {"DG Beratung", &in.climate_dg_beratung_ist, &in.climate_dg_beratung_soll},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr}
    }
  };
  
  const char *floor_names[4] = {"UG", "EG", "OG", "DG"};
  int room_counts[4] = {4, 2, 4, 1};
  
  if (floor < 0 || floor >= 4) return;
  
  // Popup-Fenster (Modal, halbopak)
  ui.popup_obj = lv_obj_create(lv_screen_active());
  lv_obj_set_size(ui.popup_obj, 480, 480);
  lv_obj_set_pos(ui.popup_obj, 0, 0);
  lv_obj_set_style_bg_color(ui.popup_obj, hex(BG), 0);
  lv_obj_set_style_bg_opa(ui.popup_obj, 220, 0);
  lv_obj_set_style_border_width(ui.popup_obj, 0, 0);
  
  // Innere Popup-Box (weiße Rahmung)
  lv_obj_t *popup_box = lv_obj_create(ui.popup_obj);
  lv_obj_set_size(popup_box, 420, 380);
  lv_obj_set_pos(popup_box, 30, 50);
  lv_obj_set_style_bg_color(popup_box, hex(DISC), 0);
  lv_obj_set_style_bg_opa(popup_box, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(popup_box, 2, 0);
  lv_obj_set_style_border_color(popup_box, hex(MUTED), 0);
  lv_obj_set_style_radius(popup_box, 12, 0);
  
  // Titel (z. B. "UG")
  ui.popup_title = label(popup_box, font.f24b, FG, 210, 10, 100, LV_TEXT_ALIGN_CENTER, floor_names[floor]);
  
  // Tabellen-Header
  label(popup_box, font.f12, MUTED, 20, 45, 150, LV_TEXT_ALIGN_LEFT, "Raum");
  label(popup_box, font.f12, MUTED, 170, 45, 50, LV_TEXT_ALIGN_CENTER, "IST");
  label(popup_box, font.f12, MUTED, 230, 45, 50, LV_TEXT_ALIGN_CENTER, "SOLL");
  label(popup_box, font.f12, MUTED, 300, 45, 100, LV_TEXT_ALIGN_CENTER, "🔧");
  
  // Raum-Einträge
  int room_count = room_counts[floor];
  for (int i = 0; i < room_count; i++) {
    int y = 70 + i * 60;
    RoomData &r = rooms[floor][i];
    
    if (!r.name) break;
    
    // Raum-Name
    ui.popup_room_labels[i] = label(popup_box, font.f12, FG, 20, y, 150, LV_TEXT_ALIGN_LEFT, r.name);
    
    // IST und SOLL (werden später aktualisiert)
    char buf[32];
    snprintf(buf, sizeof buf, "%.1f°", nz(*r.ist));
    label(popup_box, font.f12, FG, 170, y, 50, LV_TEXT_ALIGN_CENTER, buf);
    
    snprintf(buf, sizeof buf, "%.1f°", nz(*r.soll));
    label(popup_box, font.f12, FG, 230, y, 50, LV_TEXT_ALIGN_CENTER, buf);
  }
  
  // "← Zurück" Button
  ui.popup_back_btn = rounded_btn(popup_box, 50, 320, 320, 40, "← Zurück", FAINT);
  
  ui.popup_active_floor = floor;
}

inline void build_temp_diagram(lv_obj_t *p) {
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "Temperatur");

  // Control-Buttons Reihe (verschoben nach oben, direkt unter Titel)
  ui.p3_control_btns[0] = rounded_btn(p, 22, 50, 50, 36, "-", FAINT);   // Zoom out
  ui.p3_control_btns[1] = rounded_btn(p, 78, 50, 50, 36, "+", FAINT);   // Zoom in
  ui.p3_control_btns[2] = rounded_btn(p, 134, 50, 50, 36, "⚙", FAINT);  // Settings
  ui.p3_control_btns[3] = rounded_btn(p, 190, 50, 50, 36, "?", FAINT);  // Info

  // Raster und Achsen für Temperatur-Diagramm mit Skala: 15er-Schritte von -15° bis 60°
  const float scale_temps[6] = {-15.0f, 0.0f, 15.0f, 30.0f, 45.0f, 60.0f};
  for (int i = 0; i < 6; i++) {
    float temp = scale_temps[i];
    int y = temp_chart_y(temp);

    // 0°-Linie: dicker und heller (speziell hervorgehoben)
    if (temp == 0.0f) {
      lv_obj_t *g = box(p, TX0, y, TX1 - TX0, 2);
      lv_obj_set_style_bg_color(g, hex(0x00CCFF), 0);  // Cyan für 0°-Linie
      lv_obj_set_style_bg_opa(g, 80, 0);
    } else {
      lv_obj_t *g = box(p, TX0, y, TX1 - TX0, 1);
      lv_obj_set_style_bg_color(g, hex(0xFFFFFF), 0);
      lv_obj_set_style_bg_opa(g, 16, 0);
    }

    char buf[8];
    snprintf(buf, sizeof buf, "%.0f°C", temp);
    label(p, font.f14, MUTED, TX0 - 8, y - 8, 30, LV_TEXT_ALIGN_RIGHT, buf);
  }

  // X-Achse: Zeit-Labels für 36h (Y-Position reduziert: TY0 + 8 → TY0 + 2)
  static const char *xlab[5] = {"0h", "9h", "18h", "27h", "36h"};
  for (int h = 0; h <= 4; h++)
    label(p, font.f14, MUTED, temp_chart_x((h * 144) / 4), TY0 + 2, 50, LV_TEXT_ALIGN_CENTER, xlab[h]);

  // Temperatur-Linien mit neuen Farben
  // Farben: Boiler (Orange), WÄPU VL (GELB), Außen (Cyan), UG Bad (Grün), EG Wohnen (Rot), DG Beratung (Lila)
  const uint32_t colors[6] = {0xFF6A2B, 0xFFD700, 0x33D6FF, 0x2EE6A6, 0xFF3D3D, 0xB57BFF};
  const char *names[6] = {"Boiler", "WÄPU VL", "Außen", "UG Bad", "EG Wohnen", "DG Beratung"};

  ui.p3_boiler_line = line_obj(p, colors[0], 2);
  ui.p3_waepu_line = line_obj(p, colors[1], 2);
  ui.p3_outdoor_line = line_obj(p, colors[2], 2);
  ui.p3_ug_bad_line = line_obj(p, colors[3], 2);
  ui.p3_eg_wohnen_line = line_obj(p, colors[4], 2);
  ui.p3_dg_beratung_line = line_obj(p, colors[5], 2);

  // Legende unten mit dynamischen Temperatur-Werten
  // Y-Position 2 Zeilen tiefer: 439 → 420 (Platz für Buttons unten)
  int x = 10;
  for (int i = 0; i < 6; i++) {
    lv_obj_t *b = box(p, x, 420, 10, 2);
    lv_obj_set_style_bg_color(b, hex(colors[i]), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    // Label mit Platzhalter, wird in update_temp_diagram() aktualisiert
    // Breite reduziert: 90 → 70, um kompakt zu bleiben
    ui.p3_legend_labels[i] = label(p, font.f12, MUTED, x + 14, 415, 70, LV_TEXT_ALIGN_LEFT, names[i]);
    x += 78;
  }
  // Bottom Navigation Buttons
  build_bottom_nav(p);
}

inline void build_floor_screen(lv_obj_t *p, int floor) {
  const char *floor_names[4] = {"UG", "EG", "OG", "DG"};
  int room_counts[4] = {4, 2, 4, 1};
  
  // === Oben: Zeit, Wochentag, Datum (wie auf Seite 1) ===
  char buf[64];
  
  // Zeit (Font.f36b, wie Seite 1)
  int m = now_minutes();
  dashboard::fmt_clock(buf, sizeof buf, m);
  label(p, font.f36b, FG, 20, 8, 150, LV_TEXT_ALIGN_LEFT, buf);  // Zeit - großer Font wie Seite 1
  
  // Wochentag (Font.f16, zentriert wie Seite 1)
  auto t = now_fn();
  static const char *const wd[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
  snprintf(buf, sizeof buf, "%s", wd[(t.day_of_week + 6) % 7]);
  label(p, font.f16, MUTED, 240, 8, 280, LV_TEXT_ALIGN_CENTER, buf);  // Wochentag - wie Seite 1
  
  // Datum (Font.f36b, rechts wie Seite 1)
  snprintf(buf, sizeof buf, "%02d.%02d.", t.day_of_month, t.month);
  label(p, font.f36b, FG, 460, 8, 180, LV_TEXT_ALIGN_RIGHT, buf);  // Datum - großer Font wie Seite 1
  

  // Raum-Daten
  struct RoomData {
    const char *name;
    float *ist;
    float *soll;
  };
  
  RoomData rooms[4][4] = {
    // UG (4 Räume)
    {
      {"Bad", &in.climate_ug_bad_ist, &in.climate_ug_bad_soll},
      {"Basteln", &in.climate_ug_basteln_ist, &in.climate_ug_basteln_soll},
      {"Gäste", &in.climate_ug_gaste_ist, &in.climate_ug_gaste_soll},
      {"Schlafen", &in.climate_ug_schlafen_ist, &in.climate_ug_schlafen_soll}
    },
    // EG (2 Räume)
    {
      {"Wohnen", &in.climate_eg_wohnen_ist, &in.climate_eg_wohnen_soll},
      {"WC", &in.climate_eg_wc_ist, &in.climate_eg_wc_soll},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr}
    },
    // OG (4 Räume)
    {
      {"Ankleide", &in.climate_og_ankleide_ist, &in.climate_og_ankleide_soll},
      {"Bad", &in.climate_og_bad_ist, &in.climate_og_bad_soll},
      {"Büro", &in.climate_og_buro_ist, &in.climate_og_buro_soll},
      {"Schlafen", &in.climate_og_schlafen_ist, &in.climate_og_schlafen_soll}
    },
    // DG (1 Raum)
    {
      {"Beratung", &in.climate_dg_beratung_ist, &in.climate_dg_beratung_soll},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr},
      {nullptr, nullptr, nullptr}
    }
  };
  
  // Raum-Karten mit Gauges
  int room_count = room_counts[floor];
  for (int i = 0; i < room_count; i++) {
    int card_y = 70 + i * 82;  // Abstände reduziert (90→82, da Kachel um 8px kleiner)
    
    RoomData &r = rooms[floor][i];
    if (!r.name) break;
    
    // Card-Box mit abgerundeten Ecken und Schatten
    lv_obj_t *card = box(p, 22, card_y, 416, 72);  // Höhe reduziert: 80→72 (8px kleiner)
    lv_obj_set_style_bg_color(card, hex(DISC), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, 12, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, hex(FAINT), 0);
    // Schatten: 3px unten und rechts
    lv_obj_set_style_shadow_width(card, 6, 0);  // 4→6px für bessere Sichtbarkeit
    lv_obj_set_style_shadow_offset_x(card, 3, 0);
    lv_obj_set_style_shadow_offset_y(card, 3, 0);
    lv_obj_set_style_shadow_spread(card, 1, 0);  // Spread für weicheren Schatten
    lv_obj_set_style_shadow_color(card, hex(0xFF6A2B), 0);  // Heizstab-Orange
    lv_obj_set_style_shadow_opa(card, LV_OPA_60, 0);  // 50%→60%
    
    // === LINKE SEITE: Temperatur-Gauge (Arc) ===
    int gauge_cx = 80, gauge_cy = card_y + 40, gauge_r = 37;  // gauge_r: 33→37 (+4px vom Durchmesser), cy: +4px nach unten
    
    float ist_temp = nz(*r.ist);
    
    // Farbkodierung für Gauge-Arc
    uint32_t gauge_color = C_HOME;  // Grün als Default
    if (ist_temp < 18.0f)
      gauge_color = 0x33D6FF;  // Cyan - zu kalt
    else if (ist_temp > 22.0f)
      gauge_color = 0xFFA500;  // Orange - zu warm
    
    // Glow-Hintergrund (voller Bereich, sehr helles grau zur Referenz)
    lv_obj_t *glow_arc = create_gauge_arc(p, gauge_cx, gauge_cy, gauge_r, 8, 0x444444, LV_OPA_10);
    
    // Hintergrund-Arc (volle Skala 15-25°C, grau, 270°) - VOLLSTÄNDIGER RING
    lv_obj_t *bg_arc = create_gauge_arc(p, gauge_cx, gauge_cy, gauge_r, 4, MUTED, LV_OPA_50);
    arc_span(bg_arc, 0, 270);  // Vollständiger 270° Arc
    
    // Gauge-Arc mit Temperaturwert (von 15 bis 25°C mapped auf 0-270°)
    int arc_start = 0;
    int arc_end = (int) std::clamp((ist_temp - 15.0f) / 10.0f * 270.0f, 0.0f, 270.0f);
    lv_obj_t *gauge_arc = create_gauge_arc(p, gauge_cx, gauge_cy, gauge_r, 6, gauge_color, LV_OPA_COVER);
    arc_span(gauge_arc, arc_start, arc_end);
    
    // Speichern für spätere Updates
    ui.floor_room_arc[floor][i] = gauge_arc;
    
    // SOLL-Temperatur oben mittig über Arc (kleiner Font) - 8px nach unten
    snprintf(buf, sizeof buf, "%.1f", nz(*r.soll));
    ui.floor_room_soll_label[floor][i] = label(p, font.f12, MUTED, gauge_cx, card_y + 16, 50, LV_TEXT_ALIGN_CENTER, buf);
    
    // IST-Temperatur-Text im Arc (ohne Einheit, ohne °)
    snprintf(buf, sizeof buf, "%.1f", ist_temp);
    ui.floor_room_ist_label[floor][i] = label(p, font.f20b, FG, gauge_cx, card_y + 28, 50, LV_TEXT_ALIGN_CENTER, buf);
    
    // Skala-Markierungen: 1°C Schritte von 15-25°C (11 Markierungen)
    // Verlängert bis zum grauen Arc (gauge_r-8 statt gauge_r-9) und 4px breit (statt 3px)
    for (int temp_step = 0; temp_step <= 10; temp_step++) {
      int angle = (temp_step * 270) / 10;  // 0-270° verteilt auf 10 Schritte
      
      // Markierung als kleiner Arc (4px breit) - reicht bis zum grauen Arc
      lv_obj_t *tick_arc = create_gauge_arc(p, gauge_cx, gauge_cy, gauge_r - 8, 4, MUTED, LV_OPA_80);  // gauge_r-8, 4px breit
      arc_span(tick_arc, angle, angle + 2);  // 2° Breite
    }
    
    // Skala-Labels und Einheit unten um den Arc herum - nach außen verschoben
    // Links: 15
    label(p, font.f12, MUTED, gauge_cx - 36, gauge_cy + 20, 20, LV_TEXT_ALIGN_CENTER, "15");
    // Mitte unten: °C (unterhalb IST-Temperatur)
    label(p, font.f12, MUTED, gauge_cx, gauge_cy + 20, 20, LV_TEXT_ALIGN_CENTER, "°C");
    // Rechts: 25
    label(p, font.f12, MUTED, gauge_cx + 36, gauge_cy + 20, 20, LV_TEXT_ALIGN_CENTER, "25");
    
    // === MITTE: Raum-Name mit Floor-Name ===
    int mid_x = 150;
    char room_full_name[64];
    snprintf(room_full_name, sizeof room_full_name, "%s %s", floor_names[floor], r.name);  // z.B. "UG Bad"
    label(p, font.f20b, FG, mid_x, card_y + 8, 150, LV_TEXT_ALIGN_LEFT, room_full_name);
    
    // === RECHTE SEITE: Status-Button ===
    int btn_x = 370, btn_y = card_y + 36;  // Zentriert in rechter Hälfte, vertikal mittig
    lv_obj_t *status_btn = disc(p, btn_x, btn_y, 20, 0x00AA00);
    label(p, font.f12, FG, btn_x, btn_y - 2, 40, LV_TEXT_ALIGN_CENTER, "●");  // Smaller bullet point
    
    // Speichern für Kompatibilität
    ui.floor_room_ist[floor][i] = gauge_arc;
    ui.floor_room_soll[floor][i] = ui.floor_room_soll_label[floor][i];
  }
  
  // Restliche Slots auf nullptr setzen
  for (int i = room_count; i < 4; i++) {
    ui.floor_room_arc[floor][i] = nullptr;
    ui.floor_room_ist_label[floor][i] = nullptr;
    ui.floor_room_soll_label[floor][i] = nullptr;
    ui.floor_room_ist[floor][i] = nullptr;
    ui.floor_room_soll[floor][i] = nullptr;
  }

  // Bottom Navigation Buttons
  build_bottom_nav(p);
}

inline void build_verbrauch_diagram(lv_obj_t *p) {
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "Heute");
  ui.p2_sub = label(p, font.f14, MUTED, 458, 22, 260, LV_TEXT_ALIGN_RIGHT, "");  // f12→f14
  const char *names[4] = {"PV", "VERBRAUCH", "AUTARKIE", "EINSPEISUNG"};
  const uint32_t cols[4] = {C_PV, C_HOME, FG, C_EXP};
  for (int i = 0; i < 4; i++) {
    int x = 22 + i * 112;
    ui.p2_val[i] = label(p, font.f24b, FG, x, 58, 110, LV_TEXT_ALIGN_LEFT, "--");  // f20b→f24b
    lv_obj_t *bar = box(p, x, 92, 14, 3);
    lv_obj_set_style_bg_color(bar, hex(cols[i]), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    label(p, font.f12, MUTED, x + 20, 86, 90, LV_TEXT_ALIGN_LEFT, names[i], 1);  // f10b→f12
  }
  // Raster und Achsen (symlog: -5 bis +30 kW)
  // Haupt-Ticks: -5, -2, -1, -0.5, 0, 1, 2, 5, 10, 20, 30
  static const float yticks[] = {-5, -2, -1, -0.5, 0, 1, 2, 5, 10, 20, 30};
  static const char *ytick_labels[] = {"-5", "-2", "-1", "-0,5", "0", "1", "2", "5", "10", "20", "30"};
  for (size_t k = 0; k < sizeof(yticks)/sizeof(yticks[0]); k++) {
    int y = chart_y_kw(yticks[k]);
    lv_obj_t *g = box(p, CX0, y, CX1 - CX0, 1);
    lv_obj_set_style_bg_color(g, hex(0xFFFFFF), 0);
    // 0-Linie dicker und heller
    if (yticks[k] == 0.0f) {
      lv_obj_set_style_bg_opa(g, 80, 0);
      lv_obj_set_style_bg_color(g, hex(0x888888), 0);
    } else {
      lv_obj_set_style_bg_opa(g, 16, 0);
    }
    label(p, font.f12, MUTED, CX0 - 8, y - 7, 30, LV_TEXT_ALIGN_RIGHT, ytick_labels[k]);
  }
  label(p, font.f12, MUTED, CX0 - 8, CY1 - 24, 30, LV_TEXT_ALIGN_RIGHT, "kW");
  static const char *xlab[5] = {"00:00", "06:00", "12:00", "18:00", "24:00"};
  for (int h = 0; h <= 4; h++)
    label(p, font.f12, MUTED, chart_x(h * 24), CY0 + 8, 50, LV_TEXT_ALIGN_CENTER, xlab[h]);  // f12→f14
  // PV als Fläche aus schmalen Säulen
  for (int i = 0; i < 96; i++) {
    int x0 = chart_x(i), x1 = chart_x(i + 1);
    ui.p2_bars[i] = box(p, x0, chart_y_zero(), x1 - x0, 0);
    lv_obj_set_style_bg_color(ui.p2_bars[i], hex(C_PV), 0);
    lv_obj_set_style_bg_grad_color(ui.p2_bars[i], hex(0x3A2A08), 0);
    lv_obj_set_style_bg_grad_dir(ui.p2_bars[i], LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(ui.p2_bars[i], 150, 0);
    lv_obj_add_flag(ui.p2_bars[i], LV_OBJ_FLAG_HIDDEN);
  }
  // Linien: PV, Verbrauch, Netzbezug, Einspeisung, Akku-SOC
  ui.p2_pv_line = line_obj(p, C_PV, 2);
  ui.p2_home_line = line_obj(p, C_HOME, 2);
  ui.p2_grid_in_line = line_obj(p, C_GRID, 2);   // Netzbezug (positiv)
  ui.p2_grid_out_line = line_obj(p, C_EXP, 2);   // Einspeisung (negativ)
  ui.p2_soc_line = line_obj(p, C_BAT, 2, 200);
  ui.p2_soc_lbl = label(p, font.f12, C_BAT, 0, 0, 70, LV_TEXT_ALIGN_LEFT, "");  // f12→f14
  ui.p2_now = box(p, 0, CY1 - 6, 1, CY0 - CY1 + 6);
  lv_obj_set_style_bg_color(ui.p2_now, hex(0xFFFFFF), 0);
  lv_obj_set_style_bg_opa(ui.p2_now, 90, 0);
  ui.p2_now_lbl = label(p, font.f12, FG, 0, CY1 - 24, 50, LV_TEXT_ALIGN_CENTER, "jetzt");  // f12→f14
  // Legende (erweitert um Netzbezug/Einspeisung) - kompakt in zwei Zeilen
  const char *leg[5] = {"PV", "Verbrauch", "Netzbezug", "Einspeisung", "Akku %"};
  const uint32_t lcol[5] = {C_PV, C_HOME, C_GRID, C_EXP, C_BAT};
  // Zeile 1: PV, Verbrauch, Netzbezug
  int x = 20;
  int y = 406;
  for (int i = 0; i < 3; i++) {
    lv_obj_t *b = box(p, x, y, 12, 3);
    lv_obj_set_style_bg_color(b, hex(lcol[i]), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    label(p, font.f12, MUTED, x + 16, y - 4, 70, LV_TEXT_ALIGN_LEFT, leg[i]);
    x += i == 0 ? 50 : 95;
  }
  // Zeile 2: Einspeisung, Akku %
  x = 20;
  y = 420;
  for (int i = 3; i < 5; i++) {
    lv_obj_t *b = box(p, x, y, 12, 3);
    lv_obj_set_style_bg_color(b, hex(lcol[i]), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    label(p, font.f12, MUTED, x + 16, y - 4, 70, LV_TEXT_ALIGN_LEFT, leg[i]);
    x += 100;
  }
  // Bottom Navigation Buttons
  build_bottom_nav(p);
}

// PV-Themenwelt: Wetter-Screen
inline void build_pv_wetter(lv_obj_t *p) {
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "PV - Wetter");
  label(p, font.f20b, MUTED, 22, 100, 400, LV_TEXT_ALIGN_LEFT, "Wettervorhersage");
  label(p, font.f14, MUTED, 22, 150, 400, LV_TEXT_ALIGN_LEFT, "(Noch nicht implementiert)");
  build_bottom_nav(p);
}

// PV-Themenwelt: Diagramm-Screen
inline void build_pv_diagram(lv_obj_t *p) {
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "PV - Diagramm");
  label(p, font.f20b, MUTED, 22, 100, 400, LV_TEXT_ALIGN_LEFT, "PV-Ertragsdiagramm");
  label(p, font.f14, MUTED, 22, 150, 400, LV_TEXT_ALIGN_LEFT, "(Noch nicht implementiert)");
  build_bottom_nav(p);
}

// Verbrauch-Themenwelt: Einstellungen-Screen
inline void build_v_einstellung(lv_obj_t *p) {
  label(p, font.f24b, FG, 22, 14, 120, LV_TEXT_ALIGN_LEFT, "Verbrauch - Einstellungen");
  label(p, font.f20b, MUTED, 22, 100, 400, LV_TEXT_ALIGN_LEFT, "Verbrauch-Einstellungen");
  label(p, font.f14, MUTED, 22, 150, 400, LV_TEXT_ALIGN_LEFT, "(Noch nicht implementiert)");
  build_bottom_nav(p);
}

// FPS-Tracking (Leistungsdiagnose)
inline uint32_t fps_frames = 0, fps_busy = 0, fps_t0 = 0, fps_window = 0, fps_flush = 0, fps_f0 = 0;
inline uint64_t fps_px = 0;

inline void fps_init() {
  lv_display_t *d = lv_display_get_default();
  lv_display_add_event_cb(d, [](lv_event_t *e) {
    fps_t0 = lv_tick_get();
    auto *disp = (lv_display_t *) lv_event_get_target(e);
    for (uint32_t i = 0; i < disp->inv_p; i++)
      if (!disp->inv_area_joined[i])
        fps_px += (uint64_t) lv_area_get_width(&disp->inv_areas[i]) * lv_area_get_height(&disp->inv_areas[i]);
  }, LV_EVENT_RENDER_START, nullptr);
  lv_display_add_event_cb(d, [](lv_event_t *) {
    fps_frames++;
    fps_busy += lv_tick_elaps(fps_t0);
  }, LV_EVENT_RENDER_READY, nullptr);
  lv_display_add_event_cb(d, [](lv_event_t *) { fps_f0 = lv_tick_get(); }, LV_EVENT_FLUSH_START, nullptr);
  lv_display_add_event_cb(d, [](lv_event_t *) { fps_flush += lv_tick_elaps(fps_f0); }, LV_EVENT_FLUSH_FINISH, nullptr);
  fps_window = lv_tick_get();
  if (cfg.show_fps) {
    ui.fps = label(lv_layer_top(), font.f12, MUTED, 6, 462, 220, LV_TEXT_ALIGN_LEFT, "-- fps");
  }
}

inline void fps_update() {
  uint32_t ms = lv_tick_elaps(fps_window);
  if (ms < 900)
    return;
  float fps = fps_frames * 1000.0f / ms;
  float per = fps_frames ? (float) fps_busy / fps_frames : 0;
  float copy = fps_frames ? (float) fps_flush / fps_frames : 0;
  float share = fps_frames ? 100.0f * fps_px / fps_frames / (480.0f * 480.0f) : 0;
  char buf[64];
  snprintf(buf, sizeof buf, "%d fps · %.1f ms (Kopie %.1f) · %d %%", (int) lroundf(fps), per, copy,
           (int) lroundf(share));
  dashboard::comma(buf);
  if (ui.fps)
    set_text(ui.fps, buf);
  if (cfg.show_fps)
    ESP_LOGI("dash", "%s", buf);
  fps_frames = fps_busy = fps_flush = 0;
  fps_px = 0;
  fps_window = lv_tick_get();
}

// ---------------------------------------------------------------------------
// Aufbau gesamt
// ---------------------------------------------------------------------------
inline void build(lv_obj_t *page1, lv_obj_t *page2, lv_obj_t *page3,
                  lv_obj_t *page_temp_ug, lv_obj_t *page_temp_eg, lv_obj_t *page_temp_og, lv_obj_t *page_temp_dg,
                  lv_obj_t *page_pv_wetter, lv_obj_t *page_pv_diagram, lv_obj_t *page_v_einstellung) {
  // Globale Referenzen setzen für Event-Handler
  g_page_temp_diagram_obj = page3;
  g_page_temp_ug_obj = page_temp_ug;
  g_page_temp_eg_obj = page_temp_eg;
  g_page_temp_og_obj = page_temp_og;
  g_page_temp_dg_obj = page_temp_dg;
  g_page_pv_wetter_obj = page_pv_wetter;
  g_page_pv_diagram_obj = page_pv_diagram;
  g_page_v_einstellung_obj = page_v_einstellung;

  ui.page = page1;
  ui.verbrauch_diagram = page2;
  ui.temp_diagram = page3;

  // Alle Pages vorbereiten
  for (lv_obj_t *p : {page1, page2, page3, page_temp_ug, page_temp_eg, page_temp_og, page_temp_dg,
                      page_pv_wetter, page_pv_diagram, page_v_einstellung}) {
    lv_obj_set_style_bg_color(p, hex(BG), 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(p, LV_SCROLLBAR_MODE_OFF);
  }

  // Dashboard (page1) aufbauen
  build_sky(page1);
  build_paths(page1);
  build_nodes(page1);
  // Pfade NACH Nodes in den Vordergrund holen (z-Order Fix)
  for (auto &pa : paths) {
    lv_obj_move_foreground(pa.line);
    lv_obj_move_foreground(pa.glow);
  }
  // Battery Wave & Bubbles VOR Pfade holen (z-Order Fix)
  lv_obj_move_foreground(ui.bat_wave_back);
  lv_obj_move_foreground(ui.bat_wave_front);
  for (auto &b : ui.bubbles) lv_obj_move_foreground(b);
  build_touch_handlers(page1);
  build_header(page1);
  build_banner(page1);
  build_burst(page1);

  // Today-Screen (page2)
  build_verbrauch_diagram(page2);

  // Temperature-Screen (page3)
  build_temp_diagram(page3);

  // Floor-Screens (pages 4-7)
  build_floor_screen(page_temp_ug, 0);  // UG
  build_floor_screen(page_temp_eg, 1);  // EG
  build_floor_screen(page_temp_og, 2);  // OG
  build_floor_screen(page_temp_dg, 3);  // DG

  // PV-Themenwelt Screens
  build_pv_wetter(page_pv_wetter);
  build_pv_diagram(page_pv_diagram);

  // Verbrauch-Settings Screen
  build_v_einstellung(page_v_einstellung);

  for (int i = 0; i < 3; i++) {
    ui.dots[i] = box(lv_layer_top(), 0, 472, 4, 4);
    lv_obj_set_style_radius(ui.dots[i], 2, 0);
    lv_obj_set_style_bg_color(ui.dots[i], hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui.dots[i], LV_OPA_COVER, 0);
  }
  fps_init();
  last_tick = esphome::millis();
}

// Startanimation: Leitungen zeichnen sich, dann erscheinen die Knoten nacheinander
inline void start_boot() {
  boot_t = 0;
  booting = true;
  for (lv_obj_t *g : {ui.g_pv, ui.g_grid, ui.g_home, ui.g_bat, ui.g_boil, ui.g_util, ui.bat_eta})
    lv_obj_add_flag(g, LV_OBJ_FLAG_HIDDEN);
  for (auto &pa : paths) {
    pa.shown = 1;
    lv_line_set_points(pa.line, pa.pts.data(), 1);
  }
}

inline void boot_step() {
  if (!booting)
    return;
  float lp = std::clamp((boot_t - 0.15f) / 1.0f, 0.0f, 1.0f);
  for (auto &pa : paths) {
    int n = std::max(1, (int) lroundf(lp * (pa.pts.size() - 1)) + 1);
    if (n != pa.shown) {
      pa.shown = n;
      lv_line_set_points(pa.line, pa.pts.data(), n);
    }
  }
  const float at[] = {0.2f, 0.35f, 0.5f, 0.65f, 0.8f, 0.95f, 0.95f};
  lv_obj_t *g[] = {ui.g_pv, ui.g_grid, ui.g_home, ui.g_bat, ui.g_boil, ui.g_util, ui.bat_eta};
  for (int i = 0; i < 7; i++)
    if (boot_t >= at[i])
      set_visible(g[i], true);
  if (boot_t > 1.3f)
    booting = false;
}

// ---------------------------------------------------------------------------
// Takt (alle ~33 ms, nur wenn Seite 1 sichtbar ist)
// ---------------------------------------------------------------------------
inline void party() {
  ui.shock_t = 0;
  for (size_t i = 0; i < ui.burst.size(); i++) {
    auto &b = ui.burst[i];
    float a = (float) i / ui.burst.size() * 2 * M_PI + (esphome::random_float() - 0.5f) * 0.4f;
    float v = 70 + esphome::random_float() * 150;
    b.x = N_BAT.x;
    b.y = N_BAT.y;
    b.vx = cosf(a) * v;
    b.vy = sinf(a) * v - 40;
    b.life = 1;
  }
}

inline void step_flows(float dt) {
  float pv = std::max(shown.pv, 0.0f);
  auto f = dashboard::split_flows(pv, shown.grid, shown.bat, std::isnan(in.home) ? NAN : shown.home);
  const float power[] = {f.pv_home, f.pv_grid, f.pv_battery, f.grid_home, f.battery_home, f.grid_battery,
                         f.battery_grid, shown.rod};
  bool live = in.online && !booting;
  std::array<int, P_COUNT> active{};
  std::array<uint32_t, P_COUNT> col{};
  for (size_t i = 0; i < flows.size(); i++) {
    auto &fl = flows[i];
    fl.power = live ? power[i] : 0;
    fl.on = fl.on ? fl.power > cfg.threshold * 0.5f : fl.power > cfg.threshold;
    if (fl.on) {
      active[fl.path] = 1;
      col[fl.path] = fl.color;
    }
  }
  // Leitungen: ruhig = schwach, aktiv = hell mit Schein
  for (int p = 0; p < P_COUNT; p++) {
    auto &pa = paths[p];
    // ruhig in der Farbe des ersten Flusses auf dieser Leitung
    uint32_t c = col[p];
    if (!active[p])
      for (auto &fl : flows)
        if (fl.path == p) {
          c = fl.color;
          break;
        }
    // Netz <-> Akku ist selten aktiv und kreuzt unten: ruhig ganz ausgeblendet
    if (pa.state != active[p] || pa.color != c) {
      pa.state = active[p];
      pa.color = c;
      lv_obj_set_style_line_color(pa.line, hex(c), 0);
      lv_obj_set_style_line_opa(pa.line, active[p] ? 110 : (p == P_GRID_BAT ? 0 : 28), 0);
      lv_obj_set_style_line_width(pa.line, active[p] ? 3 : 2, 0);
      lv_obj_set_style_line_color(pa.glow, hex(c), 0);
      lv_obj_set_style_line_opa(pa.glow, active[p] ? 26 : 0, 0);
    }
  }
  // Kometen
  for (auto &fl : flows) {
    auto &pa = paths[fl.path];
    if (!fl.on) {
      for (auto &c : fl.comets) {
        set_visible(c.head, false);
        set_visible(c.tail, false);
      }
      continue;
    }
    float k = std::clamp(fl.power / cfg.full_speed, 0.0f, 1.0f);
    float speed = 28 + 120 * k;
    float spacing = 95 - 61 * sqrtf(k);
    int n = std::clamp((int) (pa.len / spacing), 1, (int) fl.comets.size());
    fl.ofs = fmodf(fl.ofs + speed * dt, pa.len);
    for (int i = 0; i < (int) fl.comets.size(); i++) {
      auto &c = fl.comets[i];
      if (i >= n) {
        set_visible(c.head, false);
        set_visible(c.tail, false);
        continue;
      }
      float d = fmodf(fl.ofs + i * pa.len / n, pa.len);
      auto place = [&](lv_obj_t *o, float dd, int half) {
        if (dd < 0) {
          set_visible(o, false);
          return;
        }
        float x, y;
        path_at(pa, fl.rev ? pa.len - dd : dd, x, y);
        set_pos(o, (int) lroundf(x) - half, (int) lroundf(y) - half);
        set_visible(o, true);
      };
      place(c.head, d, 10);
      place(c.tail, d - 8, 2);
    }
  }
}

inline void step_battery(float dt) {
  // Kombinierter SOC für Anzeige
  float soc = 0;
  float main_cap = cfg.capacity_kwh;
  float bat2_usable = cfg.battery2_usable_kwh;
  float total_cap = main_cap + bat2_usable;
  if (!std::isnan(shown.soc) && !std::isnan(shown.soc2)) {
    soc = (main_cap * shown.soc + bat2_usable * shown.soc2) / total_cap;
  } else if (!std::isnan(shown.soc)) {
    soc = shown.soc;
  } else if (!std::isnan(shown.soc2)) {
    soc = shown.soc2;
  }
  soc = std::clamp(soc, 0.0f, 100.0f);
  bool full = soc >= 99.5f;
  wave_front = fmodf(wave_front + dt * (full ? 6 : 15), 48);
  wave_back = fmodf(wave_back + dt * (full ? 4 : 9), 64);
  
  // Wasserstand: Kreis r = 54 um N_BAT mit angepasster Höhenberechnung
  int center_x = N_BAT.x;
  int center_y = N_BAT.y;
  int radius = 54;
  int level = center_y + radius - (int) lroundf(2 * radius * soc / 100);
  
  // Wave-Position relativ zu N_BAT - 56 (da Wellen 112px groß sind)
  int wave_offset_x = center_x - 56;
  int wave_offset_y = center_y - 56;
  
  set_pos(ui.bat_wave_back, wave_offset_x + 5 - 64 + (int) wave_back, wave_offset_y + 112 + level - 4);
  set_pos(ui.bat_wave_front, wave_offset_x + 5 - (int) wave_front, wave_offset_y + 112 + level - 3);
  
  bool charging = shown.bat < -cfg.threshold && in.online;
  static float bub[5] = {0.1f, 0.35f, 0.6f, 0.8f, 0.95f};
  static const float bx[5] = {-26, -11, 4, 17, 30};  // angepasst an größeren Radius
  for (int i = 0; i < 5; i++) {
    if (!charging || level > center_y + radius) {
      set_visible(ui.bubbles[i], false);
      continue;
    }
    bub[i] += dt * (0.3f + 0.08f * i) * (0.6f + std::clamp(-shown.bat / 4000, 0.0f, 1.0f));
    if (bub[i] > 1)
      bub[i] -= 1;
    int y = center_y + radius - (int) ((2 * radius) * bub[i]);
    float half = sqrtf(std::max(0.0f, 48.0f * 48.0f - (y - center_y) * (y - center_y)));
    int x = center_x + (int) std::clamp(bx[i], -half + 4, half - 4);
    set_pos(ui.bubbles[i], x - 2, y - 2);
    set_visible(ui.bubbles[i], y > level + 3);
  }
}

inline void step_boiler(float dt) {
  bool heating = shown.rod > 200 && in.online;  // WP: > 200 W zum Aktivieren
  
  // 3-flügeliger Lüfter mit Rotation
  static float rotation = 0;
  if (heating) {
    // Rotation mit 30% Geschwindigkeit (108°/sec = 1/3 Umdrehung pro Sekunde)
    rotation = fmodf(rotation + dt * 108.0f, 360.0f);
  } else {
    // Wenn nicht aktiv, langsam wieder auf 0 zurückfahren
    rotation *= 0.95f;
  }
  
  // 3 Lüfterblätter als Arcs mit Rotation
  // Jedes Blatt: 5° breit, 120° Abstand, r_außen=38, r_innen=27
  static const float blade_angles[3] = {0, 120, 240};  // 3 Blätter mit 120° Abstand
  static const int blade_width = 5;  // 5° Breite pro Blatt
  
  for (int i = 0; i < 3; i++) {
    float angle_start = blade_angles[i] + rotation;
    int arc_start = (int)angle_start;
    int arc_end = arc_start + blade_width;
    
    // Arc-Rotation: 90° bedeutet, dass 0° oben ist
    arc_span(ui.fan_blades[i], arc_start, arc_end);
    set_visible(ui.fan_blades[i], heating);
  }
  
  // Alte Sparks verstecken (bleiben vorerst für Kompatibilität)
  for (auto &s : ui.sparks) {
    lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
  }
}

inline void step_burst(float dt) {
  if (ui.shock_t >= 0) {
    ui.shock_t += dt;
    int r = N_BAT.r + (int) (ui.shock_t * 150);
    float a = std::clamp(1 - ui.shock_t / 0.8f, 0.0f, 1.0f);
    lv_obj_set_pos(ui.shock, N_BAT.x - r, N_BAT.y - r);
    lv_obj_set_size(ui.shock, 2 * r, 2 * r);
    lv_obj_set_style_border_opa(ui.shock, (lv_opa_t) (a * 200), 0);
    set_visible(ui.shock, a > 0);
    if (a <= 0)
      ui.shock_t = -1;
  }
  for (auto &b : ui.burst) {
    if (b.life <= 0)
      continue;
    b.vy += 120 * dt;
    b.vx *= 0.985f;
    b.x += b.vx * dt;
    b.y += b.vy * dt;
    b.life -= dt * 0.7f;
    bool vis = b.life > 0 && b.x > 0 && b.x < 478 && b.y > 0 && b.y < 478;
    if (vis)
      set_pos(b.o, (int) b.x - 2, (int) b.y - 2);
    set_visible(b.o, vis);
  }
}

// Zahlen, die weich mitlaufen (bei jedem Takt; Text nur bei Änderung)
inline void step_numbers() {
  char buf[24];
  // PV
  if (shown.pv > 15 || !in.online)
    fmt_power(buf, sizeof buf, shown.pv);
  else
    snprintf(buf, sizeof buf, "ruht");
  set_text(ui.pv_val, buf);
  // Netz
  fmt_power(buf, sizeof buf, shown.grid);
  set_text(ui.grid_val, buf);
  // Haus
  fmt_power(buf, sizeof buf, shown.home);
  set_text(ui.home_val, buf);
  // Akku - kombinierter SOC
  float soc_combined = 0;
  float main_cap = cfg.capacity_kwh;
  float bat2_usable = cfg.battery2_usable_kwh;
  float total_cap = main_cap + bat2_usable;
  if (!std::isnan(shown.soc) && !std::isnan(shown.soc2)) {
    soc_combined = (main_cap * shown.soc + bat2_usable * shown.soc2) / total_cap;
  } else if (!std::isnan(shown.soc)) {
    soc_combined = shown.soc;
  } else if (!std::isnan(shown.soc2)) {
    soc_combined = shown.soc2;
  }
  snprintf(buf, sizeof buf, "%d %%", (int) lroundf(std::clamp(soc_combined, 0.0f, 100.0f)));
  set_text(ui.bat_soc, buf);
  // Kombinierte Akku-Leistung: Hauptakku + Zweiter Akku (Entladung - Ladung)
  float bat_combined = shown.bat + nz(in.bat2_discharge_power) - nz(in.bat2_charge_power);
  if (std::fabs(bat_combined) > cfg.threshold) {
    char p[16];
    fmt_power(p, sizeof p, bat_combined);
    snprintf(buf, sizeof buf, "%s%s", bat_combined < 0 ? "+" : "−", p);
  } else {
    snprintf(buf, sizeof buf, "AKKU");
  }
  set_text(ui.bat_pow, buf);
}

inline void tick() {
  uint32_t now = esphome::millis();
  float dt = std::min((now - last_tick) / 1000.0f, 0.1f);
  last_tick = now;
  boot_t = std::min(boot_t + dt, 99.0f);
  // weich nachführen (Zeitkonstante ~0,4 s)
  float k = 1 - expf(-dt * 2.5f);
  bool on = in.online;
  shown.pv += ((on ? nz(in.pv) : 0) - shown.pv) * k;
  shown.grid += ((on ? nz(in.grid) : 0) - shown.grid) * k;
  shown.bat += ((on ? nz(in.bat) : 0) - shown.bat) * k;
  shown.home += ((on ? nz(in.home) : 0) - shown.home) * k;
  shown.rod += ((on ? nz(in.import_grid_kwh) : 0) - shown.rod) * k;  // WP: Netzbezug-Leistung in W
  shown.soc += (nz(in.soc) - shown.soc) * k;
  shown.soc2 += (nz(in.soc2) - shown.soc2) * k;  // Zweiter Akku SOC

  // SH5 PV-Tagesertrag selbst integrieren (W → kWh)
  // dt in Sekunden → Wh = W * dt/3600 → kWh = W * dt/3600000
  if (on && !std::isnan(in.sh5_pv_power) && in.sh5_pv_power > 0) {
    in.pv_day += nz(in.sh5_pv_power) * dt / 3600000.0f;
  }

  // Tageswerte für Akku 2 kommen direkt aus HA-Sensoren (Tages-kWh, resettet täglich)
  // Keine Integration nötig - Bindings aktualisieren bat2_discharge_day / bat2_charge_day direkt

  // Akku voll -> einmal feiern
  static bool was_full = true;
  bool full = in.online && !std::isnan(in.soc) && shown.soc >= 99.4f;
  if (full && !was_full && !booting)
    party();
  was_full = full || booting || std::isnan(in.soc);

  boot_step();
  step_flows(dt);
  step_battery(dt);
  step_boiler(dt);
  step_burst(dt);
  step_numbers();

  // Hinweis-Punkt pulsiert
  float pulse = 0.6f + 0.4f * sinf(now / 1000.0f * 3);
  lv_obj_set_style_bg_opa(ui.banner_dot, (lv_opa_t) (255 * pulse), 0);
  // Gas/Wasser-Symbol pulsiert, solange der Zähler läuft
  float up = 0.55f + 0.45f * (0.5f + 0.5f * sinf(now / 1000.0f * 4));
  lv_obj_set_style_text_opa(ui.gas_icon, (lv_opa_t) (255 * (dashboard::gas_activity.active() && on ? up : 0.55f)), 0);
  lv_obj_set_style_text_opa(ui.water_icon,
                            (lv_opa_t) (255 * (dashboard::water_activity.active() && on ? up : 0.55f)), 0);
}

// ---------------------------------------------------------------------------
// Langsamer Takt (1 s): Texte, Ringe, Sonne, Stimmung, Hinweis, Verlauf
// ---------------------------------------------------------------------------
struct Hint {
  std::string text;
  uint32_t color;
};
inline std::string hint_text;
inline uint32_t mood_color = 0, mood_candidate = 0;
inline uint32_t mood_since = 0;

inline Hint make_hint() {
  char buf[96], p[16];
  float feed = std::max(-nz(in.grid), 0.0f);
  float pv = nz(in.pv), soc = nz(in.soc);
  if (!in.online)
    return {"Keine Verbindung zu Home Assistant", MUTED};
  if (soc >= 99 && feed > 500) {
    fmt_power(p, sizeof p, feed);
    snprintf(buf, sizeof buf, "Akku voll · %s gehen ins Netz", p);
    return {buf, C_BAT};
  }
  if (feed > 1500) {
    fmt_power(p, sizeof p, feed);
    snprintf(buf, sizeof buf, "%s Überschuss · guter Moment für die Waschmaschine", p);
    return {buf, C_PV};
  }
  if (nz(in.rod) > 300) {
    fmt_power(p, sizeof p, in.rod);
    snprintf(buf, sizeof buf, "Heizstab macht Warmwasser mit %s Sonnenstrom", p);
    return {buf, C_BOIL};
  }
  float today = nz(in.pv_day) + nz(in.hoy_day);
  // forecast_today jetzt oben links statt im Banner (auskommentiert)
  // if (pv > 50 && !std::isnan(in.forecast_today) && in.forecast_today > 0) {
  //   char a[16], b[16];
  //   dashboard::fmt_num(a, sizeof a, today, 1, "");
  //   dashboard::fmt_num(b, sizeof b, in.forecast_today, 1, " kWh");
  //   snprintf(buf, sizeof buf, "Heute %s von %s Sonne erwartet", a, b);
  //   return {buf, C_PV};
  // }
  // forecast_tomorrow auskommentiert (wird jetzt oben angezeigt)
  // if (!std::isnan(in.forecast_tomorrow) && pv <= 50) {
  //   char b[16];
  //   dashboard::fmt_num(b, sizeof b, in.forecast_tomorrow, 0, " kWh");
  //   if (nz(in.bat) > 80)
  //     snprintf(buf, sizeof buf, "Akku versorgt das Haus · morgen %s Sonne", b);
  //   else
  //     snprintf(buf, sizeof buf, "Morgen %s Sonne erwartet", b);
  //   return {buf, nz(in.bat) > 80 ? C_BAT : C_GRID};
  // }
  return {"", MUTED};
}

inline void show_hint(const Hint &h) {
  if (h.text == hint_text)
    return;
  hint_text = h.text;
  if (h.text.empty()) {
    lv_obj_set_y(ui.banner, 480);
    return;
  }
  lv_label_set_text(ui.banner_lbl, h.text.c_str());
  lv_obj_update_layout(ui.banner_lbl);
  lv_point_t sz;
  lv_text_get_size(&sz, h.text.c_str(), font.f14, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  int w = std::min((int) sz.x + 44, 440);
  lv_obj_set_width(ui.banner, w);
  lv_obj_set_x(ui.banner, 240 - w / 2);
  lv_obj_set_width(ui.banner_lbl, w - 36);
  ring_border(ui.banner, h.color, 110, 1);
  lv_obj_set_style_bg_color(ui.banner_dot, hex(h.color), 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, ui.banner);
  lv_anim_set_values(&a, 480, 432);
  lv_anim_set_duration(&a, 420);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&a, [](void *o, int32_t v) { lv_obj_set_y((lv_obj_t *) o, v); });
  lv_anim_start(&a);
}

inline void update_sky() {
  int m = now_minutes();
  int rise = 469, set = 1116;
  if (demo_minutes < 0) {
    int64_t r = dashboard::parse_iso(in.next_rising), s = dashboard::parse_iso(in.next_setting);
    if (r > 0) {
      auto t = esphome::ESPTime::from_epoch_local((time_t) r);
      rise = t.hour * 60 + t.minute;
    }
    if (s > 0) {
      auto t = esphome::ESPTime::from_epoch_local((time_t) s);
      set = t.hour * 60 + t.minute;
    }
  }
  bool day = m >= rise && m <= set;
  float s = day ? (float) (m - rise) / std::max(set - rise, 1)
                : (float) ((m - set + 1440) % 1440) / std::max(1440 - set + rise, 1);
  s = std::clamp(s, 0.0f, 1.0f);
  char a[8], b[8];
  dashboard::fmt_clock(a, sizeof a, day ? rise : set);
  dashboard::fmt_clock(b, sizeof b, day ? set : rise);
  set_text(ui.rise_lbl, a);
  set_text(ui.set_lbl, b);
  // Forecast today/tomorrow an y=158
  if (!std::isnan(in.forecast_today) && in.forecast_today > 0) {
    char fc[16];
    dashboard::fmt_num(fc, sizeof fc, in.forecast_today, 1, " kWh");
    set_text(ui.fc_today_lbl, fc);
  } else {
    set_text(ui.fc_today_lbl, "");
  }
  if (!std::isnan(in.forecast_tomorrow) && in.forecast_tomorrow > 0) {
    char fc[16];
    dashboard::fmt_num(fc, sizeof fc, in.forecast_tomorrow, 0, " kWh");
    set_text(ui.fc_tomorrow_lbl, fc);
  } else {
    set_text(ui.fc_tomorrow_lbl, "");
  }
  float th = M_PI * (1 - s);
  int x = (int) lroundf(240 + 190 * cosf(th)), y = (int) lroundf(150 - 105 * sinf(th));
  set_visible(ui.sun, day);
  set_visible(ui.moon, !day);
  if (day)
    set_pos(ui.sun, x - 28, y - 28);
  else
    set_pos(ui.moon, x - 16, y - 16);
  static int last_day = -1;
  if (last_day != (int) day) {
    last_day = day;
    uint32_t c = day ? C_PV : 0x9FB4D6;
    lv_obj_set_style_line_color(ui.arc_full, hex(c), 0);
    lv_obj_set_style_line_color(ui.arc_done, hex(c), 0);
  }
  int n = 1 + (int) lroundf(s * 40);
  static int last_n = -1;
  if (n != last_n) {
    last_n = n;
    lv_line_set_points(ui.arc_done, ui.sky_pts.data(), n);
  }
}

// Stimmung: Farbe oben im Himmel. Wechselt erst, wenn ein Zustand 20 s anhält
// (eine große Fläche neu zu zeichnen kostet einmalig Zeit, ständiges Umfärben ruckelt).
inline void update_mood() {
  float grid = nz(in.grid), bat = nz(in.bat);
  uint32_t c = 0x14171C;
  if (!in.online)
    c = 0x14171C;
  else if (grid < -800)
    c = 0x3A2A0A;  // Einspeisung: golden
  else if (bat > 300)
    c = 0x2E0F24;  // Akku versorgt: magenta
  else if (grid > 300)
    c = 0x0C2238;  // Netzbezug: blau
  else if (nz(in.pv) > 300)
    c = 0x2A220E;  // Sonne deckt das Haus
  uint32_t now = esphome::millis();
  if (c != mood_candidate) {
    mood_candidate = c;
    mood_since = now;
  }
  static bool was_online = false;
  bool first = mood_color == 0 || (in.online && !was_online);
  was_online = in.online;
  if (c != mood_color && (first || now - mood_since > 20000)) {
    mood_color = c;
    lv_obj_set_style_bg_color(ui.sky, hex(c), 0);
  }
}

inline void update_verbrauch_diagram() {
  char buf[32];
  float pv_day = nz(in.pv_day) + nz(in.hoy_day);
  dashboard::fmt_num(buf, sizeof buf, pv_day, 1, " kWh");
  set_text(ui.p2_val[0], buf);
  
  // Verwende neue SH5-Sensoren für Grid-Import/Export (falls verfügbar), sonst Fallback auf alte Sensoren
  float grid_imported = std::isnan(in.grid_imported_day) ? nz(in.import_day) : nz(in.grid_imported_day);
  float grid_exported = std::isnan(in.grid_exported_day) ? nz(in.export_day) : nz(in.grid_exported_day);
  float home = nz(in.home_day);
  
  // Fallback: Wenn home_day nicht verfügbar (NaN/0), berechne aus Bilanz
  if (home < 0.01f) {
    float bat_charge = nz(in.charge_day);
    float bat_discharge = std::max(nz(in.discharge_day), 0.0f);
    home = std::max(pv_day - bat_charge - grid_exported + bat_discharge + grid_imported, 0.0f);
  }
  
  dashboard::fmt_num(buf, sizeof buf, home, 1, " kWh");
  set_text(ui.p2_val[1], buf);
  int aut = home > 0.05f ? (int) lroundf(std::clamp(100 * (1 - grid_imported / home), 0.0f, 100.0f)) : 0;
  snprintf(buf, sizeof buf, "%d %%", aut);
  set_text(ui.p2_val[2], buf);
  dashboard::fmt_num(buf, sizeof buf, grid_exported, 1, " kWh");
  set_text(ui.p2_val[3], buf);
  if (!std::isnan(in.forecast_today)) {
    char f[16];
    dashboard::fmt_num(f, sizeof f, in.forecast_today, 1, " kWh");
    snprintf(buf, sizeof buf, "Prognose PV %s", f);
    set_text(ui.p2_sub, buf);
  }
  int n = 0, last = -1;
  for (int i = 0; i < 96; i++) {
    if (!hist.valid[i]) {
      set_visible(ui.p2_bars[i], false);
      continue;
    }
    // PV: Watts -> kW, dann symlog
    float pv_kw = hist.pv[i] / 1000.0f;
    int y_pv = chart_y_kw(pv_kw);
    int h = chart_y_zero() - y_pv;  // Höhe von 0-Linie aus
    lv_obj_set_y(ui.p2_bars[i], y_pv);
    lv_obj_set_height(ui.p2_bars[i], std::abs(h));
    set_visible(ui.p2_bars[i], pv_kw > 0.01f);
    float x = chart_x(i + 0.5f);
    ui.p2_pv_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) y_pv};
    // Verbrauch: Watts -> kW
    float home_kw = hist.home[i] / 1000.0f;
    ui.p2_home_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) chart_y_kw(home_kw)};
    // Netzbezug/Einspeisung schätzen (ohne Batt.: grid = home - pv)
    float grid_kw = (hist.home[i] - hist.pv[i]) / 1000.0f;
    float grid_in_kw = std::max(grid_kw, 0.0f);   // Netzbezug (positiv)
    float grid_out_kw = std::min(grid_kw, 0.0f);  // Einspeisung (negativ)
    ui.p2_grid_in_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) chart_y_kw(grid_in_kw)};
    ui.p2_grid_out_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) chart_y_kw(grid_out_kw)};
    // SOC: 0% = 0 kW, 100% = 30 kW
    ui.p2_soc_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) chart_ys(hist.soc[i])};
    n++;
    last = i;
  }
  lv_line_set_points(ui.p2_pv_line, ui.p2_pv_pts.data(), n);
  lv_line_set_points(ui.p2_home_line, ui.p2_home_pts.data(), n);
  lv_line_set_points(ui.p2_grid_in_line, ui.p2_grid_in_pts.data(), n);
  lv_line_set_points(ui.p2_grid_out_line, ui.p2_grid_out_pts.data(), n);
  lv_line_set_points(ui.p2_soc_line, ui.p2_soc_pts.data(), n);
  if (last >= 0) {
    snprintf(buf, sizeof buf, "Akku %d %%", hist.soc[last]);
    set_text(ui.p2_soc_lbl, buf);
    set_pos(ui.p2_soc_lbl, std::min((int) ui.p2_soc_pts[n - 1].x + 6, 400), (int) ui.p2_soc_pts[n - 1].y + 2);
  }
  set_visible(ui.p2_soc_lbl, last >= 0);
  int nx = chart_x(now_minutes() / 15.0f);
  set_pos(ui.p2_now, nx, CY1 - 6);
  set_pos(ui.p2_now_lbl, nx - 25, CY1 - 24);
}

inline void update_temp_diagram() {
  char buf[64];
  int n = 0;
  for (int i = 0; i < 144; i++) {
    if (!temp_hist.valid[i])
      continue;
    float x = temp_chart_x(i);
    ui.p3_boiler_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.boiler[i])};
    ui.p3_waepu_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.waepu_vl[i])};
    ui.p3_outdoor_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.outdoor[i])};
    ui.p3_ug_bad_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.ug_bad[i])};
    ui.p3_eg_wohnen_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.eg_wohnen[i])};
    ui.p3_dg_beratung_pts[n] = {(lv_value_precise_t) x, (lv_value_precise_t) temp_chart_y(temp_hist.dg_beratung[i])};
    n++;
  }
  lv_line_set_points(ui.p3_boiler_line, ui.p3_boiler_pts.data(), n);
  lv_line_set_points(ui.p3_waepu_line, ui.p3_waepu_pts.data(), n);
  lv_line_set_points(ui.p3_outdoor_line, ui.p3_outdoor_pts.data(), n);
  lv_line_set_points(ui.p3_ug_bad_line, ui.p3_ug_bad_pts.data(), n);
  lv_line_set_points(ui.p3_eg_wohnen_line, ui.p3_eg_wohnen_pts.data(), n);
  lv_line_set_points(ui.p3_dg_beratung_line, ui.p3_dg_beratung_pts.data(), n);
  
  // Update Legende mit aktuellen Temperaturwerten
  if (!std::isnan(in.boiler_temp)) {
    snprintf(buf, sizeof buf, "Boiler: %.0f°", in.boiler_temp);
    set_text(ui.p3_legend_labels[0], buf);
  }
  if (!std::isnan(in.waepu_vl_temp)) {
    snprintf(buf, sizeof buf, "WÄPU: %.0f°", in.waepu_vl_temp);
    set_text(ui.p3_legend_labels[1], buf);
  }
  if (!std::isnan(in.outdoor_temp)) {
    snprintf(buf, sizeof buf, "Außen: %.0f°", in.outdoor_temp);
    set_text(ui.p3_legend_labels[2], buf);
  }
  if (!std::isnan(in.climate_ug_bad_ist)) {
    snprintf(buf, sizeof buf, "UG Bad: %.0f°", in.climate_ug_bad_ist);
    set_text(ui.p3_legend_labels[3], buf);
  }
  if (!std::isnan(in.climate_eg_wohnen_ist)) {
    snprintf(buf, sizeof buf, "EG Wohnen: %.0f°", in.climate_eg_wohnen_ist);
    set_text(ui.p3_legend_labels[4], buf);
  }
  if (!std::isnan(in.climate_dg_beratung_ist)) {
    snprintf(buf, sizeof buf, "DG Beratung: %.0f°", in.climate_dg_beratung_ist);
    set_text(ui.p3_legend_labels[5], buf);
  }
}

inline void update_dots() {
  lv_obj_t *active = lv_screen_active();
  int active_page = (active == ui.verbrauch_diagram) ? 1 : (active == ui.temp_diagram) ? 2 : 0;
  
  for (int i = 0; i < 3; i++) {
    bool on = (i == active_page);
    int w = on ? 10 : 4;
    int x = 230 + i * 12 - (on ? 3 : 0);
    if (lv_obj_get_width(ui.dots[i]) != w || lv_obj_get_x(ui.dots[i]) != x) {
      lv_obj_set_size(ui.dots[i], w, 4);
      lv_obj_set_x(ui.dots[i], x);
      lv_obj_set_style_bg_opa(ui.dots[i], on ? 200 : 60, 0);
    }
  }
}

inline void slow_tick();

// Update Floor-Screens: Raumtemperaturen aktualisieren
inline void update_floor_screens() {
  // Raum-Daten: Floor index, Raum index, IST-Wert pointer, SOLL-Wert pointer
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
    {0, 2, &in.climate_ug_gaste_ist, &in.climate_ug_gaste_soll},
    {0, 3, &in.climate_ug_schlafen_ist, &in.climate_ug_schlafen_soll},
    // EG (2 Räume)
    {1, 0, &in.climate_eg_wohnen_ist, &in.climate_eg_wohnen_soll},
    {1, 1, &in.climate_eg_wc_ist, &in.climate_eg_wc_soll},
    // OG (4 Räume)
    {2, 0, &in.climate_og_ankleide_ist, &in.climate_og_ankleide_soll},
    {2, 1, &in.climate_og_bad_ist, &in.climate_og_bad_soll},
    {2, 2, &in.climate_og_buro_ist, &in.climate_og_buro_soll},
    {2, 3, &in.climate_og_schlafen_ist, &in.climate_og_schlafen_soll},
    // DG (1 Raum)
    {3, 0, &in.climate_dg_beratung_ist, &in.climate_dg_beratung_soll}
  };
  
  char buf[32];
  for (const auto &r : rooms) {
    float ist_temp = nz(*r.ist);
    float soll_temp = nz(*r.soll);
    
    // Update IST-Temperatur Text-Label
    if (ui.floor_room_ist_label[r.floor][r.room]) {
      snprintf(buf, sizeof buf, "%.1f", ist_temp);
      set_text(ui.floor_room_ist_label[r.floor][r.room], buf);
    }
    
    // Update SOLL-Temperatur Text-Label
    if (ui.floor_room_soll_label[r.floor][r.room]) {
      snprintf(buf, sizeof buf, "%.1f", soll_temp);
      set_text(ui.floor_room_soll_label[r.floor][r.room], buf);
    }
    
    // Update Gauge-Arc basierend auf IST-Temperatur
    if (ui.floor_room_arc[r.floor][r.room]) {
      lv_obj_t *gauge_arc = ui.floor_room_arc[r.floor][r.room];
      
      // Farbkodierung für Gauge-Arc
      uint32_t gauge_color = C_HOME;  // Grün als Default
      if (ist_temp < 18.0f)
        gauge_color = 0x33D6FF;  // Cyan - zu kalt
      else if (ist_temp > 22.0f)
        gauge_color = 0xFFA500;  // Orange - zu warm
      
      lv_obj_set_style_arc_color(gauge_arc, hex(gauge_color), LV_PART_INDICATOR);
      
      // Gauge-Arc-Winkel: (ist_temp - 15) / 10 * 270 Grad (nicht 360)
      int arc_start = 0;
      int arc_end = (int) std::clamp((ist_temp - 15.0f) / 10.0f * 270.0f, 0.0f, 270.0f);
      arc_span(gauge_arc, arc_start, arc_end);
    }
  }
}

// Nach einem Seitenwechsel (Tippen): Punkte und Seite 2/3 sofort aktualisieren
inline void on_page_change() { slow_tick(); }

inline void slow_tick() {
  // Display aus? Keine schweren Updates nötig
  if (!id(display_backlight).current_values.is_on())
    return;

  char buf[48];
  hist_sample();
  temp_hist_sample();
  fps_update();
  update_dots();
  update_floor_screens();  // Raumtemperaturen auf Floor-Screens aktualisieren
  // Langsame Glättung der Akku-Leistung für die Prognose (~2 min)
  shown.bat_slow += (nz(in.bat) - shown.bat_slow) * 0.02f;
  if (lv_screen_active() == ui.verbrauch_diagram) {
    update_verbrauch_diagram();
    return;
  }
  if (lv_screen_active() == ui.temp_diagram) {
    update_temp_diagram();
    return;
  }

  // Floor-Screens (pages 4-7): Raumtemperaturen bereits aktualisiert via update_floor_screens() oben
  if (lv_screen_active() == g_page_temp_ug_obj ||
      lv_screen_active() == g_page_temp_eg_obj ||
      lv_screen_active() == g_page_temp_og_obj ||
      lv_screen_active() == g_page_temp_dg_obj) {
    return;
  }

  // Uhr und Datum
  if (time_valid()) {
    int m = now_minutes();
    dashboard::fmt_clock(buf, sizeof buf, m);
    set_text(ui.clock, buf);
    if (demo_minutes < 0) {
      auto t = now_fn();
      // Wochentag voll ausgeschrieben (Montag, Dienstag...)
      static const char *const wd[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
      snprintf(buf, sizeof buf, "%s", wd[(t.day_of_week + 6) % 7]);
      set_text(ui.weekday, buf);
      // Datum: dd.mm. (mit Punkt am Ende)
      snprintf(buf, sizeof buf, "%02d.%02d.", t.day_of_month, t.month);
      set_text(ui.date, buf);
    }
  }

  // Geld: eigener Verbrauch spart den Bezugspreis, Einspeisung bringt die Vergütung
  // Verwende neue SH5-Sensoren für Grid-Import/Export (falls verfügbar), sonst Fallback auf alte Sensoren
  float grid_imported = std::isnan(in.grid_imported_day) ? nz(in.import_day) : nz(in.grid_imported_day);
  float grid_exported = std::isnan(in.grid_exported_day) ? nz(in.export_day) : nz(in.grid_exported_day);
  
  // home_day: Bevorzuge Bilanz-Berechnung (robuster als HA-Sensor, der oft Grid-Import liefert)
  // Home = PV-Direkt + BAT1-Entladung + BAT2-Entladung + PV-über-Bat + Grid-Import + SB2-Hausverbrauch
  // PV_direkt = PV_total - PV_nach_Bat - PV_ins_Netz ≈ PV_total - Bat_Ladung - Grid_Export
  float pv_total = nz(in.pv_day) + nz(in.hoy_day);
  float bat_charge = nz(in.charge_day) + nz(in.bat2_charge_day);
  float bat_discharge = std::max(nz(in.discharge_day), 0.0f) + std::max(nz(in.bat2_discharge_day), 0.0f);
  
  // SB2 Hausverbrauch: HA-Tageswert nutzen (resettet täglich in HA), NICHT Live-Integration
  // sensor.solarbank_2_e1600_pro_hausverbrauch_energie_tageswert -> in.home_sb2_house
  float sb2_house = nz(in.home_sb2_house);  // Tageswert in kWh, resettet nachts

  // DEBUG: Logge alle Rohwerte vor der Berechnung
  ESP_LOGD("ring", "HOME_DAY CALC: pv_total=%.2f bat_charge=%.2f grid_exported=%.2f bat_discharge=%.2f grid_imported=%.2f sb2_house=%.2f",
           pv_total, bat_charge, grid_exported, bat_discharge, grid_imported, sb2_house);

  float home_day = std::max(pv_total - bat_charge - grid_exported + bat_discharge + grid_imported + sb2_house, 0.0f);
  // DEBUG: Ergebnis loggen
  ESP_LOGD("ring", "HOME_DAY RESULT: home_day=%.2f", home_day);
  
  // HA-Sensor home_day nur nutzen, wenn plausibel (> 0 und im Bereich der Bilanz)
  float ha_home_day = nz(in.home_day);
  if (ha_home_day > 0.01f && ha_home_day > home_day * 0.5f && ha_home_day < home_day * 2.0f) {
    home_day = ha_home_day;
  }
  
  float saved = std::max(home_day - grid_imported, 0.0f) * cfg.price_import + grid_exported * cfg.price_export;
  snprintf(buf, sizeof buf, "+%.2f €", saved);
  dashboard::comma(buf);
  set_text(ui.money, buf);

  // Haus: Autarkie und Tagesmix PV/Akku/Netz
  int aut = home_day > 0.05f ? (int) lroundf(std::clamp(100 * (1 - grid_imported / home_day), 0.0f, 100.0f)) : 0;
  snprintf(buf, sizeof buf, "Autarkie %d %%", aut);
  set_text(ui.home_aut, buf);
  lv_obj_set_style_text_color(ui.home_aut, hex(aut >= 90 ? C_HOME : MUTED), 0);
  // pv_total bereits oben berechnet
  // Bat-Entladung: Hauptakku + Zweiter Akku (Solarbank 2)
  float bat_share = std::max(nz(in.discharge_day), 0.0f) + std::max(nz(in.bat2_discharge_day), 0.0f);
  // PV-Anteil: PV_total - Grid-Export - Bat1-Ladung - Bat2-Ladung
  float pv_share = std::clamp(pv_total - grid_exported - nz(in.charge_day) - nz(in.bat2_charge_day), 0.0f, home_day);
  if (home_day > 0.01f) {
    int a_pv = (int) (pv_share / home_day * 360), a_bat = (int) (bat_share / home_day * 360);
    a_pv = std::min(a_pv, 360);
    a_bat = std::min(a_bat, 360 - a_pv);
    const int gap = 3;
    arc_span(ui.home_mix[0], gap, a_pv - gap);
    arc_span(ui.home_mix[1], a_pv + gap, a_pv + a_bat - gap);
    arc_span(ui.home_mix[2], a_pv + a_bat + gap, 360 - gap);
    // Debug-Logging für Home-Ring - alle Einzelquellen
    // BAT1 (SH5 Hauptakku) - Sensoren liefern bereits positive Tageswerte (kWh)
    float bat1_charge = nz(in.charge_day);
    float bat1_discharge = nz(in.discharge_day);  // Sensor ist bereits positiv
    // BAT2 (Solarbank 2) - eigene Tageswerte
    float bat2_charge = nz(in.bat2_charge_day);
    float bat2_discharge = nz(in.bat2_discharge_day);
debug::ring(grid_imported, grid_exported,
            nz(in.pv_day), nz(in.hoy_day),
            bat1_charge, bat1_discharge,
            bat2_charge, bat2_discharge,
            0.0f, 0.0f,  // alte Grid-Sensoren
            0.0f,  // home_day_ha
            pv_share, bat_share, home_day,  // <-- HIER die berechneten Werte!
            a_pv, a_bat);
    // PV-Knoten Debug
    debug::pv_node(nz(in.pv_day), nz(in.hoy_day), nz(in.sh5_pv_power), nz(in.pv_day), nz(in.forecast_today));
    // PV-Grid Flow Debug
    debug::flow_pv_grid(
      std::max(0.0f, shown.pv - shown.home),  // PV->Grid Export
      shown.pv, shown.grid, shown.home, shown.bat);
  } else {
    for (auto *a : ui.home_mix)
      set_visible(a, false);
  }

  // PV: Ertrag heute, Ring gegen Prognose
  dashboard::fmt_num(buf, sizeof buf, pv_total, 1, " kWh");
  set_text(ui.pv_day, buf);
  if (!std::isnan(in.forecast_today) && in.forecast_today > 0)
    arc_span(ui.pv_ring, 0, (int) (std::clamp(pv_total / in.forecast_today, 0.0f, 1.0f) * 360));
  else
    set_visible(ui.pv_ring, false);

  // PV-Auslastungs-Gauge: Aktuelle PV-Leistung / Maximalertrag aller Felder
  float pv_max_total = cfg.pv_max_south_w + cfg.pv_max_north_w + cfg.pv_max_balcony_w;  // 8700 W
  if (pv_max_total > 0) {
    float util = std::clamp(nz(shown.pv) / pv_max_total, 0.0f, 1.0f);
    arc_span(ui.pv_util_gauge, 0, (int) (util * 360));
    // Farbe je nach Auslastung: grün < 50%, gelb < 80%, rot >= 80%
    uint32_t gauge_col = util < 0.5f ? 0x2EE6A6 : (util < 0.8f ? 0xFFB627 : 0xFF5252);
    lv_obj_set_style_arc_color(ui.pv_util_gauge, hex(gauge_col), LV_PART_INDICATOR);
  }

  // Netz: Richtung und Tageswerte (neue SH5-Sensoren)
  float grid = nz(in.grid);
  bool imp_now = in.online && grid > cfg.threshold, exp_now = in.online && grid < -cfg.threshold;
  uint32_t gc = imp_now ? C_GRID : exp_now ? C_EXP : FAINT;
  set_text(ui.grid_state, imp_now ? "BEZUG" : exp_now ? "EINSPEISUNG" : "RUHT");
  lv_obj_set_style_text_color(ui.grid_state, hex(gc), 0);
  lv_obj_set_style_text_color(ui.grid_icon, hex(gc), 0);
  lv_obj_set_style_border_color(ui.grid_disc, hex(gc), 0);
  // Nutze neue Grid-Tageswerte aus SH5-System
  dashboard::fmt_num(buf, sizeof buf, nz(in.grid_imported_day), 1, "");
  set_text(ui.grid_in, buf);
  dashboard::fmt_num(buf, sizeof buf, nz(in.grid_exported_day), 1, " kWh");
  set_text(ui.grid_out, buf);

  // Akku-Prognose (kombiniert)
  float soc_combined = 0;
  float main_cap = cfg.capacity_kwh;
  float bat2_usable = cfg.battery2_usable_kwh;
  float total_cap = main_cap + bat2_usable;
  if (!std::isnan(in.soc) && !std::isnan(in.soc2)) {
    soc_combined = (main_cap * in.soc + bat2_usable * in.soc2) / total_cap;
  } else if (!std::isnan(in.soc)) {
    soc_combined = in.soc;
  } else if (!std::isnan(in.soc2)) {
    soc_combined = in.soc2;
  }
  // Kombinierte Akku-Leistung für Prognose (Hauptakku + Zweiter Akku Entladung/Ladung)
  float bat_combined = shown.bat_slow + nz(in.bat2_discharge_power) - nz(in.bat2_charge_power);
  dashboard::battery_eta(buf, sizeof buf, soc_combined, bat_combined, total_cap, cfg.battery2_reserve_soc, now_minutes());
  set_text(ui.bat_eta, buf);
  lv_obj_set_style_text_color(ui.bat_eta, hex(soc_combined >= 99.5f ? C_BAT : MUTED), 0);

  // Wärmepumpe: Farbe nach Netzstrom-Bezug (0 W blau ... 20000 W/20 kW orange)
  if (!std::isnan(in.import_grid_kwh)) {
    // Konvertiere W zu kW (1 Dezimalstelle mit Kommatrennzeichen)
    float kw_value = nz(in.import_grid_kwh) / 1000.0f;
    snprintf(buf, sizeof buf, "%.1f kW", kw_value);
    // Ersetze Punkt durch Komma
    for (char *p = buf; *p; p++) {
      if (*p == '.') *p = ',';
    }
    set_text(ui.boil_temp, buf);
    float t = std::clamp(kw_value / 20.0f, 0.0f, 1.0f);
    uint8_t r = (uint8_t) (46 + (255 - 46) * t), g = (uint8_t) (140 + (106 - 140) * t), b = (uint8_t) (255 + (43 - 255) * t);
    uint32_t c = (r << 16) | (g << 8) | b;
    static uint32_t last_c = 0;
    if (c != last_c) {
      last_c = c;
      // Farbe etwa 30 % gedeckt über dem dunklen Grund
      lv_color_t mixed = lv_color_mix(hex(c), hex(DISC), 90);
      lv_obj_set_style_bg_color(ui.boil_disc, mixed, 0);
      lv_obj_set_style_border_color(ui.boil_disc, hex(c), 0);
    }
  }
  // Wärmepumpe-Status basierend auf Netzbezug-Leistung
  bool heating = in.online && nz(in.import_grid_kwh) > cfg.threshold;
  if (heating) {
    // Zeige die kW-Wert (wird bereits oben formatiert und angezeigt über ui.boil_temp)
    // Die Farbe wurde bereits angepasst - kein zusätzlicher Text für boil_rod nötig
    snprintf(buf, sizeof buf, "");  // leer lassen, da kW bereits bei boil_temp angezeigt
  } else {
    snprintf(buf, sizeof buf, "aus");
  }
  set_text(ui.boil_rod, buf);
  lv_obj_set_style_text_color(ui.boil_rod, hex(heating ? C_BOIL : MUTED), 0);

  // Wärmepumpe VL und Warmwasser Temperaturen
  if (!std::isnan(in.waepu_vl_temp)) {
    snprintf(buf, sizeof buf, "%.1f°C", nz(in.waepu_vl_temp));
  } else {
    snprintf(buf, sizeof buf, "--");
  }
  set_text(ui.gas_val, buf);
  
  if (!std::isnan(in.hoy_domestic_hot_water_temp)) {
    snprintf(buf, sizeof buf, "%.1f°C", nz(in.hoy_domestic_hot_water_temp));
  } else {
    snprintf(buf, sizeof buf, "--");
  }
  set_text(ui.water_val, buf);

  update_sky();
  update_mood();
  if (!booting && boot_t > 2.0f)
    show_hint(make_hint());
}

// Für die Vorschau: Tagesverlauf bis `minutes` mit Beispielwerten füllen
inline void demo_history(int minutes) {
  hist_loaded = true;
  hist_clear(1);
  float soc = 24, cap = cfg.capacity_kwh;
  for (int i = 0; i < 96 && i * 15 < minutes; i++) {
    float t = i * 0.25f;
    float pv = 0;
    if (t > 7.82f && t < 18.6f) {
      pv = 9400 * powf(sinf(M_PI * (t - 7.82f) / 10.78f), 1.35f);
      pv *= 1 - 0.45f * expf(-(t - 10.6f) * (t - 10.6f) / 0.06f) - 0.3f * expf(-(t - 15.3f) * (t - 15.3f) / 0.12f);
    }
    float home = 360 + 1700 * expf(-(t - 6.9f) * (t - 6.9f) / 0.12f) + (t > 11.5f && t < 13.6f ? 2100 : 0) +
                 1300 * expf(-(t - 18.6f) * (t - 18.6f) / 0.3f) + 500 * expf(-(t - 20.5f) * (t - 20.5f) / 1.2f);
    float net = pv - home;
    if (net > 0)
      soc = std::min(100.0f, soc + std::min(net, 5000.0f) * 0.25f / 1000 / cap * 100);
    else
      soc = std::max(cfg.reserve, soc - std::min(-net, 5000.0f) * 0.25f / 1000 / cap * 100);
    hist.pv[i] = (uint16_t) pv;
    hist.home[i] = (uint16_t) home;
    hist.soc[i] = (uint8_t) soc;
    hist.valid[i] = 1;
  }
}

}  // namespace dash
