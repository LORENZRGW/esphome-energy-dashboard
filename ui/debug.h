// Debug-Funktionen für ESPHome Energy Dashboard
// Zentrale Debug-Funktionen, später über Settings/Web-UI erweiterbar
#pragma once

#include "esphome/core/log.h"

namespace debug {

// Debug-Modi (bitweise kombinierbar)
enum DebugMode : uint8_t {
  DEBUG_OFF   = 0,
  DEBUG_RING  = 1 << 0,   // Home-Ring Berechnung
  DEBUG_FLOWS = 1 << 1,   // Energie-Flüsse
  DEBUG_ALL   = 0xFF      // Alles
};

inline DebugMode mode = DebugMode::DEBUG_OFF;

// Helper: prüft ob Debug-Modus aktiv
inline bool enabled(DebugMode flag) {
  return (static_cast<uint8_t>(mode) & static_cast<uint8_t>(flag)) != 0;
}

// Home-Ring Debug: Alle Eingangswerte & Berechnungen
inline void ring(
    // Grid (neue SH5-Sensoren)
    float grid_imported, float grid_exported,
    // PV Einzelwerte
    float pv_day, float hoy_day,
    // Hauptakku (SH5) - nur Hauptakku Anteile
    float bat1_charge, float bat1_discharge,
    // Zweiter Akku (Solarbank 2)
    float bat2_charge, float bat2_discharge,
    // Grid alte Sensoren
    float import_day, float export_day,
    // Home HA-Sensor
    float home_day_ha,
    // Berechnete Werte
    float pv_share, float bat_share, float home_day_calc,
    int a_pv, int a_bat) {
  if (!enabled(DEBUG_RING)) return;

  float pv_total = pv_day + hoy_day;
  float bat_charge = bat1_charge + bat2_charge;
  float bat_discharge = bat1_discharge + bat2_discharge;  // Wir nutzen die Rohwerte direkt
  int grid_angle = 360 - a_pv - a_bat;

  ESP_LOGD("ring", "=== HOME RING DEBUG ===");
  // PV Einzelwerte
  ESP_LOGD("ring", "PV: pv_day=%.2f hoy_day=%.2f (sum=%.2f)",
           pv_day, hoy_day, pv_total);
  // Hauptakku (SH5)
  ESP_LOGD("ring", "BAT1: charge=%.2f discharge=%.2f", bat1_charge, bat1_discharge);
  // Zweiter Akku (Solarbank 2)
  ESP_LOGD("ring", "BAT2: charge=%.2f discharge=%.2f", bat2_charge, bat2_discharge);
  // Grid (neue SH5-Sensoren)
  ESP_LOGD("ring", "GRID: imp=%.2f exp=%.2f (old: imp=%.2f exp=%.2f)",
           grid_imported, grid_exported, 0.0f, 0.0f);
  // Home HA-Sensor vs. Berechnung
  ESP_LOGD("ring", "HOME: ha_sensor=%.2f calc=%.2f", home_day_ha, home_day_calc);
  // Berechnete Werte
  ESP_LOGD("ring", "SHARE: pv=%.2f bat=%.2f (home=%.2f)", pv_share, bat_share, home_day_calc);
  // Winkel
  ESP_LOGD("ring", "ANGLES: a_pv=%d a_bat=%d grid=%d (sum=%d)",
           a_pv, a_bat, 360 - a_pv - a_bat, a_pv + a_bat + (360 - a_pv - a_bat));
}

// PV-Knoten Debug: PV-Ertrag & Ring gegen Prognose
inline void pv_node(float pv_day, float hoy_day, float pv_power, float pv_day_kwh, float forecast_today) {
  if (!enabled(DEBUG_RING)) return;
  
  float pv_total = pv_day + hoy_day;
  ESP_LOGD("pv_node", "=== PV NODE DEBUG ===");
  ESP_LOGD("pv_node", "PV Live: pv_power=%.1f W", pv_power);
  ESP_LOGD("pv_node", "PV Day: pv_day=%.2f kWh, hoy_day=%.2f kWh (sum=%.2f kWh)", pv_day, hoy_day, pv_total);
  if (forecast_today > 0) {
    float ratio = pv_total / forecast_today;
    ESP_LOGD("pv_node", "Prognose: forecast_today=%.2f kWh, ratio=%.0f%%", forecast_today, ratio * 100);
  }
  ESP_LOGD("pv_node", "PV Ring: pv_day_kwh=%.2f kWh", pv_day_kwh);
}

// Flow Debug: PV-Grid Flow (Einspeisung)
inline void flow_pv_grid(float pv_grid_power, float pv_power, float grid_power, float home_power, float bat_power) {
  if (!enabled(DEBUG_RING)) return;
  
  ESP_LOGD("flow", "=== PV->GRID FLOW ===");
  ESP_LOGD("flow", "PV Power: %.1f W, Grid Power: %.1f W (neg=Einspeisung), Home: %.1f W, Bat: %.1f W",
           pv_power, grid_power, home_power, bat_power);
  ESP_LOGD("flow", "PV->Grid Flow Power: %.1f W (Export)", pv_grid_power);
  // PV Export = max(0, PV - Home - Bat_Charge)
  float pv_export_calc = std::max(0.0f, pv_power - home_power);
  ESP_LOGD("flow", "Calc PV Export: %.1f W (PV - Home = %.1f - %.1f)", pv_export_calc, pv_power, home_power);
}

}  // namespace debug