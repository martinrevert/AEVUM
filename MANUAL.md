# MANUAL DE OPERACIÓN — ÆVUM

Bienvenido al manual de usuario de **ÆVUM**, un sintetizador virtual (**VST3 / Standalone**) orientado a la creación de leads incisivos, *rolling basslines*, atmósferas cinematográficas y *sweeps* cinéticos para **Melodic Techno**.

> **Estado del proyecto (Fases 1–6 completadas):**
> Todos los módulos de **ÆVUM** están activos y verificados: síntesis polifónica (Fase 2), filtro **ZDF SVF** + **Kinetic Spectral Sweep Engine** (Fase 3), **Master FX Rack** (Fase 4), interfaz gráfica **Cyber-Analog Cockpit** (Fase 5) y **120 Presets Canónicos de Fábrica** + benchmark en tiempo real (Fase 6).

---

## 1. Instalación y Puesta en Marcha

### Modo Standalone (Windows x64)
1. Ejecuta `build_x64/AEVUM_artefacts/Release/Standalone/AEVUM.exe`.
2. En la barra superior de la ventana Standalone, abre **Options → Audio/MIDI Settings** para seleccionar tu interfaz de audio (ASIO recomendado a 64–256 muestras) y tu controlador MIDI.

### Modo Plugin VST3 (Ableton Live, FL Studio, Bitwig, Cubase)
1. Copia la carpeta `build_x64/AEVUM_artefacts/Release/VST3/AEVUM.vst3` en tu directorio estándar de VST3 de Windows:
   `C:\Program Files\Common Files\VST3\`
2. Reescanea plugins en tu DAW y carga **AEVUM** en una pista MIDI / Instrumento.
3. Todos los parámetros están expuestos mediante **APVTS** (*AudioProcessorValueTreeState*), por lo que puedes automatizarlos directamente desde tu DAW mientras se completa la interfaz gráfica en la Fase 5.

---

## 2. Arquitectura Sonora y Parámetros

### 2.1 Master
| Parámetro | Rango | Descripción |
|---|---|---|
| **Master Gain** (`master_gain`) | `-60.0 dB` a `+6.0 dB` | Nivel de salida general del sintetizador con suavizado libre de clics. |

---

### 2.2 Oscilador A — Carrier Principal
El Oscilador A es el generador armónico principal del timbre, diseñado con algoritmos anti-aliasing **PolyBLEP**.

| Parámetro | Rango / Opciones | Descripción |
|---|---|---|
| **Osc A Synthesis Model** (`osc_a_waveform`) | 6 Modelos | • **Analog Saw (Diva VCO)**: Sierra analógica con calidez de fundamental.<br>• **MB SuperSaw (Anyma)**: Triple sierra armónica PolyBLEP (`1x + 2x + 3x`) ultra brillante.<br>• **Harmonic PWM Pulse**: Pulso con modulación dinámica de anchura.<br>• **Hard-Sync Screamer**: Sincronización maestro-esclavo con barrido armónico `1.8x–5.8x` para leads gritones.<br>• **Vocal Formant Choir**: Síntesis de formantes vocales (`A/E/O`) para coros y pads.<br>• **Acid Wavefold**: Wavefolder multi-etapa para bajos ácidos y leads industriales. |
| **Osc A Unison Voices** (`osc_a_unison_voices`) | `1` a `16` | Hasta **16 voces de unísono estéreo por nota** (256 VCOs en polifonía completa). |
| **Osc A Unison Detune** (`osc_a_unison_detune`) | `0.0` a `1.0` | Desafinación diferencial entre las voces de unísono (hasta $\pm 35$ cents). |
| **Osc A Stereo Spread** (`osc_a_unison_spread`) | `0.0` a `1.0` | Apertura estéreo alternada L/R. La voz central permanece enfocada para mantener compatibilidad mono. |
| **Osc A Level** (`osc_a_level`) | `0.0` a `1.0` | Volumen de mezcla del Oscilador A. |

---

### 2.3 Oscilador B — Modulador Cruzado (Cross-FM) & Sub
El Oscilador B cumple una doble función: puede sonar como sub-oscilador/capa adicional centrada en mono y, simultáneamente, modular la fase del Oscilador A (**Cross-FM**).

| Parámetro | Rango / Opciones | Descripción |
|---|---|---|
| **Osc B Synthesis Model** (`osc_b_waveform`) | 5 Modelos | • **MB Triangle Metal**: Triángulo plegado con sobretonos impares.<br>• **Pure Sub Sine**: Senoidal pura.<br>• **Analog Saw**: Par estéreo desafinado de dientes de sierra.<br>• **Inharmonic Bell FM**: Par FM inarmónico (`1 : 2.414`) para plucks y campanas metálicas.<br>• **Ring Mod Industrial**: Modulador en anillo analógico (`Osc A × Osc B`). |
| **Osc B Semitones** (`osc_b_semitones`) | `-36` a `+24` | Transposición en semitonos (por defecto `-12`, una octava abajo). |
| **Osc B Cross-FM** (`osc_b_fm_amount`) | `0.0` a `1.0` | Cantidad de modulación de fase lineal aplicada al Oscilador A (con refuerzo dinámico en el transitorio de ataque para el mordiente metálico estilo Anyma). |
| **Osc B Level** (`osc_b_level`) | `0.0` a `1.0` | Nivel de mezcla directa del Oscilador B en la salida. |
| **Sub Body -12st** (`sub_level`) | `0.0` a `1.0` | Sub-oscilador dedicado a `-12` semitonos (híbrido triángulo-sierra estilo Moog/Diva centrado en mono) que garantiza cuerpo y peso en graves incluso cuando Osc B modula en registros agudos. |

---

### 2.4 Generador de Ruido Analógico (Perfil Juno-106)
| Parámetro | Rango | Descripción |
|---|---|---|
| **Analog Noise Level** (`noise_level`) | `0.0` a `1.0` | Mezcla directa de ruido analógico filtrado (cálido en agudos, ~9.5 kHz) antes de la etapa de filtrado. |
| **Noise → Filter Cutoff** (`noise_to_filter`) | `0.0` a `1.0` | Modulación de alta frecuencia sobre el corte del filtro ZDF SVF para texturas ásperas y granuladas. |

---

### 2.5 Envolvente de Amplitud (ADSR)
| Parámetro | Rango | Descripción |
|---|---|---|
| **Amp Attack** (`amp_attack`) | `1 ms` a `5.0 s` | Tiempo de subida. Valores bajos (`1–10 ms`) dan pegada percusiva para plucks y *rolling bass*. |
| **Amp Decay** (`amp_decay`) | `5 ms` a `8.0 s` | Tiempo de caída hacia el nivel de sostenimiento. |
| **Amp Sustain** (`amp_sustain`) | `0.0` a `1.0` | Nivel mantenido mientras la tecla está pulsada (`0.0` para plucks cortos). |
| **Amp Release** (`amp_release`) | `5 ms` a `10.0 s` | Cola tras soltar la tecla. Usa valores cortos (`20–80 ms`) en líneas de bajo de semicorcheas. |

---

## 3. Filtro ZDF SVF, Kinetic Pad y Rhythmic Stutter Chopper

| Parámetro | Rango | Descripción |
|---|---|---|
| **Filter Cutoff** (`filter_cutoff`) | `20 Hz` a `20 kHz` | Frecuencia de corte base del filtro ZDF SVF (con *keytracking* de teclado y velocidad MIDI). |
| **Filter Resonance** (`filter_resonance`) | `0.5` a `12.0` | Factor de resonancia $Q$ con saturación interna en el lazo. |
| **Topology Morph** (`filter_morph`) | `0.0` a `1.0` | Transición continua `Lowpass → Bandpass saturado → Highpass`. |
| **Filter Env Mod** (`filter_env_amount`) | `-1.0` a `+1.0` | Modulación de la envolvente percusiva sobre el corte del filtro (hasta $\pm 4.6$ octavas de pegada tipo Diva/Serum). |
| **Stutter Chopper (`STUTTER`)** (`kinetic_stutter_depth`) | `0.0` a `1.0` | Profundidad del *chopper / trance-gate* rítmico que entrecorta la amplitud y dispara pulsos de apertura en el filtro ZDF para los barridos característicos de Anyma / Afterlife. |
| **Stutter Rate (`STUT RATE`)** (`kinetic_stutter_rate`) | `0.0` a `1.0` | Velocidad del entrecorte sincronizada al BPM (`1/4 → 1/8 → 1/16 → 1/32 → 1/64`), que además **acelera dinámicamente al subir el eje Y del Kinetic Pad**. |

- **Selector de Presets (Header)**: Usa el menú desplegable central (organizado en 4 submenús por familia) o los botones `<` y `>` para recorrer los **120 presets de fábrica**. Cada cambio aplica una rampa de suavizado de 5 ms para transiciones sin clics en directo. Los archivos JSON individuales se encuentran además exportados en `Presets/Factory/`.
- **Pad Cinético OpenGL (Centro)**: Arrastra el cursor dentro de la cámara gravitacional para fijar `(kinetic_x, kinetic_y)` y **suelta en movimiento** para lanzar el *puck* en órbita física según la perilla `INERTIA`.
- **Pantalla OLED (Superior derecha)**: Muestra en tiempo real la frecuencia de corte (`FC`), resonancia (`Q`), porcentaje de entrecorte (`CHOP`), coordenadas orbitales del *puck* (`X/Y`) y medidores de pico estéreo de plasma (`L/R`).

---

## 4. Recetas Rápidas (Con el Motor Actual)
- **Lead Melodic Techno (Estilo Anyma / Afterlife)**:
  - `Osc A`: `MB Saw`, `6–7` voces de unísono, Detune `0.30`, Spread `0.85`.
  - `Osc B`: `MB Triangle Metal`, `-12` semitonos, `Cross-FM` en `0.35`, Level `0.25`.
  - `Noise`: `0.08` para aire y grano en agudos.
  - `ADSR`: Attack `0.004 s`, Decay `0.45 s`, Sustain `0.65`, Release `0.35 s`.
- **Rolling Bass (Semicorcheas limpias en mono)**:
  - `Osc A`: `Analog Saw`, `1` voz (o `2` voces con Spread `0.15`), Level `0.80`.
  - `Osc B`: `Pure Sine`, `-12` semitonos, `Cross-FM` `0.0`, Level `0.60`.
  - `ADSR`: Attack `0.002 s`, Decay `0.22 s`, Sustain `0.20`, Release `0.03 s`.
