Erstelle eine realistische 3D Physik-Engine mit folgendem Anforderungsprofil:

### TECHNOLOGIE-STACK:
- C++ mit OpenGL 4.5+ für 3D-Rendering
- SQLite/MySQL für Persistierung von Simulationen und Objektdefinitionen
- ImGui für UI (mehrere Fenster)
- GLM für Mathematik (Vektoren, Matrizen, Quaternionen)
- Bullet Physics oder Custom Physics-Implementation für Physik-Berechnungen

### KERN-FEATURES:

#### 1. PHYSICS ENGINE
- Realtime-Simulation (60+ FPS)
- Einstellbare Parameter:
  - Erdanziehungskraft (0 - 20 m/s²)
  - Wind (Richtung, Stärke, Turbulenz)
  - Luftwiderstand
  - Zeitskala (Slow-Mo, Normal, Fast)
- Kollisionserkennung und -reaktion
- Physikalisch korrekte Rotationen und Reibung

#### 2. OBJEKT-SYSTEM
- Vordefinierte Formen: Kugel, Würfel, Zylinder, Kegel, Quader
- Custom Mesh-Import (OBJ-Format)
- Editierbare Eigenschaften pro Objekt:
  - Masse/Gewicht
  - Reibungskoeffizient (0-1, wo 0=rutschig, 1=sehr griffig)
  - Elastizität/Bounciness
  - Luftwiderstand
  - Material-Textur/Optik
  - Größe und Position
- Batch-Erstellung (mehrere Objekte gleichzeitig)

#### 3. VISUALISIERUNG & RENDERING
- 3D-Szene mit orbitalem Kamera-Kontrol (Maus)
- Beleuchtung: Ambient + Directional Light mit Shadows
- Gitter-Boden als Referenz
- Vektorvisualierung:
  - Wind-Pfeile (animiert, zeigen Windrichtung/-stärke)
  - Kraft-Vektoren auf Objekten (Schwerkraft, Reibung, Wind)
  - Geschwindigkeits-Pfeile
  - Trace-Linien von Objektbahnen (optional)
- Echtzeit FPS-Counter

#### 4. MULTI-FENSTER UI (ImGui)
- **Fenster 1: Szenen-Parameter**
  - Gravity Slider
  - Wind Slider (X, Y, Z)
  - Simulation Speed
  - Play/Pause/Reset Buttons

- **Fenster 2: Objekt-Verwaltung**
  - Liste aller Szenen-Objekte
  - Hinzufügen neuer Objekte (Dropdown: Form-Typ)
  - Löschen, Duplizieren
  - Quick-Edit (Position, Rotation, Skalierung)

- **Fenster 3: Eigenschaften des ausgewählten Objekts**
  - Masse, Reibung, Elastizität Slider
  - Aktuelle Geschwindigkeit anzeigen
  - Anwendung von Kräften (Schubs geben)
  - Material-Selektor

- **Fenster 4: Szenen-Speicher**
  - Aktuelle Szene als Preset speichern
  - Gespeicherte Szenen laden
  - Export/Import

### INTERAKTION:
- Klick auf Objekt: Auswahl und Highlight
- Drag mit Maus: Objekt in 3D bewegen
- Rechtsklick: Kontextmenü (Löschen, Eigenschaften)
- Tastenkombinationen: Spacebar=Pause, R=Reset, C=Clear Scene
- Kraft anwenden: Im Eigenschaften-Fenster Input-Felder für Force Vector

### PERSISTIERUNG (MySQL/SQLite):
- Szenen speichern: Name, alle Objekte mit Eigenschaften, Umgebungsparameter
- Objekt-Templates: Häufig verwendete Konfigurationen
- Simulationsverlauf: Optional Positionen pro Frame exportieren

### PERFORMANCE & OPTIMIERUNG:
- Spatial Partitioning für Kollisionen
- Object Pooling
- GPU-basierte Berechnungen wo möglich
- Adaptive Timestep
- Min. 60 FPS auch bei 50+ Objekten

### TEST-SZENARIEN (vordefiniert):
- Kugel auf geneigter Ebene mit Reibung
- Wind trifft Objekte
- Freier Fall mit Luftwiderstand
- Komplexe Szene mit vielen Objekten

Mache es einsatzbereit, modular, gut dokumentiert und mit klarer Code-Struktur. Priorität: Stabilität vor Features.