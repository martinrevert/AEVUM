# ÆVUM — Melodic Techno VSTi Synthesizer

**ÆVUM** es un sintetizador virtual polifónico (**VST3** y **Standalone**) diseñado específicamente para la producción moderna de **Melodic Techno** (estética sonora tipo Anyma, Tale of Us, Afterlife, Innellea, Argy).

Su principio rector es **"Sweeps Dinámicos y Vivos"**: en lugar de depender de macros lineales estáticos para los barridos de filtro, integra un motor cinético multidimensional con física simulada y reactividad acústica, combinado con osciladores PolyBLEP de alto impacto, modulación FM cruzada, filtro ZDF SVF y una cadena de efectos master integrada.

---

## Características Principales

### Motor de Síntesis y Rack FX (Fases 2, 3 y 4 — Activo)
- **Polifonía de 16 voces** con seguridad estricta de tiempo real (cero asignaciones dinámicas y cero bloqueos en el hilo de audio).
- **Oscilador A (6 Motores de Síntesis + Unísono Estéreo de 16 Voces)**:
  - Modelos de síntesis: `Analog Saw (Diva VCO)`, `MB SuperSaw (Anyma 1x+2x+3x)`, `Harmonic PWM Pulse`, `Hard-Sync Screamer` (sincronización maestro-esclavo con barrido armónico `1.8x–5.8x`), `Vocal Formant Choir` (síntesis de formantes vocales A/E/O) y `Acid Wavefold` (plegado de onda *West-Coast* + borde ácido).
  - **Unísono Estéreo de hasta 16 voces por nota** (hasta 256 VCOs simultáneos en polifonía de 16 notas) con curva no-lineal SuperSaw (`±68 cents`) y micro-deriva analógica de VCO (*Diva drift*).
- **Oscilador B Estéreo (5 Modelos) & Oscilador C Dual Sub-Body (`-12st / -24st`)**:
  - Modelos de Osc B: `MB Triangle Metal`, `Pure Sub Sine`, `Analog Saw` (par estéreo desafinado), `Inharmonic Bell FM` (par FM inarmónico `1 : 2.414` para campanas y plucks metálicos) y `Ring Mod Industrial` (modulador en anillo analógico Osc A × Osc B).
  - **Dual Sub-Body (`SUB -12`)**: suma `-12` y `-24` semitonos centrados en mono para peso masivo en club.
- **Doble Etapa de Filtrado ZDF (Filtro ZDF de 24 dB/oct de 4 Polos POR VOZ + ZDF Maestro)**:
  - Cada una de las 16 voces incorpora su propio filtro **ZDF de 4 polos en cascada (24 dB/oct)** con saturación no-lineal interna en los integradores, apertura por nota (`ENV MOD` hasta $+4.8$ octavas), *keytracking*, envolvente de **Pitch (Drops `-24st`, Risers `+24st`, Kick/Laser Punch `+24st` en `9 ms`)** y **LFO por voz (Vibrato, Sirena y Sample & Hold Glitch)**.
- **Kinetic Spectral Sweep Engine + Rhythmic Stutter Chopper (`STUTTER` / `STUT RATE`)**:
  - Física orbital 2D con inercia, reactividad al centroide espectral, curvatura morphable (`Exponencial → Sigmoide → Lorenz`) y **Chopper / Gate rítmico** que entrecorta amplitud y filtro sincronizado al BPM y acelera dinámicamente con el eje Y del Kinetic Pad.
- **Rack FX Master Integrado (`MasterFXRack`)**:
  - **Saturador 4x Oversampled** (`tanh` asimétrico).
  - **Stereo Dimension Expander & Air Exciter (`>5.2 kHz`)**: ensanchador espacial en cuadratura compatible con mono y excitador armónico de aire.
  - **OTT Multibanda** con realce de brillo/aire en banda alta (`+5.8 dB`) y pegada en graves/medios.
  - **Delay Ping-Pong (`1/8D`)** con interpolación Hermite y HPF $>250\text{ Hz}$.
  - **Reverb de Placa Dattorro con Octave-Up Shimmer**: incluye **Pre-Delay de 22 ms**, HPF de `180 Hz`, generador granular de **Shimmer (+12 semitonos)** en el tanque para colas largas (`decay > 0.78`) y ley de mezcla que preserva el 100% de la pegada seca al frente.

- **Interfaz Gráfica Cyber-Analog Cockpit (Fase 5 — Activo)**:
  - `CyberAnalogLookAndFeel`: chasis de aluminio anodizado cepillado, perillas PBR con moleteado CNC, iluminación direccional y fibra óptica, más tornillería hexagonal.
  - `KineticXYPadComponent`: cámara de confinamiento gravitacional acelerada por `juce::OpenGLContext`, malla 3D deformada por masa, estela de fósforo luminiscente y lanzamiento inercial del *puck*.
  - `OLEDDisplayComponent`: pantalla OLED ahumada con telemetría en tiempo real (`FC`, `Q`, órbita `X/Y`) y medidores de pico estéreo de plasma.

### Sistema de Presets y Rendimiento (Fase 6 — Activo)
- **`PresetManager` y 120 Presets Canónicos de Fábrica**:
  - Embebidos en el plugin/standalone (accesibles desde el selector del header y vía programas del DAW) y exportados en JSON en `Presets/Factory/` distribuidos en 4 familias (`01_Leads_Plucks`, `02_Rolling_Bass`, `03_Atmospheric_Pads`, `04_Kinetic_Sweeps_Drops`).
  - Transición libre de *glitches* mediante rampa de suavizado de 5 ms en `SmoothedParameterBank`.
- **Validación en Tiempo Real (`AEVUM_Benchmark`)**:
  - Acorde de 4 voces × 8 voces de unísono + Cross-FM + ZDF SVF + KineticSweeper + Rack FX completo a **48 kHz / 64 muestras**: **2.84% CPU** en un solo núcleo y **0 asignaciones dinámicas** en el hilo de audio.

---

## Stack Técnico
- **Lenguaje**: C++20 (`CMAKE_CXX_STANDARD 20`)
- **Framework**: **JUCE 9.0.5** (vía CMake `FetchContent`)
- **Plataforma objetivo**: Windows x64 (MSVC / Visual Studio 2022, `/O2 /fp:fast /arch:AVX2`)
- **Formatos**: `VST3` y `Standalone`

---

## Estructura del Proyecto
```text
Source/
├── Audio/
│   ├── DSP/               # DSPUtils.h, OscillatorEngine.h (y próximos módulos DSP)
│   ├── SynthVoice.h/.cpp  # Voz polifónica (juce::SynthesiserVoice)
│   └── SynthSound.h       # juce::SynthesiserSound
├── Sweeper/               # Kinetic Spectral Sweep Engine (Fase 3)
├── Parameters/            # ParameterIDs.h, ParameterLayout.h/.cpp (APVTS + SmoothedValue)
├── Presets/               # PresetManager y 120 Presets de fábrica (Fase 6)
├── UI/                    # CyberAnalogLookAndFeel y OpenGL Kinetic XY Pad (Fase 5)
├── PluginProcessor.h/.cpp # Procesador principal VST3/Standalone
└── PluginEditor.h/.cpp    # Editor gráfico
```

---

## Compilación Rápida (Windows x64)
Consulta [AGENTS.md](AGENTS.md) para los detalles completos. Debido a que el nombre de la carpeta contiene `Æ`, se recomienda mapear temporalmente una unidad virtual ASCII (`subst V:`) para configurar y compilar con JUCE 9.0.5:

```powershell
subst V: "C:\Users\marti\StudioProjects\ÆVUM"
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
  -S V:\ -B V:\build_x64 -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_POLICY_DEFAULT_CMP0141=NEW `
  -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
  --build V:\build_x64 --config Release --target AEVUM_VST3 AEVUM_Standalone --parallel
subst V: /D
```

Los artefactos compilados se generan en:
- **VST3**: `build_x64/AEVUM_artefacts/Release/VST3/AEVUM.vst3`
- **Standalone**: `build_x64/AEVUM_artefacts/Release/Standalone/AEVUM.exe`

---

## Documentación Adicional
- [MANUAL.md](MANUAL.md) — Manual de operación para productores y diseñadores sonoros.
- [AGENTS.md](AGENTS.md) — Guía técnica y reglas *real-time* para desarrollo y agentes AI.
