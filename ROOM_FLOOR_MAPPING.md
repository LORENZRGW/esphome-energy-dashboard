# Raum-Floor-Zuordnungen und Sensor-IDs

## UG (Untergeschoss) - 4 Räume
1. **UG Bad** (Badezimmer)
   - IST-ID: climate_ug_bad_ist
   - SOLL-ID: climate_ug_bad_soll
   - Entity: climate.bad_ug_hm_bad_ug
   - Friendly Name (HA): "HM UG Bad"

2. **UG Basteln**
   - IST-ID: climate_ug_basteln_ist
   - SOLL-ID: climate_ug_basteln_soll
   - Entity: climate.basteln_ug_hm_basteln_ug
   - Friendly Name (HA): "HM UG Basteln"

3. **UG Gäste**
   - IST-ID: climate_ug_gaste_ist
   - SOLL-ID: climate_ug_gaste_soll
   - Entity: climate.gaste_ug_hm_gaste_ug
   - Friendly Name (HA): "HM UG Gäste"

4. **UG Schlafen**
   - IST-ID: climate_ug_schlafen_ist
   - SOLL-ID: climate_ug_schlafen_soll
   - Entity: climate.ug_schlafen_hm_ug_schlafen
   - Friendly Name (HA): "HM UG Schlafen"

---

## EG (Erdgeschoss) - 2 Räume
1. **EG Wohnen**
   - IST-ID: climate_eg_wohnen_ist
   - SOLL-ID: climate_eg_wohnen_soll
   - Entity: climate.eg_wohnen_hm_eg_wohnen
   - Friendly Name (HA): "EG Wohnen HM EG Wohnen"

2. **EG WC**
   - IST-ID: climate_eg_wc_ist
   - SOLL-ID: climate_eg_wc_soll
   - Entity: climate.wc_eg_hm_wc_eg
   - Friendly Name (HA): "HM EG WC"

---

## OG (Obergeschoss) - 4 Räume
1. **OG Ankleide**
   - IST-ID: climate_og_ankleide_ist
   - SOLL-ID: climate_og_ankleide_soll
   - Entity: climate.ankleide_og_hm_ankleide_og
   - Friendly Name (HA): "HM OG Ankleide"

2. **OG Bad**
   - IST-ID: climate_og_bad_ist
   - SOLL-ID: climate_og_bad_soll
   - Entity: climate.bad_og_hm_bad_og
   - Friendly Name (HA): "HM OG BAD"

3. **OG Büro**
   - IST-ID: climate_og_buro_ist
   - SOLL-ID: climate_og_buro_soll
   - Entity: climate.buro_og_hm_buro_og
   - Friendly Name (HA): "HM OG Büro"

4. **OG Schlafen**
   - IST-ID: climate_og_schlafen_ist
   - SOLL-ID: climate_og_schlafen_soll
   - Entity: climate.schlaf_og_hm_schlaf_og
   - Friendly Name (HA): "HM OG Schlafen"

---

## DG (Dachgeschoss) - 1 Raum
1. **DG Beratung**
   - IST-ID: climate_dg_beratung_ist
   - SOLL-ID: climate_dg_beratung_soll
   - Entity: climate.beratung_dg_hm_beratung_dg
   - Friendly Name (HA): "HM DG Beratung"

---

## Popup-Listen Layout (nach Screenshot)

Jedes Floor-Popup zeigt 4 Räume + 1 Rückzeile:

### UG-Popup (4 Räume)
```
┌─────────────────────────┬──────┬──────┬──┐
│ Raum          │ IST  │ Soll │ 🔧  │
├─────────────────────────┼──────┼──────┼──┤
│ UG Bad        │ 20.5°│ 20.0°│    │
│ UG Basteln    │  8.6°│ 17.0°│    │
│ UG Gäste      │ 20.6°│ 20.0°│    │
│ UG Schlafen   │ 18.4°│ 18.0°│    │
├─────────────────────────┴──────┴──────┴──┤
│ ← Zurück                                 │
└──────────────────────────────────────────┘
```

### EG-Popup (2 Räume)
```
┌─────────────────────────┬──────┬──────┬──┐
│ Raum          │ IST  │ Soll │ 🔧  │
├─────────────────────────┼──────┼──────┼──┤
│ EG Wohnen     │ 20.9°│ 23.0°│    │
│ EG WC         │ 19.4°│ 19.0°│    │
│                      │      │    │
│                      │      │    │
├─────────────────────────┴──────┴──────┴──┤
│ ← Zurück                                 │
└──────────────────────────────────────────┘
```

### OG-Popup (4 Räume)
```
┌─────────────────────────┬──────┬──────┬──┐
│ Raum          │ IST  │ Soll │ 🔧  │
├─────────────────────────┼──────┼──────┼──┤
│ OG Ankleide   │ 19.9°│ 19.5°│    │
│ OG Bad        │ 19.9°│ 19.0°│    │
│ OG Büro       │ 20.8°│ 20.0°│    │
│ OG Schlafen   │ 17.1°│ 17.0°│    │
├─────────────────────────┴──────┴──────┴──┤
│ ← Zurück                                 │
└──────────────────────────────────────────┘
```

### DG-Popup (1 Raum)
```
┌─────────────────────────┬──────┬──────┬──┐
│ Raum          │ IST  │ Soll │ 🔧  │
├─────────────────────────┼──────┼──────┼──┤
│ DG Beratung   │ 20.4°│ 23.0°│    │
│                      │      │    │
│                      │      │    │
│                      │      │    │
├─────────────────────────┴──────┴──────┴──┤
│ ← Zurück                                 │
└──────────────────────────────────────────┘
```

---

## Touch-Logik

### Seite 3 (Temperatur-Screen)
- **Touch im unteren Drittel (y > 320):** Nächster Screen (Seite 1 Energiefluss)
- **Touch auf Floor-Button (y: 58-152, entsprechende x-Bereiche):**
  - x: 22-116 → UG-Popup
  - x: 128-222 → EG-Popup
  - x: 234-328 → OG-Popup
  - x: 340-434 → DG-Popup

### Floor-Popups
- **Touch auf "← Zurück":** Zurück zu Seite 3
- **Touch auf Raum-Zeile:** Öffnet Detail-Ansicht (zukünftig)
- **Touch auf 🔧-Button:** Steuerung für diesen Raum (zukünftig, Dummy)

