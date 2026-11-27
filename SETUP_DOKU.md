# Setup-Dokumentation: esphome-energy-dashboard

## Was wurde gemacht

### 1. Fork auf GitHub erstellt
- Original-Repository: https://github.com/firsttris/esphome-energy-dashboard
- Eigener Fork: https://github.com/lorenzrgw/esphome-energy-dashboard

### 2. Lokales Klonen des Forks
```bash
cd /home/belox/VSCode_Projekte
git clone https://github.com/lorenzrgw/esphome-energy-dashboard.git
cd esphome-energy-dashboard
```

### 3. Upstream-Remote hinzugefügt
```bash
git remote add upstream https://github.com/firsttris/esphome-energy-dashboard.git
```

### 4. Verifikation
```bash
git remote -v
# Ergebnis:
# origin    https://github.com/lorenzrgw/esphome-energy-dashboard.git (fetch)
# origin    https://github.com/lorenzrgw/esphome-energy-dashboard.git (push)
# upstream  https://github.com/firsttris/esphome-energy-dashboard.git (fetch)
# upstream  https://github.com/firsttris/esphome-energy-dashboard.git (push)
```

---

## Zukünftiger Workflow

### Tägliche Entwicklung

```bash
# 1. Immer auf main arbeiten (oder Feature-Branches)
git checkout main
git pull origin main          # Eigene Änderungen holen

# 2. Feature-Branch erstellen
git checkout -b feature/mein-feature

# 3. Entwickeln, committen
git add .
git commit -m "feat: Beschreibung der Änderung"

# 4. In eigenen Fork pushen
git push origin feature/mein-feature
```

### Pull Request erstellen
1. Auf GitHub: `lorenzrgw/esphome-energy-dashboard` → **Compare & pull request**
2. Base: `firsttris/main` ← Head: `lorenzrgw/feature/mein-feature`
3. PR beschreiben, Review anfordern

### Updates vom Original (Upstream) holen

```bash
# 1. Main branch aktualisieren
git checkout main
git fetch upstream
git merge upstream/main
git push origin main

# 2. Feature-Branch rebasen (optional, aber empfohlen)
git checkout feature/mein-feature
git rebase main
# Konflikte lösen falls nötig
git push -f origin feature/mein-feature
```

### Regelmäßige Wartung

| Häufigkeit | Aktion |
|------------|--------|
| Täglich | `git pull origin main` vor Arbeit |
| Wöchentlich | `git fetch upstream && git merge upstream/main` |
| Vor PR | Rebase auf aktuellen `upstream/main` |

---

## Wichtige Befehle im Überblick

| Befehl | Zweck |
|--------|-------|
| `git remote -v` | Remotes anzeigen |
| `git fetch upstream` | Updates vom Original holen (ohne mergen) |
| `git merge upstream/main` | Upstream-Änderungen in lokalen main mergen |
| `git rebase main` | Feature-Branch auf neuen main rebasen |
| `git push origin <branch>` | Branch in eigenen Fork pushen |
| `git push -f origin <branch>` | Force-push nach Rebase (nur bei eigenem Branch!) |

---

## Projektstruktur (Kurzübersicht)

```
/home/belox/VSCode_Projekte/esphome-energy-dashboard/
├── base/                    # Basis-Konfigurationen
├── sensors/                 # Sensor-Definitionen
├── ui/                      # Dashboard UI
├── docker-compose.yml       # Docker-Setup
├── requirements.txt         # Python Dependencies
├── main.yml                 # Hauptkonfiguration
└── secrets.example.yaml     # Beispiel-Secrets
```

---

## Nächste Schritte

- [ ] Projekt lokal testen (`docker-compose up` oder laut README)
- [ ] Ersten eigenen Feature-Branch erstellen
- [ ] Ersten Pull Request an `firsttris` senden

---

*Erstellt am: $(date '+%Y-%m-%d')*
*GitHub User: lorenzrgw*