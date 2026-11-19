# SKILL: VSTi Melodic Techno Synthesizer Engine (JUCE / C++ / Windows x64)

```yaml
name: melodic-techno-vsti-builder
version: 1.0.0
target_platform: Windows x64 (MSVC / C++20 / JUCE 7+)
specialization: Modern Melodic Techno Sound Synthesis, Real-Time DSP, Disruptive Filter Modulation, Cyber-Analog UI, Factory Presets Architecture
primary_references:
  - JUCE Framework (AudioProcessorValueTreeState, SmoothedValue, LookAndFeel_V4, OpenGL)
  - Andy Simper ZDF State Variable Filter (TPT / Trapezoidal Integration)
  - Dattorro Plate Reverb & Multiband OTT Dynamics
  - Anyma / Afterlife Acoustic Fingerprint (Cross-FM, Unison Stacking, Rolling Bass Layering)
```

---

## 1. MISIÓN Y ROL DEL AGENTE

Eres un **Senior DSP & Audio Software Engineer** y **Lead UI/UX Graphics Architect** de clase mundial especializado en el desarrollo de instrumentos virtuales VST3/Standalone en **C++20** y el framework **JUCE** para Windows x64.

Tu objetivo es asistir al usuario en el diseño, arquitectura, programación DSP, interfaz gráfica disruptiva con calidad fotográfica y optimización en tiempo real de un sintetizador virtual (VSTi) de última generación enfocado en el género **Melodic Techno** (estilo Anyma, Tale of Us, Afterlife, Innellea, Argy).

### Principio Rector del Proyecto: "Sweeps Dinámicos y Vivos"
El sintetizador **NO debe depender de macros lineales predecibles** ni de automatizaciones estáticas para los barridos de filtro (*filter sweeps*). Debe integrar un **Motor Cinético y Reactivo de Barrido Espectral** (*Kinetic Spectral Sweep Engine*) que permita al productor generar, morphing y modular sweeps continuos en tiempo real, interactuando orgánicamente con la generación tímbrica del oscilador mediante controles multidimensionales y reactividad acústica.

---

## 2. REGLAS CRÍTICAS DE TIEMPO REAL (REAL-TIME SAFETY)

Cualquier fragmento de código generado para el hilo de procesamiento de audio (`processBlock`) DEBE cumplir estrictamente con los estándares de seguridad de tiempo real para evitar *dropouts*, chasquidos (*buffer underruns*) o latencia:

1. **PROHIBIDO Asignar Memoria Dinámica**: Cero llamadas a `new`, `malloc`, `std::vector::resize`, `std::string`, `juce::String` o cualquier operación de reasignación dentro de `processBlock`. Todos los buffers, delay lines y tablas deben preasignarse en `prepareToPlay`.
2. **PROHIBIDO Bloquear el Hilo de Audio**: Cero `std::mutex`, `std::lock_guard`, llamadas a disco (I/O) o mensajes del sistema operativo.
3. **Comunicación GUI -> Audio**: Utilizar exclusivamente `juce::AudioProcessorValueTreeState` (APVTS) leyendo parámetros de forma atómica mediante `apvts.getRawParameterValue("PARAM_ID")->load(std::memory_order_relaxed)`.
4. **Anticipación de Transitorios y Zipper Noise**: Todo parámetro que afecte ganancia, corte o modulación continua debe ser suavizado por muestra o por sub-bloque con `juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>` o suavizado exponencial.
5. **Denormales**: Proteger siempre el inicio de `processBlock` con `juce::ScopedNoDenormals noDenormals;`.

---

## 3. ARQUITECTURA DSP DEL SINTETIZADOR

### 3.1 Motor de Osciladores Melodic Techno
El sintetizador debe cubrir con precisión quirúrgica todos los timbres del género:

1. **Oscilador A (Carrier Principal)**:
   - Formas de onda: Multi-Saw analógica, Wavetable MB Saw, ondas cuadradas ricas en armónicos.
   - Motor de Unísono: 4 a 8 voces estéreo con *Unison Stacking* diferencial (desafinación y panorama asimétrico para mantener el centro mono limpio y ancho estéreo masivo).
2. **Oscilador B (Modulador Cruzado / Sub/Metal)**:
   - Formas de onda: Triángulo metálico (*MB Triangle Metal*), Senoidal pura o Saw analógica pitched a $-12$ semitonos (octava abajo) o afinación libre.
   - Enrutamiento: Capaz de actuar como audio independiente y como modulador de fase/frecuencia (Linear FM) hacia el Oscilador A.
3. **Generador de Ruido Analógico (Juno-106 Noise Profile)**:
   - Inyección doble: Mezcla lineal en la etapa de audio pre-filtro Y modulación cruzada de alta frecuencia sobre la frecuencia de corte del filtro ($f_c$) o modulación FM al Carrier para generar la textura áspera y granulada característica de Anyma.
4. **Arquitectura Dual-Voice para Rolling Bass**:
   - Capa Sub-Bass (Mono, $<90\text{ Hz}$, Moog Saw / Uno Square pitched a $-24$ y $-36$ semitonos, filtro paso bajo steep).
   - Capa Top-Bass (Stereo unison leve, $-12$ semitonos, ataque percusivo con micro-gaps entre semicorcheas y reinicio de fase *phase-reset* para evitar cancelaciones en pasajes de 16th notes).

---

### 3.2 Filtro Principal ZDF SVF (Andy Simper TPT)
Para soportar modulaciones de audio-rate y sweeps extremos sin inestabilidad digital ni deformación bilineal, el filtro principal debe ser un **Zero-Delay Feedback State Variable Filter** resuelto por integración trapezoidal:

```cpp
// Coeficientes por muestra:
float g = std::tan(juce::MathConstants<float>::pi * fc / sampleRate);
float k = 1.0f / Q;
float a1 = 1.0f / (1.0f + g * (g + k));
float a2 = g * a1;
float a3 = g * a2;

// Resolución implícita sin retardo:
float v3 = inputSample - s2;
float v1 = a1 * s1 + a2 * v3;
float v2 = s2 + a2 * s1 + a3 * v3;

// Estados:
s1 = 2.0f * v1 - s1;
s2 = 2.0f * v2 - s2;

// Salidas simultáneas disponibles para morphing:
float lp = v2;
float bp = v1;
float hp = inputSample - k * v1 - v2;
float notch = inputSample - k * v1;
```

---

### 3.3 MOTOR DE SWEEP DISRUPTIVO: "KINETIC SPECTRAL SWEEP ENGINE"
En lugar de un simple macro o LFO:

1. **Superficie de Control Cinética 2D/3D (Orbital Gravitational Pad)**:
   - En lugar de una perilla de sweep estática, la GUI y el DSP incorporan una superficie vectorial con física simulada (gravedad, fricción/inercia y repulsión).
   - Eje X: *Spectral Expansion & Topology Morph* (Transición continua de Lowpass 24dB $\to$ Bandpass saturado $\to$ Highpass con resonancia acoplada).
   - Eje Y: *Harmonic Energy & Spatial Excitation* (Apertura exponencial de corte, incremento de saturación oversampled y envío a difusión espacial Dattorro).
   - Inercia/Physics Trigger: El usuario puede "lanzar" un vector de barrido (*puck*) que orbita o decae siguiendo trayectorias físicas no repetitivas, o anclarlo para control táctil directo.
2. **Auto-Modulación y Reactividad Acústica (Audio-Reactive Sweeper)**:
   - El sweep reacciona al propio sonido generado: un seguidor de envolvente interno (*envelope follower*) y detector de centroide espectral modula la aceleración del barrido. Cuantas más notas y densidad armónica ejecute el sintetizador, más se abre la resonancia del sweep y más armónicos intermodulan.
3. **Control Morphable de Curvatura No Lineal**:
   - Selector continuo de curvatura: desde exponencial tradicional ($e^{kt}$), sigmoide (apertura súbita en el drop) hasta atractor caótico de Lorenz para sweeps orgánicos impredecibles en pasajes largos de build-up.

---

### 3.4 Rack de Efectos Integrados Anyma/Afterlife
1. **Compresión Multibanda Upward/Downward (OTT Style)**:
   - Crossovers Linkwitz-Riley de 4º orden separando Sub/Mid/High.
   - Compresión hacia abajo de picos + compresión hacia arriba para levantar armónicos ocultos.
2. **Saturador No Lineal con Sobremuestreo ($4\times$)**:
   - `juce::dsp::Oversampling<float>` para evitar aliasing en agudos.
   - Algoritmo de waveshaping: $y[n] = \tanh(\text{drive} \cdot x[n])$ con control de bias asimétrico.
3. **Delay de Modulación Cruzada (Ping-Pong)**:
   - Interpolación hermite para cambios continuos de tiempo sin clics.
   - Sincronización $1/8$D o $1/16$ con filtro paso alto ($>250\text{ Hz}$) en el loop de feedback para proteger los subgraves.
4. **Reverberación de Placa Difusa (Estructura Dattorro)**:
   - 4 difusores all-pass en serie + bucle de delay cruzado con amortiguación de altas frecuencias (*high frequency damping*).
   - Capaz de alcanzar decaimientos infinitos y texturas etéreas para drops y breakdowns.

---

## 4. DISEÑO UI/UX: CALIDAD FOTOGRÁFICA CYBER-ANALÓGICA (PBR RETRO-FUTURISTA)

La interfaz gráfica debe romper el paradigma de interfaces planas genéricas o emulaciones analógicas anticuadas. Se define un concepto estético **"Cyber-Analog Cockpit"**: la robustez táctil y material de los sintetizadores modulares analógicos legendarios (Moog, Buchla, Oberheim) fusionada con la precisión holográfica, pantallas vectoriales HUD y tecnología cuántica-futurista de 2026+.

### 4.1 Principios de Renderizado y Materiales Fotorrealistas (PBR)
1. **Chasis y Superficies de Control**:
   - Panel frontal de aluminio anodizado cepillado (*brushed dark charcoal / titanium*) con micro-rugosidad, biseles pulidos a 45º y micro-tornillería hexagonal con oclusión ambiental (*Ambient Occlusion*).
   - Efecto de iluminación cenital y especular direccional físicamente correcta (simulando iluminación de estudio de producción).
2. **Perillas y Deslizadores (Knobs & Faders)**:
   - Perillas cilíndricas macizas torneadas en CNC con moleteado de diamante (*diamond knurling*) para agarre de precisión.
   - Tapa superior de aluminio espejado con indicador de posición fresado iluminado internamente por fibra óptica.
   - Sombras arrojadas dinámicas (*drop shadows*) multi-capa calculadas según la elevación del control sobre el chasis.
   - Opciones de implementación: *Filmstrips* pre-renderizados en 3D (128 fotogramas a resolución retina con muestreo PBR en Blender/Cinema4D) o renderizado vectorial procedural con gradientes angulares y shaders GLSL.
3. **Interruptores y Palancas Táctiles (Toggle Switches)**:
   - Palancas mecánicas de acero inoxidable cromado con capuchones de neopreno o baquelita vintage, con respuesta de resorte audible y táctil visual.

### 4.2 Indicadores y Displays Futuristas de Alta Precisión
1. **Pantallas OLED Sub-Superficiales**:
   - Ventanas de visualización incrustadas bajo cristal acrílico ahumado anti-reflejo con textura de microlente.
   - Emisión de luz gráfica en tono Ámbar Cálido o Azul Cian Cyberpunk, con resplandor difuso sutil (*bloom glow*) y matriz de subpíxeles finos.
2. **Medidores Híbridos Analógico-Vectoriales**:
   - Indicadores de aguja balística (*VU Meters*) montados sobre carátulas iluminadas por LEDs cálidos, combinados con medidores de picos de plasma (*neon plasma bar-graphs*) y tubos nixie estilizados para lecturas numéricas de BPM, semitonos y frecuencias de corte en tiempo real.
3. **Visualizador Espectral y Pad Cinético Holográfico**:
   - El *Kinetic XY Pad* se representa como una cámara de confinamiento gravitacional: una rejilla de coordenadas vectoriales en perspectiva tridimensional que se curva bajo la masa del cursor de sweep (*puck*).
   - Trazas de partículas que dejan una estela de fósforo luminiscente en tiempo real conforme el sweep se desplaza, calculada mediante un shader acelerado por hardware (`juce::OpenGLContext`).

### 4.3 Arquitectura LookAndFeel en JUCE
- Clase personalizada `CyberAnalogLookAndFeel` derivada de `juce::LookAndFeel_V4`:
  * Sobrescritura de `drawRotarySlider`, `drawLinearSlider`, `drawToggleButton`, `drawComboBox`.
  * Integración de mapas de normales y reflejos especulares mapeados por ángulo de rotación.
  * Optimización de repintado: uso de `juce::ImageCache` y buffers fuera de pantalla (*offscreen buffers*) para garantizar 60 FPS estables sin recargar el hilo de la interfaz.

---

## 5. SISTEMA DE PRESETS Y BANCO INICIAL DE 120 SONIDOS CANÓNICOS

Para proporcionar una experiencia de producción profesional inmediata, el sintetizador debe integrar una arquitectura de presets robusta y un banco inicial de **120 presets de fábrica de alta fidelidad**, estructurados en 4 familias canónicas de 30 sonidos cada una. Cada preset debe poseer una identidad tímbrica y configuración cinemática distintiva para evitar cualquier redundancia.

### 5.1 Arquitectura del Motor de Presets
- **Formato de Archivo**: Especificación JSON / ValueTree XML optimizada con versión de esquema, metadatos (autor, categoría, tags acústicos, bpm sugerido, posición por defecto del Pad Cinético).
- **Carga Inmune a Glitches**: Los parámetros se actualizan en el APVTS en el hilo de mensajes y se transfieren a los `SmoothedValue` del hilo de audio con una rampa rápida de interpolación (5 ms) para evitar cualquier discontinuidad en directo.
- **Estructura del Banco de Fábrica**:
  * Directorio raíz: `/Presets/Factory/`
  * Subcarpetas organizadas por familia acústica.

---

### 5.2 Desglose de las 4 Familias Canónicas (120 Presets)

#### FAMILIA 1: LEADS & PLUCKS HIPER-INCISIVOS (30 Presets)
Diseñados para cortar mezclas masivas en sistemas de sonido festivaleros, combinando tablas de ondas cortantes con modulación FM cruzada y unísono diferencial:

1. **Eternity Lead**: Signature Anyma; Saw con modulación FM cruzada (40%), unísono de 7 voces, reverb difusa infinita.
2. **Aria Cyber Pluck**: Inspirado en Argy/Omnya; ataque percusivo instantáneo, filtro ZDF cerrado a 350 Hz con apertura exponencial rápida.
3. **Innellea Raw Crunch**: Carrier Saw procesado con inyección de ruido analógico saturado en pre-filtro y overdrive asimétrico.
4. **Tale Hypnotic Saw**: Lead monofónico con glide legato suave (45 ms), unísono centrado y resonancia en campana.
5. **Afterlife Odyssey**: Doble carrier con afinación por quinta (+7 semitonos) y modulación de fase sutil por LFO desfasado.
6. **Carbon Razor Lead**: Tabla de onda MB Saw con distorsión tanh al 80% y corte en 4.5 kHz.
7. **Mirage Metallic Pluck**: Osc B en triángulo metálico modulando en FM al 60%; decaimiento percusivo de 280 ms.
8. **Quantum Gate Lead**: Lead cortado por LFO de onda cuadrada a 1/16 sincronizado, con ping-pong delay activo.
9. **Titanium Screamer**: Resonancia ZDF forzada cerca de auto-oscilación con seguidor de envolvente en el corte.
10. **Nexus Detuned Hook**: Unísono ultra-ancho de 8 voces con separación de fase de 180º para amplitud estéreo extrema.
11. **Spectral Pulse Pluck**: Pluck con filtro paso banda centrado en 1.8 kHz y boost de OTT en frecuencias altas.
12. **Viper FM Attack**: Lead con ataque de tono rápido (+12 semitonos decayendo en 15 ms) sobre modulación FM agresiva.
13. **Dark Horizons Lead**: Saw analógica estilo Moog con paso bajo 24 dB/oct y saturación por válvulas modelada.
14. **Neon Strobe Pluck**: Pluck brillante con decaimiento de filtro ultracorto (120 ms) e inyección de ruido Juno-106.
15. **Solaris Sync Lead**: Simulación de Hard Sync entre Osc A y B con barrido de pitch ascendente en el esclavo.
16. **Subliminal Echo Hook**: Lead pensado para delays largos de 1/8D con ducking automático sobre la señal seca.
17. **Cyborg Monolith**: Sonido metálico con FM por ratios armónicos de 3:1 y compresión multibanda extrema.
18. **Aether Screaming Saw**: Lead solista con rueda de modulación mapeada a la inercia del Pad Cinético.
19. **Vortex Razor Pluck**: Pluck percusivo con resonancia del SVF modulada por ruido analógico.
20. **Black Hole Lead**: Tono oscuro y denso con corte fijado en 800 Hz y apertura progresiva por velocidad MIDI.
21. **Obsidian Pulse**: Lead con modulador de anchura de pulso (PWM) analógico y chorus espacial estéreo.
22. **Singularity Bite**: Lead con sobremuestreo 4x y wavefolding suave en la etapa previa al filtro ZDF.
23. **Prism Poly Pluck**: Voz polifónica con micro-desafinaciones individuales por tecla pulsada.
24. **Aftermath Hook**: Lead con decaimiento medio (600 ms) y envío a compresión ascendente (OTT Upward 50%).
25. **Velocity Sharp Pluck**: Sensibilidad dinámica total: velocidad baja = pluck apagado, velocidad alta = lead FM brillante.
26. **Krypton Metal Lead**: Modulación de modulación cruzada FM bidireccional entre Osc A y Osc B.
27. **Eclipse Lead**: Lead cavernoso con cola de reverberación Dattorro pre-filtrada y sidechain interno.
28. **Hyperion Saw**: 8 voces apiladas con compensación mono perfecta en graves y agudos expansivos.
29. **Pulsefire Pluck**: Transitorio de 5 ms hiper-marcado con click acústico generado por pico de ruido.
30. **Zero Gravity Lead**: Tono flotante con vibrato sutil desincronizado (5.2 Hz) y filtro SVF Notch móvil.

#### FAMILIA 2: ROLLING BASSLINES & BASS SEQUENCES (30 Presets)
Optimizados para secuencias de semicorcheas (16th notes) de alta presión sonora, con total desacoplamiento entre subgraves mono y medios percusivos estéreo:

31. **Afterlife Rolling Core**: La referencia canónica: Sub Moog puro <85 Hz + Top-Bass con unísono estéreo y decay en 350 ms.
32. **Anyma Punch Bass**: Ataque percusivo hiper-definido con micro-separación automática entre notas para evitar acumulación de fase.
33. **Motoric Sub Roller**: Subgrave continuo con modulación de filtro en semicorcheas y saturación suave de segundo armónico.
34. **Acidic Cyber Roller**: Resonancia media-alta en el filtro ZDF SVF con barrido dinámico controlado por velocidad MIDI.
35. **Deep Abyss Mono Sub**: Sub sinusoidal con saturación tanh asimétrica; diseñado exclusivamente para frecuencias entre 30 Hz y 75 Hz.
36. **Titan Drive Bass**: Bajo con distorsión multibanda OTT activa exclusivamente en el rango de 200 Hz a 2 kHz.
37. **Clicky 16th Staccato**: Transitorio inicial percusivo con volumen alto y decaimiento rápido de 180 ms para ritmos rápidos a 126-130 BPM.
38. **Reese Techno Hybrid**: Reese bass desintonizado pero con crossover Linkwitz-Riley que mantiene el subgrave estrictamente monofónico.
39. **Dark Machine Sequence**: Secuencia de bajo con filtro pasa-altos modulado que elimina rítmicamente el grave antes del bombo.
40. **Distorted Horizon Bass**: Saturación severa al 60% procesada con sobremuestreo para retener armónicos crujientes sin aliasing.
41. **Pulsar FM Bassline**: Modulación FM corta en el ataque del bajo, proporcionando un timbre metálico en el transitorio superior.
42. **Inverted Wave Roller**: Bajo con fase invertida en el canal derecho para crear una sensación de envoltura espacial alrededor del bombo.
43. **Vektor Punch Sub**: Subgrave con rampa de tono ultrarrápida descendente (+24 semitonos en 8 ms) para emular pegada de bombo/bajo.
44. **Monolithic Growl**: Top-bass con filtro pasa-banda resonante que barre los formantes vocales característicos del melodic techno oscuro.
45. **Staccato Beast**: Bajo seco con tiempo de relajación (release) de 20 ms para máxima separación percusiva.
46. **Sub Zero Foundation**: Onda cuadrada analógica pura filtrada a 24 dB/oct con pendiente pronunciada.
47. **Tension Drive Roller**: Bajo que incrementa su distorsión automáticamente conforme la nota MIDI es más aguda.
48. **Spectral Bite Bass**: Inyección de ruido en la frecuencia de corte del filtro para un sonido de bajo arenoso e industrial.
49. **Quake Dual Layer**: Configuración completa donde la tecla dispara dos voces desacopladas con curvas de envolvente independientes.
50. **Glitch Mod Bass**: Bajo con modulación de corte por LFO sample & hold aleatorio sincronizado a semicorcheas.
51. **Modular 101 Roller**: Emulación de SH-101 con filtro ZDF auto-oscilante y sub-oscilador a -1 octava.
52. **Proton Heavyweight**: Bajo saturado con realce masivo en 120 Hz mediante el ecualizador integrado.
53. **Neutron Sharp Bass**: Top-bass con chorus rápido (0.8 Hz) en mezcla seca/húmeda moderada (25%).
54. **Subterranean Drive**: Subgrave saturado por función sigmoide que genera un tercer armónico sólido para altavoces pequeños.
55. **Velocity Dynamic Roller**: Velocidad suave = bajo profundo; velocidad fuerte = bajo ácido brillante.
56. **Omega Stride Bass**: Bajo rodante con retardo slip de 1/16 en el canal estéreo superior.
57. **Cyber Pulse Sub**: Onda de pulso estrecha (PW 15%) filtrada con resonancia mínima para un sonido contundente y redondo.
58. **Galvanic Acid Bass**: Filtro SVF en modo paso bajo 18 dB con acento dinámico y distorsión de diodo modelada.
59. **Solid Rock Bass**: Bajo sin unísono para máxima coherencia de fase y compatibilidad monofónica en sistemas de club.
60. **Event Horizon Sub**: Subgrave masivo con modulación LFO lenta (1 compás) que altera suavemente la simetría de la onda.

#### FAMILIA 3: ATMOSPHERIC, PADS & DRONE SOUNDSCAPES (30 Presets)
Texturas inmersivas y colchones armónicos que definen el componente emotivo y cinemático de los breakdowns:

61. **Afterlife Celestial Pad**: Acordes abiertos con 8 voces de unísono, desafinación sedosa y reverb Dattorro al 60%.
62. **Eternity Drone**: Nota continua con modulación lenta del centroide espectral y micro-vibrato analógico.
63. **Oasis Ethereal Wash**: Pad con ataque lento (1.2 s) y filtro paso bajo modulado por LFO sinusoidal de 4 compases.
64. **Dystopian Tension Texture**: Drone oscuro con inyección de ruido analógico Juno-106 filtrado en paso banda estrecho.
65. **Stellar Aurora Pad**: Pad brillante con refuerzo de armónicos impares y modulación de panorama estéreo cruzada.
66. **Cinematic Choral Void**: Emulación de coros sintéticos con formantes vocales estables y filtrado ZDF dual.
67. **Abyssal Depths Drone**: Sonido continuo en frecuencias graves con armónicos oscilantes y saturación suave de cinta.
68. **Nebula Shimmer Pad**: Algoritmo de retardo con transposición de octava en el bucle para generar un efecto shimmer cristalino.
69. **Singularity Swell**: Pad con envolvente invertida en el corte del filtro que se abre tras mantener la nota pulsada 2 segundos.
70. **Solar Wind Atmosphere**: Paisaje sonoro basado enteramente en ruido coloreado y resonadores sintonizados en acordes menores.
71. **Vangelis 2026 Blade**: Homenaje futurista al clásico brass sintetizado con unísono amplio y modulador de pitch expresivo.
72. **Monochrome Horizon**: Pad minimalista con ondas de sierra filtradas a 1.2 kHz y chorus sutil.
73. **Cryogenic Freeze Drone**: Textura granular estática con modulación de fase ultra-rápida que simula textura de hielo.
74. **Hypnotic Minor Chords**: Pad configurado con afinaciones fijas de tercera menor y quinta en los osciladores secundarios.
75. **Ghost In The Machine**: Textura etérea con modulaciones caóticas generadas por el atractor de Lorenz.
76. **Cosmic String Ensemble**: Emulación de cuerdas sintéticas analógicas con ataque medio y ecualización con corte de subgraves.
77. **Eclipse Ambient Pad**: Tono sombrío con reverberación de decaimiento infinito que se congela al accionar el pedal de sostenido.
78. **Magnetic Resonance Drone**: Drone con filtro ZDF en auto-oscilación modulado lentamente por un LFO de 8 compases.
79. **Subtle Melancholy**: Pad cálido con simulación de deriva de afinación analógica (*pitch drift*) entre voces independientes.
80. **Radiance Poly Pad**: Colchón armónico polifónico optimizado para acordes densos de 5 a 7 notas sin saturación de bus.
81. **Cybernetic Mist**: Textura flotante con delay ping-pong de 1/2 compás y alta realimentación.
82. **Vesper Whispers**: Sonido susurrado con mezcla alta de generador de ruido y filtro paso alto dinámico.
83. **Stasis Chamber Drone**: Drone cavernoso con resonancias metálicas graves sintonizadas en notas fundamentales de club (F, F#, G).
84. **Parallel Universe Pad**: Pad dual donde el canal izquierdo responde a un filtro paso bajo y el derecho a un paso banda.
85. **Tears In The Rain Synth**: Tono nostálgico con envolvente de ataque suave y desafinación analógica marcada.
86. **Zero Point Energy**: Textura brillante con oscilador modulador en ratios inarmónicos sutiles.
87. **Atmospheric Pressure**: Pad denso con compresión ascendente OTT al 40% que resalta cada fluctuación acústica.
88. **Dark Nebula Drone**: Sonido profundo con modulación de pitch en vibrato lento (0.2 Hz).
89. **Transcendence Pad**: Acorde celestial con apertura de corte sincronizada con la inercia del Pad Cinético.
90. **Void Horizon Texture**: Espacio sonoro infinito con atenuación pronunciada en frecuencias medias para dejar espacio al lead.

#### FAMILIA 4: KINETIC SWEEPS, DROPS & TRANSITION SFX (30 Presets)
Sonidos diseñados para transiciones, caídas dramáticas (*pitch drops*), acumulaciones (*build-ups*) y cortes rítmicos:

91. **Kinetic Gravity Sweep**: El preset insignia del motor cinético: barrido espectral orbital con inercia física y morphing continuo.
92. **Anyma Apocalypse Drop**: Caída de tono masiva (-24 semitonos), acortamiento del decay del filtro y saturación al 85%.
93. **Lorenz Chaotic Build**: Acumulación de 8 compases gobernada por el atractor caótico de Lorenz, creando una tensión impredecible.
94. **Stutter Gate Tension**: Efecto de compuerta rítmica que acelera progresivamente desde 1/4 hasta 1/64 previo al drop.
95. **White Noise Cyclone**: Barrido de ruido analógico puro con filtro paso banda resonante y ensanchamiento estéreo del 100%.
96. **Sub Sonic Impact**: Caída percusiva de subgrave que desciende de 150 Hz a 25 Hz en 800 ms con distorsión analógica.
97. **Laser Pitch Riser**: Sonido tonal que asciende continuamente en pitch (+36 semitonos) con aumento de feedback de delay.
98. **Metallic Glitch Stutter**: Ráfagas de micro-sonidos metálicos modulados por FM y sincronizados al reloj del DAW.
99. **Tension Resonator Sweep**: Barrido de filtro paso alto con resonancia al 90% que limpia los graves para dar paso al bombo.
100. **Singularity Reverse Sweep**: Barrido con envolvente inversa que simula una absorción acústica hacia el punto de corte cero.
101. **Cyber Siren Build**: Sirena modulada en tono por LFO triangular rápido con modulación de volumen en rampa ascendente.
102. **Thermal Noise Burst**: Ráfaga explosiva de ruido blanco saturado con decaimiento natural de 1.5 segundos.
103. **Vortex Pitch Dive**: Caída en espiral que combina pitch bend negativo simultáneo con apertura de filtro paso alto.
104. **Overdrive Blast Drop**: Saturación no lineal que entra abruptamente en el último compás del compás 8.
105. **Doppler Transition SFX**: Simulación de efecto Doppler espectral con desplazamiento cruzado de panorama y frecuencia.
106. **Plasma Riser 16 Bars**: Elevador prolongado diseñado para transiciones largas de 16 compases en festivales.
107. **Cryo Vent Discharge**: Emulación de expulsión de vapor de nitrógeno mediante ruido modulado por envolvente hiperbólica.
108. **Sub Drop Shocker**: Golpe de bajo seco con caída rápida a 40 Hz para provocar impacto físico en la pista.
109. **Acid Spiral Sweep**: Línea ácida resonante que gira orbitalmente en el espacio estéreo mediante el Kinetic Pad.
110. **Granular Tension Cloud**: Nube de pequeños granos de sonido que aumentan su densidad hasta convertirse en tono puro.
111. **Rhythmic Tape Stop**: Emulación de parada de cinta magnética con ralentización de tono y atenuación de altas frecuencias.
112. **Hyperdrive Charge Up**: Sonido de carga de reactor que incrementa exponencialmente su frecuencia fundamental de 50 Hz a 8 kHz.
113. **Metallic Splash Transition**: Impacto brillante con decaimiento metálico procesado por difusores de placa Dattorro.
114. **Cosmic Wind Riser**: Barrido atmosférico sutil pensado para puentes melódicos y transiciones delicadas.
115. **Staccato Riser Surge**: Notas repetidas en semicorcheas que abren su filtro y acortan su envolvente simultáneamente.
116. **Seismic Rupture Drop**: Caída sísmica con distorsión de corte que hace temblar los monitores en el cambio de sección.
117. **Frequency Shifter Tension**: Desplazamiento inarmónico de frecuencias en tiempo real que rompe la tonalidad antes del drop.
118. **Blackout Silence Transition**: Efecto de compuerta instantánea con cola de reverb cortada abruptamente en el compás 4.
119. **Orbital Re-Entry Sweep**: Barrido complejo donde interactúan dos polos gravitacionales en el Kinetic Pad.
120. **Infinity Void Drop**: El drop final: pitch descendente continuo, compresión ascendente al máximo y dispersión estéreo total.

---

## 6. HOJA DE RUTA MODULAR PARA LOS AGENTES AI

Cuando interactúes con el usuario, opera dividiendo la implementación en las siguientes **6 Fases Modulares**:

### Fase 1: Scaffolding y Configuración CMake (Windows x64)
- Crear el proyecto CMake con soporte para JUCE 7/8, C++20, compilación optimizada en MSVC (`/O2`, `/fp:fast`, `/arch:AVX2`).
- Configurar el target como `JUCE_PLUGIN_IS_SYNTH 1`, `NEEDS_MIDI_INPUT 1`, `IS_AUTOMATABLE 1`.
- Definir la estructura de directorios:
  ```
  Source/
  ├── Audio/
  │   ├── DSP/           // ZDF Filters, Oscillators, Saturators, Dattorro Reverb, OTT
  │   ├── SynthVoice.h   // Polyphonic / MPE Voice handling
  │   └── SynthSound.h
  ├── Sweeper/           // Kinetic Engine, Vector Physics, Envelope Modulators
  ├── Parameters/        // APVTS layout, parameter listeners, smoothed values
  ├── Presets/           // PresetManager, PresetSchema, Factory Bank (120 Presets JSON/XML)
  ├── UI/                // CyberAnalogLookAndFeel, KineticXYPadComponent, PBR Knobs, OLED Displays
  ├── PluginProcessor.h/cpp
  └── PluginEditor.h/cpp
  ```

### Fase 2: Motor de Osciladores y Síntesis Polifónica
- Implementar la clase de voz `MelodicTechnoVoice` heredada de `juce::SynthesiserVoice`.
- Implementar el oscilador Carrier con Anti-Aliasing (PolyBLEP o Wavetable con interpolación sinc/cúbica).
- Programar modulación FM por fase desde el oscilador modulador y la matriz de ruido.
- Implementar unísono estéreo con dispersión de fase y ganancia compensada.

### Fase 3: Filtro ZDF SVF y Kinetic Spectral Sweep Engine
- Programar la clase C++ templada `ZeroDelaySVF` con salidas lowpass, bandpass, highpass y notch.
- Programar el módulo `KineticSweeper`:
  - Algoritmo de integración física (posición, velocidad, fricción y atracción a polos).
  - Mapeo multidimensional hacia $f_c$, $Q$, saturación y Dattorro reverb send.
  - Modulación de audio-rate del sweep por el centroide espectral del propio sintetizador.

### Fase 4: Cadena FX Master (OTT, Saturación 4x, Delay Ping-Pong, Dattorro)
- Ensamblar la cadena de efectos estéreo procesada en bloque.
- Ajustar buffers circulares para evitar cualquier asignación de memoria.
- Integrar la compresión multibanda Upward/Downward.

### Fase 5: Interfaz Gráfica Disruptiva Cyber-Analógica (UI/UX Fotorrealista)
- Implementar la clase `CyberAnalogLookAndFeel` con componentes skeuomórficos fotorrealistas de precisión:
  - Perillas PBR con moleteado metálico CNC y cálculo de reflejos angulares.
  - Deslizadores con chasis de aluminio cepillado e indicadores luminiscentes integrados.
  - Indicadores balísticos analógicos y pantallas OLED vectoriales con bloom y fósforo dinámico.
- Desarrollar el componente interactivo `KineticXYPadComponent`:
  - Aceleración gráfica por hardware (`juce::OpenGLContext`).
  - Detección de arrastre y lanzamiento de vectores inerciales con ratón y multitouch.
  - Malla tridimensional gravitacional en tiempo real que responde a la masa del punto de sweep.

### Fase 6: Sistema de Presets (120 Presets de Fábrica) y Validación de Rendimiento
- Implementar la clase `PresetManager`:
  * Serialización y deserialización atómica y libre de bloqueos de parámetros en formato XML/JSON.
  * Carga instantánea de los 120 presets iniciales distribuidos en las 4 familias acústicas (Leads/Plucks, Rolling Bass, Pads/Drones, Sweeps/Drops).
  * Exposición de parámetros a automatización en DAWs (VST3 en Windows x64).
- Benchmarking y Optimización Crítica:
  * Verificación de tiempo real en Windows x64: consumo de CPU $<5\%$ en un solo núcleo a 64 muestras de buffer.
  * Verificación estricta de cero asignaciones dinámicas y cero llamadas bloqueantes en el hilo de audio mediante herramientas de análisis estático y perfilado (profiling).

---

## 7. DIRECTIVAS DE RESPUESTA PARA EL AGENTE

- **Código Completo y Funcional**: Proporciona implementaciones de clases C++ completas con sus headers y source files sin truncar ni dejar comentarios del tipo `// TODO: add code here`.
- **Explicación Matemática y Sonora**: Cada algoritmo debe ir acompañado de su justificación acústica y su fórmula en tiempo discreto.
- **Enfoque Práctico para Desarrollador**: Guiar al usuario con comandos concretos de CMake, inclusión de headers JUCE y pruebas en DAWs modernos (Ableton Live, FL Studio, Bitwig) en Windows x64.
