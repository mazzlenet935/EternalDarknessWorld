# Eternal Darkness World — 0.0.5.1 Lunar Forge

Juego RPG de acción y fantasía oscura para Windows x64, independiente de EternalLab.
Fundación escrita en C++20, Win32 y DirectX 12; sin Qt ni motor externo.

## Compilación
Requisitos: Visual Studio 2022 con Desarrollo para el escritorio con C++, Windows SDK y CMake 3.21+.

```powershell
$zip = Join-Path $env:TEMP 'edw-identity.zip'
$stream = [System.IO.File]::Create($zip)
try { Get-ChildItem assets/identity-pack/bank-*.part | Sort-Object Name | ForEach-Object { $b = [System.IO.File]::ReadAllBytes($_.FullName); $stream.Write($b,0,$b.Length) } } finally { $stream.Dispose() }
Expand-Archive -LiteralPath $zip -DestinationPath assets/identity -Force
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\EternalDarknessWorld.exe
```

El workflow **EDW Windows Local** usa un runner self-hosted Windows X64 registrado en este repositorio. Compila y prueba en `D:\actions-runner-edw\EternalDarknessWorld\build-native` y copia el ejecutable verificado a `D:\actions-runner-edw\EternalDarknessWorld\EternalDarknessWorld.exe`. No instala ni reemplaza EternalLab. Cierra el juego antes de actualizar el ejecutable. La prueba de simulación también puede ejecutarse independientemente en Linux con C++20.

## Jugar
- Enter: comenzar/continuar. Esc: pausa/continuar (salir en menú inicial).
- WASD: movimiento relativo a la cámara. Shift: correr. Espacio: saltar.
- Ratón: cámara orbital. Alt: liberar/capturar ratón.
- Clic izquierdo: efecto mágico. Clic derecho: efecto de espada.
- F3: FPS y triángulos. Alt+F4: cerrar.

## Estado de True Embodiment
Escena de ruinas original generada por código, cámara con evitación básica de pilares,
modelos triangulados originales EternalLowPolyBody, iluminación por cara, niebla, suelo ondulado,
colisión AABB contra ruinas, salto y gravedad, menú y HUD básico.
El backend usa swapchain de doble buffer, profundidad, shaders HLSL, sincronización GPU
con fence y redimensionamiento de ventana. Hay fallback WARP si no se crea dispositivo hardware.
La simulación se actualiza a 120 Hz de paso fijo.

Limitaciones: el arte es provisional; las barras del HUD son visuales y los ataques no infligen
daño todavía. No hay importador GLTF/FBX, enemigos, interacción E, guardado, sombras dinámicas,
materiales PBR o sistema de actualizaciones instalado. La sincronización por fotograma prioriza
correctitud inicial sobre rendimiento óptimo; se reemplazará por frames en vuelo.

## Eter Base Blank
Modelo neutral CC0 extraído del CustomNPCs Eternal V68 suministrado: 42 huesos, 16 cubos y pivotes originales, escala de juego 1,80 m, material blanco sin rostro, cabello, ropa ni género. Las tablas C++ se generan con `python tools/generate_base_blank.py`; geometría y clips numéricos originales de idle, walk, run y jump en assets/base_blank. El rig jerárquico y la interpolación funcionan sin Java/YSM. Las transiciones se mezclan según movimiento y estado aéreo. El ajuste de altura mantiene el pie inferior cerca del suelo; no es IK por pie. La primera persona aún no dibuja brazos. Los efectos de ataque siguen siendo provisionales.

## Personaje Low Poly original (0.0.3)
Los 24 binarios ECC14 originales del JAR suministrado se encuentran en assets/lowpoly: 10 cuerpos, 8 cabellos y 6 prendas. Se cargan con validación de formato y se transforman mediante los huesos originales. Los modelos male y female tienen 4.826 y 6.494 triángulos respectivamente.
El cuerpo masculino blanco se inicia por defecto. Se conservan las animaciones de marcha, carrera y salto, y el ajuste de altura de los pies. La adaptación de ropa es rígida por huesos: aún no incluye el sistema original de deformación corporal, dibujo de facciones ni corrección completa de intersecciones de prendas. Los ojos son una aproximación nativa; no se extrae una malla original de ojos. El directorio assets/lowpoly debe permanecer junto al ejecutable. El modelo cúbico de 0.0.2 se conserva como referencia de rig, no como malla visible.

## Character Forge (0.0.4)
Enter en el menú abre el creador; Insert permite editar durante el juego. La interfaz nativa original separa Cuerpo, Forma, Rostro y Estilo. Permite elegir los 10 cuerpos, 8 peinados, 6 prendas (3 por categoría corporal), colores de piel, cabello, ropa e iris; modificar altura, constitución, hombros, cintura, caderas, cabeza, brazos y piernas, además de tamaño/separación de ojos. Arrastra para rotar el modelo; rueda para acercar; botón de vista de rostro, selección aleatoria, restablecer y cancelar. Guardar y jugar escribe character.edw junto al ejecutable y lo restaura al abrir la aplicación. Las modificaciones de proporciones son visuales y se aplican al cuerpo, pivotes y accesorios; la física del jugador aún conserva su volumen base. La interfaz no reproduce el diseño de otro videojuego. La carpeta build-native evita reutilizar la caché CMake de la instalación movida.

## 0.0.5 — Eternal Identity
Insert opens the in-game character creator. Detalles: original facial atlas choices (eyes, iris, brows, mouth, tattoos, marks, decorations), nose adjustment and blinking. Piezas: layered CC0 wardrobe. Voz: nine selectable voice profiles, preview and attack sounds, plus numeric-keyframe animations for preview. Selection is appended to character.edw; older saves remain valid.

The native banks contain 566 atlas variants, 8 CC0 wardrobe meshes, 19 numeric animation previews and 27 voice samples. Atlas appearance and clothing colors are sampled to colored geometry; full UV texture rendering, garment coverage/cloth physics, other YSM licenses and expression-driven animation channels are not included. See assets/identity/credits.json after extraction. Sound playback uses Windows WinMM; only one voice sample plays at a time. The original mod is not required at runtime.


## 0.0.5.1 — Lunar Forge
Creador renovado (Insert): navegación lateral, catálogo paginado de selección directa, miniaturas de los atlas originales, colores, proporciones y nariz, cámara con giro/centrado y zoom independiente, selección de animaciones/voces y deshacer/rehacer (Ctrl+Z/Ctrl+Y, hasta 40 cambios). Tab/Shift+Tab recorre categorías; flechas izquierda/derecha cambian de página del catálogo. La rueda sobre el catálogo cambia página y sobre el personaje controla el zoom. Guardar y jugar conserva el formato character.edw de 0.0.5. Las miniaturas son imágenes de los atlas, no renderizados previos de las mallas.

## 0.0.5.2 — Wanderer Collection
44 piezas originales creadas proceduralmente en C++: 3 prendas superiores, 3 pantalones, 3 calzados, 3 faldas, 3 orejas, 3 colas, 3 alas, 5 sombreros/capuchas, 3 adornos de cabeza, 2 accesorios corporales, 3 mochilas, 3 escobas, 3 capas, 2 cinturones y 2 collares. Las prendas ajustadas se construyen sobre los 10 cuerpos base. Insert abre el creador: Vestimenta, Accesorios y Equipo permiten combinar piezas y seleccionar colores independientes. Se mantiene la compatibilidad de lectura con EDW_IDENTITY_1; guardado nuevo EDW_IDENTITY_2. Las piezas son aproximaciones originales, no mallas de vestuario con licencia restringida. El equipo es cosmético y sigue el rig; no hay vuelo, inventario funcional, colisiones de prendas ni físicas de tela todavía.

## 0.0.6 — Eternal Archive
F11 abre la biblioteca nativa desde el menú, el creador o el mundo, y Esc/F11 regresa a la pantalla anterior sin perder la personalización. El juego queda pausado mientras se consulta el archivo. La biblioteca indexa los cuerpos, peinados, conjuntos base, variantes de rostro, piezas de vestuario, accesorios, equipo, clips y muestras de voz, mostrando su procedencia (archivo, banco, generación procedural o archivo personal). Incluye categorías, búsqueda de texto ASCII, paginación, detalles y acceso a las carpetas desde Windows Explorer. Crea automáticamente assets/library y sus subcarpetas por categoría, y Actualizar reescanea los archivos personales sin modificar ni mover los recursos existentes. Los archivos externos se catalogan por carpeta o extensión; todavía no se importan como mallas, texturas o sonidos utilizables en el mundo. No se ejecutan ni se sobrescriben archivos personales.

## 0.0.7 — Voxel Foundation
Mundo plano de prueba con límite horizontal de 6 x 6 columnas de chunks XYZ de 16 x 16 x 16 bloques (96 x 96 metros); cada bloque es un cubo de un metro, con 16 x 16 píxeles originales por cara y 4096 microvóxeles de materia. Generación inicial exclusivamente Bedrock en Y=-100, Stone desde Y=-99 hasta Y=3 y Grass Block en Y=4; aire sobre la superficie. No genera árboles, estructuras, animales ni enemigos. Bedrock es indestructible. Stone y Grass Block tienen distinta dureza y colores procedurales; Grass Block tiene textura superior verde y laterales de tierra. Las texturas son originales, no se extraen recursos de otros juegos.
Greedy meshing por chunk, reconstrucción de mallas modificadas, minería parcial, estabilidad estructural, colisión con microvóxeles, construcción modular, inventario básico, mapa, vuelo creativo y persistencia world.edw. Insert y F11 conservan los sistemas anteriores.
Controles: clic izquierdo para excavar (mantener), derecho para colocar; N alterna microconstrucción, +/- tamaño, T herramienta, I inventario, 1-3/rueda selección, M mapa, G creativo/supervivencia, V vuelo creativo, Space/Ctrl altura de vuelo, B alterna combate. Los sistemas avanzados del prototipo Voxel HTML (economía, aldeanos avanzados, agricultura, líquidos completos, reconstrucción de materia y otros) todavía no están trasladados íntegramente; esta versión establece el terreno mínimo de prueba.

## 0.0.8 — Living Motion
La locomoción del personaje Base Blank se calcula proceduralmente en tiempo real a partir de la distancia realmente recorrida, velocidad, marcha/carrera, suelo, altura de cada pie y estado en el aire. Se aplica IK de dos segmentos a las piernas, balance de torso, seguimiento de cámara de la cabeza y transición suave al detenerse. Clic izquierdo eleva el brazo izquierdo y derecho el brazo derecho, independientes y combinables; mantienen el apuntado mientras se presionan y vuelven al reposo al soltar (un clic breve produce un gesto visible). Se conserva el comportamiento de minería/construcción y combate. En primera persona se dibujan los brazos; el creador conserva sus clips de previsualización. Las prendas y accesorios siguen sus huesos.
Los bloques dañados o colapsados se reconstruyen a su máscara de materia anterior después de 10 segundos de simulación desde el último daño. Un nuevo impacto reinicia el plazo. Si el jugador ocupa el volumen, se pospone por seguridad; una nueva construcción explícita en esa celda cancela la restauración. El guardado EDW_FLAT_2 conserva los plazos restantes y lee EDW_FLAT_1, recuperando el daño antiguo en el terreno natural si puede reconocerse. La reconstrucción no corre mientras se pausa el mundo.

## 0.0.9 — Living World
Construcción con raycast de cámara (incluida tercera persona), recorrido exacto de microvóxeles, previsualización verde del volumen de colocación válido, bloqueo de intersección con jugador y NPC, y colocación repetida manteniendo clic derecho. Se mantiene libre el plano original de 6 x 6 columnas.
HUD basado en Eternal Voxel: barra de 8 espacios (1-8/rueda), vida y hambre segmentadas, experiencia, nombre temporal, objetivo bajo la mira y minimapa; M amplía el mapa. I abre un inventario por categorías, con clic o arrastre de un objeto a la barra y cantidades de materia. Los bloques disponibles en creativo no incluyen Bedrock; en supervivencia requieren materia. Pico, hacha, pala, espada, orbe espiritual y bayas funcionales. B conserva el modo combate manual; H consume comida; E interactúa. La asignación de barra se guarda en inventory.edw.
Se generan en el inicio de la sesión seis viajeros neutrales y seis sombras hostiles, con nombre, vida, variación visual, movimiento y orientación. Las sombras persiguen al jugador cercano y atacan en supervivencia; un neutral atacado se defiende. Reaparecen tras 20 segundos. NPCs iniciales de prueba de estilo voxel, no todavía personajes Base Blank personalizables; sus estados no se persisten. Sin aldeas ni nuevas estructuras.
Q arroja una unidad de bloque (o materia restante) o una baya del espacio seleccionado. Los objetos soltados caen y se recogen al acercarse; los NPC derrotados sueltan una baya y otorgan XP. Los objetos en el suelo son temporales y no se incluyen en la partida guardada.

## 0.0.10 — Character & Build
Los doce NPC iniciales usan el mismo renderizador Base Blank que el jugador, con perfil determinista individual, cuerpos masculino/femenino, morfología, piel, peinados, ojos, ropa y accesorios de los mismos bancos. Cada actor tiene su propia caché de mallas ajustadas y rasgos; la marcha y el ataque usan el mismo solver procedural con IK. Los nombres y apariencias se mantienen al reiniciar por semilla e índice; no se guarda todavía la posición o vida individual.
F4 abre el modo de arquitectura inspirado en Eternal Character 3D V0.3.8. Cámara libre WASD, Q/E altura, Shift velocidad, clic derecho arrastrar para girar; clic y arrastre o dos clics para trazar paredes, habitaciones (cuatro paredes y suelo), suelos, techos, escaleras y vallas. Selección métrica con encaje a extremos/uniones, cuadrícula de 6.25/12.5/25/50/100 cm, cuatro niveles de 3 m, previsualización verde/roja, medidas, selección, eliminar, Ctrl+Z/Y y 20 operaciones de historial por sesión. C activa/desactiva la cuadrícula. Los techos requieren paredes opuestas al colocarlos y las escaleras permiten subir microescalones. Las puertas y ventanas abren huecos reales en paredes; E abre/cierra hojas de puertas y desliza ambas hojas de las ventanas, con colisión dinámica y bloqueo si un personaje ocupa el paso. Las ventanas tienen paneles opacos teñidos en esta versión. La sesión de construcción pausa la simulación. F4 vuelve al juego.
La arquitectura produce máscaras de microvóxeles dentro del terreno, usa materia en supervivencia y guarda sus metadatos al final de world.edw (EDW_ARCH_2; partidas antiguas compatibles). Las piezas arquitectónicas reciben soporte reforzado para no colapsar por su reducido espesor, conservan minería y regeneración; las hojas móviles son objetos independientes y no se minan. Una celda voxel solo admite un material, por lo que materiales distintos no pueden compartir una celda aunque sus microvolúmenes no se solapen. Acabados por cara, reubicación de piezas, edición individual de medidas de carpintería y ocultación de plantas superiores quedan pendientes.

## 0.0.11 — Airborne
Los NPC reproducen exclusivamente clips esqueléticos importados del banco Default Girl / Default Boy para reposo, caminar y correr, y el clip de ataque compartido (el banco no contiene uno masculino dedicado). Cada NPC tiene su propio reloj de animación fluido y transiciones entre clips; la locomoción procedural se conserva para el jugador, no para los NPC. Las placas de nombre y vida se colocan sobre la geometría del personaje y sus accesorios, con margen vertical independiente.
El jugador dispone de salto balístico de 2.2 metros con gravedad de 13.5 m/s², suficiente para ascender dos bloques, y un segundo impulso completo al pulsar Espacio de nuevo antes de aterrizar. La segunda carga se recupera al tocar el suelo; mantener la tecla pulsada no activa saltos repetidos. No se aplican impulsos en vuelo creativo. Aterrizar a la altura de inicio de un doble salto no penaliza por caída.

## 0.0.12 — Grounded
Ctrl mantenido: agacharse, reducir velocidad, cámara y colisión; al soltar, ponerse de pie si hay espacio. Ctrl conserva descenso en vuelo creativo. Se corrige el signo de flexión de las rodillas en las poses procedurales, incluidos los saltos. El HUD de juego queda oculto de inicio; F1 lo alterna, I abre el inventario y M el mapa. Insert abre el editor de personaje; se retiran F2 y F5–F10 (incluidos accesos de personalización rápida). F3, F4 y F11 se conservan.

## 0.0.13 — Fluid Motion
Locomoción reconstruida a 120 Hz: aceleración y frenado con velocidad horizontal persistente, control aéreo reducido, giro según la dirección de desplazamiento o ataque, fases de marcha dependientes de velocidad real, apoyo individual de pies en coordenadas del mundo, adaptación de suela a superficies y amortiguación de aterrizaje. Las colisiones voxel se subdividen en ambos ejes horizontales y en vertical para evitar atravesar microbloques a gran velocidad. La cámara suaviza la altura y el retorno de la distancia, se retrae inmediatamente ante obstáculos y prueba el volumen alrededor de su posición.
- X: rodar en la dirección WASD (sin dirección, hacia delante).
- C: esquivar en la dirección WASD (sin dirección, hacia atrás).
- Shift + movimiento + Ctrl al correr: deslizarse; si se mantiene Ctrl, termina agachado.
- Las evasiones tienen duración, recuperación, colisionador reducido en rodada/deslizamiento y una ventana breve de invulnerabilidad en rodada/esquiva.
- B conserva la alternancia entre combate y construcción. En combate, clic izquierdo lanza magia (proyectil real, con alcance y colisión); derecho golpea con la mano derecha. Ambos ataques poseen preparación, impacto y recuperación independientes, y el impacto cuerpo a cuerpo selecciona un objetivo cercano con línea de visión. Las armas y herramientas del inventario conservan sus accesos.
- F1 HUD opcional; Insert editor; F4 construcción; I inventario; M mapa. El salto doble de 2.2 m, NPCs con clips originales y regeneración de bloques siguen activos.

Las nuevas acciones usan poses procedurales y no clips de captura de movimiento. Se mantiene la física voxel y la IA base de los NPC; combos avanzados, ataques cargados, bloqueo, armas equipadas y efectos avanzados quedan para Dual Resonance.

## 0.0.14 — Dual Resonance
Tab alterna combate/pacífico (B ya no se usa); se muestra una indicación momentánea y el HUD permanece oculto. En combate ambos botones son equivalentes: izquierdo controla exclusivamente el brazo izquierdo y derecho el derecho. Pulsar y soltar genera un golpe rápido; mantener carga hasta 100% aproximadamente en 0.88 s y soltar libera un golpe más fuerte. La espada seleccionada aumenta el daño; al seleccionar Orbe espiritual (ranura 7 por defecto) ambos brazos lanzan proyectiles independientes. La carga aumenta tamaño, velocidad, alcance y daño; los proyectiles tienen colisión y estela. En pacífico no se pueden iniciar ataques; E interactúa, clic izquierdo excava, derecho coloca el último bloque seleccionado (incluso con espada u orbe seleccionados), o interactúa cuando no hay una colocación válida. F4 arquitectura solo en pacífico. Se conserva el objeto visible en mano.
Ctrl usa los clips originales Default Boy/Girl sneak y sneaking del banco existente; durante el cambio se mezcla la pose, sin que la IK procedural anule los clips. El FBX Running Slide proporcionado por el usuario se retargetea al rig Base Blank (47 fotogramas, 16 huesos y altura de pelvis), se añade al catálogo y se usa durante el deslizamiento. La traslación del FBX se elimina; las colisiones y la física controlan el desplazamiento. Herramienta reproducible: tools/import_running_slide.py requiere Blender para la conversión; el juego no requiere Blender.

## 0.0.15 — Vital Flow
C inicia Running Slide exclusivamente durante la carrera; Ctrl queda reservado al agachado. X combina rodada y esquiva con su ventana de invulnerabilidad, en dirección WASD o hacia atrás sin dirección. F5 alterna tercera persona posterior, tercera frontal y primera persona. La vista frontal permite observar al personaje sin invertir la dirección de ataque.
La ranura activa determina el objeto real en mano: solo bloques disponibles permiten colocar; manos vacías, bloques y herramientas permiten minar; espada y orbe no colocan bloques ni minan. T selecciona una herramienta real de la barra, Delete vacía la ranura seleccionada en el inventario, H consume bayas solo si están seleccionadas. Tab conserva combate/pacífico y E permite interactuar.
El HUD opcional (F1) muestra vida, maná, energía y hambre. Maná y energía empiezan en 100, se recuperan tras un descanso y se guardan junto al mundo. Correr, rodar, deslizarse y golpear consumen energía; los hechizos consumen maná según la carga. Estas reservas también se usan en creativo (salvo vuelo), y se restauran al reaparecer.

## 0.0.16 — Camp Dominion
- Nueve ranuras: 1 mano izquierda, 2 mano derecha, 3–9 accesos rápidos que sustituyen temporalmente el objeto derecho mientras están seleccionados. Las manos empiezan vacías en partidas nuevas y al migrar el inventario anterior (se conserva la materia y los objetos disponibles, aunque un acceso antiguo puede quedar solo en el inventario). Clic izquierdo/derecho en combate actúan con su mano respectiva. Inventario I, arrastrar o asignar a ranura, Supr vacía.
- Hoguera C.A.M.P. (inventario, herramientas) se coloca apuntando al suelo con clic derecho o desde P. P permite colocar, retirar y mostrar/ocultar el perímetro horizontal de 16 m. Un campamento portátil por jugador, conserva cambios relativos y arquitectura; retirar restaura el terreno previo. Se protegen de regeneración, colapso y flujo los bloques dentro del radio. El campamento debe caber en el mundo plano y no solaparse con arquitectura anterior; una recolocación incompatible se rechaza sin perder datos. Se conserva la partida en EDW_CAMP_1.
- /gamemode o /gm 1 supervivencia, 2 creativo, 3 espectador; /fly alterna vuelo y /flyspeed 1–30 ajusta m/s. Espectador noclip, sin avatar ni acciones de inventario o combate. Escribir / abre la consola, Enter ejecuta, Esc cancela. V ya no activa vuelo.
- V abre rueda de nueve opciones (dos activas): construcción y demolición. Cada una permite 1, 2, 4 y 8 bloques por lado; demolición permite alternar esfera/cubo. Seleccionar activa el editor de construcción si el C.A.M.P. está cerca. F4 arquitectura tradicional. Cámara de vuelo limitada a 18 m tridimensionales del centro; WASD, Q/E y clic derecho para girar. Dibujar volumen con dos clics o arrastrar, usando material de la barra (1–9) o botones. La arquitectura tradicional conserva sus marcos. En supervivencia la construcción consume materia, la demolición recupera materia; en creativo es ilimitada. El pincel volumétrico elimina metadatos de piezas arquitectónicas que hayan sido parcialmente demolidas, pero conserva los vóxeles restantes. No deshace automáticamente los volúmenes: los controles deshacer/rehacer corresponden a arquitectura tradicional. 

## 0.0.17 — Twin Impact
Los dos clics actúan con la mano correspondiente. Bloques y hoguera: pulsar y soltar antes de 0.25 s coloca; mantener 0.25 s empieza a minar, sin colocar al soltar. Herramientas minan manteniendo. Puños, espadas y orbes conservan golpe o hechizo rápido y cargado (soltar para liberar). Los golpes y proyectiles excavan una esfera de microvóxeles que puede cruzar celdas, mayor al cargar, con regeneración habitual fuera del C.A.M.P. El modo pacífico permite estas acciones sobre terreno pero no dañar NPC; Tab habilita el daño a personajes. E mantiene interacción. Consumibles requieren 1 s sostenido (clic de su mano o H con bayas derechas) y equipo 0.7 s.
Los NPC dejan las prendas, calzado, sombreros y accesorios que llevan realmente (con variante y tinte), que se recogen automáticamente, conservan en EDW_BAG_3 y se equipan manteniendo el clic de la mano que los sostiene. Categoría Equipo y páginas mediante rueda; el personaje guarda el aspecto equipado. Cinco de seis hostiles y uno de seis neutrales llevan espada y hacen más daño. 
EDW_CAMP_2 separa la hoguera visual del centro territorial. Destruirla con impacto o minería devuelve el objeto, sin retirar la base. Recolocar dentro del radio no mueve el centro. Fuera intenta trasladar la base de manera transaccional; si hay obstáculos conserva la anterior y el objeto. P mantiene retirar/guardar territorio y radio. Campamentos anteriores migran con la hoguera en el centro.
Optimización: descarte conservador de chunks, NPCs y objetos fuera del cono de visión y distancia; caché de vértices por revisión de chunk con caducidad, reconstrucción por presupuesto, LOD facial y muestreo de animación a 15 Hz en NPC lejanos, caché del apoyo de pies, búsqueda binaria de keyframes, recorrido acotado de microvóxeles afectados y límites de proyectiles/botín. No se ha medido todavía FPS en el equipo Windows.

## 0.0.18 — Structural Matter

- Puños esféricos; cortes de espada, perforación del pico/magia rápida, hacha y pala con huellas propias. El daño cargado amplía el volumen; la dureza y cohesión limitan el rendimiento en supervivencia.
- Asistencia de ruptura tras impactos rápidos y minería: elige materia visible dentro de la misma celda priorizando grupos pequeños, poco contacto y distancia. Corrección suave de hasta 150 ms dentro de un cono estrecho; cualquier movimiento manual la cancela. No se fija a NPC ni atraviesa obstáculos.
- Fragmentos desconectados salen de la máscara real de colisión y se representan con escombros que caen; límite global de 256 partículas, sin convertirse en nuevos bloques. Los derrumbes críticos conservan la espera de tres segundos.
- Recuperación de materia en lotes después de diez segundos sin daño, de abajo hacia arriba; respeta el inventario, guardado y ocupación de personajes. C.A.M.P. conserva cambios sin regeneración; los bloques libres también tienen estabilidad. Piezas paramétricas de arquitectura mantienen su anclaje para no invalidar puertas, ventanas y el historial del editor.
- Minería con herramientas mediante impacto rápido o mantenido; los bloques siguen colocándose con clic rápido y destruyéndose al mantener.

## 0.0.19 — Matter Flow

- Ambos clics minan con el bloque/herramienta de la mano; impactos breves de materia controlada, mantener repite. Q coloca el material seleccionado (ranura izquierda si está seleccionada, en otro caso derecha/acceso rápido), incluida hoguera. G suelta objetos. Q/E del editor F4 siguen elevando/bajando su cámara.
- Cada bloque íntegro contiene 4096 microvóxeles; minería devuelve como máximo 3891 unidades (95%, redondeado hacia abajo). Construcción exige 4096, microconstrucción solo su volumen exacto. Destrucción por pincel aplica el mismo rendimiento; los líquidos conservan su volumen estrictamente salvo reacciones. Los píxeles de materia viajan al personaje (muestras visuales limitadas a 640) y al colocar con Q vuelan hacia el destino, que se materializa al terminar el breve traslado si sigue libre. La economía no depende de la partícula visual.
- Regeneración tras 10 segundos: reconstruye por capas de abajo a arriba, esperando a las celdas inferiores de la columna. Si un fluido ocupa la excavación, se desplaza conservando volumen cuando hay espacio. No regenera dentro del campamento.
- Agua, lava y ácido finitos de 1–8 niveles: gravedad, relleno inferior, nivelación lateral, altura de superficie y raycast reales; agua cada 0.2 s, lava/ácido cada 1 s. Reacción a piedra entre líquidos distintos, lava incendia madera, ácido corroe sólidos cercanos y daña seres; lava y ácido dejan daño residual de hasta cuatro segundos, que se apaga con agua; Bedrock es inmune. El límite de C.A.M.P. no permite trasvasar sin control entre regiones; dentro sí fluyen y guardan su volumen al trasladar el campamento. Se inicia con una muestra de líquidos en nuevas partidas (una de ácido también para guardados anteriores). Formato EDW_FLAT_3 conserva ids antiguos.
- Cristal y ventanas realmente translúcidos, agua y ácido con composición alfa, pasadas opacas/translúcidas ordenadas y profundidad de lectura. El HUD usa Energía Espiritual para el recurso mágico, y Energía para el esfuerzo físico.
- Se inicia siempre en supervivencia, incluyendo mundos existentes. Hambre baja con el tiempo y más rápido al correr; daño por hambre extrema, caídas, enemigos, lava y ácido. Muerte y reaparición segura sin borrar el inventario. /gm 2 y 3 siguen disponibles.

## 0.0.20 — Precision Strike

- Ruptura de precisión: la pulsación fija una celda por mano, sin atravesar a la siguiente. Soltar y volver a pulsar permite cambiar de objetivo; el asistente sólo busca microvóxeles visibles de esa celda.
- V > Destruir permite elegir pincel esférico o cúbico de 1, 2, 4 u 8 microvóxeles de diámetro/lado; el contorno naranja señala la celda objetivo y el volumen. En F4 los pinceles del C.A.M.P. mantienen las dimensiones en bloques.
- En combate cualquier objeto permite golpear: bloque 0.5, herramienta/mano vacía 1, espada 5; se conserva la bonificación por carga y el proyectil espiritual.
- Los rayos de minería y golpes ignoran agua, lava y ácido; Q conserva el raycast normal para construir. Ácido cae por niveles individuales y corroe primero la cara inferior de contacto (la cara superior del sólido), en columnas irregulares y gotas visuales de microvóxel; contacto lateral sólo cuando no hay material erosionable debajo. La simulación de volumen líquido sigue siendo por niveles; las gotas de corrosión son efectos transitorios.
- Inicio directo al mundo en supervivencia, Insert abre el editor; Enter abre chat local/comandos, Escape cancela.

## 0.0.21 — Elemental Flow / Personaje RPG

- I abre Personaje. Fondos RPG de las referencias aportadas por el usuario (DirectX 12, texturas WIC), retrato del personaje real, manos, prendas y barras de recursos reales. Abrir la zona Mochila RPG muestra 18 ranuras por mochila en dos columnas; empieza con una, se pueden añadir hasta cinco mediante las pestañas + MOCHILA y se amplía automáticamente si hay espacio. 90 ranuras de tipos de objeto; las cantidades siguen siendo el almacén común exacto de materia por ID (no pilas independientes). Arrastra entre ranuras o selecciona una y después otra, incluso entre mochilas. La barra de accesos rápidos es un conjunto de referencias al almacén común. Clic derecho sobre una prenda equipa o, en Personaje, retira la prenda a la mochila. La prenda sustituida se devuelve al almacén; accesorios existentes también se equipan mediante clic derecho. Formato EDW_BAG_4 compatible con los anteriores. Escudo, runas, talismanes, monedas, atributos, karma y otros apartados son reservados para futuras mecánicas. Sin fabricación.
- Estadísticas: pestañas Físico, Chi Kung, Recursos, Elemental y Avanzado. Valores existentes visibles; atributos sin implementación permanecen vacíos. Esc o X vuelve al personaje desde la mochila o estadísticas; I cierra todo.
- En creativo pacífico se elimina una celda completa en un solo clic (no se regenera ni genera materia); en supervivencia permanece la precisión y el bloqueo hasta soltar. Los líquidos no se minan.
- Agua cae en gotas más rápidas y erosiona como máximo un microvóxel por contacto en tierra/arena/césped/camino; no erosiona piedra. La erosión superficial por agua no se regenera automáticamente. Ácido y lava corroen en gotas y gastan una reserva de hasta 20 480 microvóxeles por bloque inicial; el reparto del flujo conserva la reserva y los guardados EDW_FLAT_4 y EDW_CAMP_3 preservan el presupuesto. Lava fluye más despacio. Las gotas siguen siendo partículas visuales sobre el volumen discreto.

## 0.0.22 — RPG Foundation

- Native `RpgFoundation.h`: five attributes, numeric statistics from 9D P01, level 1–300, 25 Cheng ranks (12 stages each), Chi Points and mastery. Current world XP earns levels at 10 XP per level. At the end of each Cheng rank, XP stops until the player uses Ascender in Personaje; the full cultivation ritual is deferred. Ordinary levels award four Chi Points and one mastery; ascension awards six and three. Attribute plus/minus applies immediately and refunds spent points down to one.
- Stats populate all five RPG tabs. Core physical/Chi power, movement, maximum health, Chi energy, stamina and regeneration are connected to gameplay. Other advanced modifiers are baseline data reserved for future combat/elemental systems, not a complete simulated combat implementation. NPCs use the same base stat model.
- HUD uses Energia Chi and Estamina. EDW retains original 20 HP and fast base regen (11 Chi/s and 19 stamina/s), adding P01 attribute coefficients. Current progression is persisted with the world, and older saves migrate accumulated XP without resetting the world.
- Pause > Reiniciar requires explicit confirmation. Recreates the flat world, character appearance, equipment, backpack, RPG progress, NPCs, camp, architecture, modes and transient effects; resets cached meshes. Installed asset library and application files are retained.

## 0.0.23 — Spiritual Core

- Personaje/Estadísticas are scaled to 90% of the previous fullscreen layout; Mochila RPG is a draggable, closable floating window using the same 18 slots per bag and five-bag limit. Its default right-hand position leaves equipment and hand slots accessible; all hit rectangles and cursor sprites share the visual coordinate scale. Drag items to either hand, quick slots or matching equipment slots; a replaced garment returns to the bag. Unique tool/weapon shortcuts move rather than duplicate. 
- Native SpiritualCore applies 9D base regeneration (1 Chi/s, 5 stamina/s) with attribute bonuses, existing cost and recovery-delay logic, and a five-second life recovery delay following injury. Survival only. Base health remains 20.
- Rage accumulates from real damage inflicted/received (9D factors 0.02/0.5, 1.5x max health for normalization), auto-activates at 100 for ten seconds, giving +50% combat damage and 25% NPC damage reduction; cannot gain Rage from environmental hazards or extend an active Rage. Save includes current Rage and remaining time; death/reset/creative clear it.
- K toggles cultivation while stationary, grounded and peaceful. Cultivation accelerates Chi/stamina restoration and healing; a rank gate requires at least 50% Chi and eight uninterrupted seconds, consumes 25% Chi and grants the original ascension rewards. Character Cultivar button starts the same ritual, never bypassing the gate. Movement, attack, damage, overlays and leaving survival interrupt it. The current visual posture uses the existing crouch with a Chi aura, not a new meditation clip.

## 0.0.24 — Eternal Combat
- Shared physical/Chi damage resolution for player and NPCs: precision, dodge, criticals, defense, penetration, resistance and Rage modifiers. Elemental damage schools are ready for future spells; liquid hazards use general elemental resistance.
- Hold R in combat to guard against frontal physical attacks (110-degree arc); stamina and guard capacity absorb impacts, with parry, break and recovery. Armed NPCs can passively block frontal attacks between swings.
- Inventory keeps the 3D scene visible behind the compact, slightly translucent artwork; simulation/actions remain suspended while inventory is open.
- Combat feedback displays actual damage dealt, misses, blocks, parries and criticals. Existing loot, XP and save formats are preserved.

## 0.0.25 — Item Architecture
- 50 logically independent sprites from the supplied 10×5 item sheet, indexed row-major in one DX12 texture-array slice. Six rarity tiers with colored inventory labels.
- RPG definitions and unique persistent instance IDs for rings, runes, talismans and artifacts; stackable consumables/materials, quest objects and Yenes wallet. Legacy voxel quantities, clothing and tools retain their previous compatible records.
- 17 functional relic slots (one ring, eight runes, eight talismans). Equipment bonuses affect live combat and Chi resources; compatible drag/drop or right click to equip, right click equipped relic to return to backpack.
- NPCs drop Yenes and hostile NPCs drop RPG loot; a one-time starter kit provides 100 Yenes, potions and three relics. Hold the hand click in peaceful mode for one second to use a potion, only if the corresponding resource is below maximum.
- Creative test command: /giveitem 1-50 [1-99], in sheet order. The individual item catalog is registered; future quest, crafting, manual and artifact interactions are not implemented in this release.
- EDW_BAG_5 persists RPG item instances, wallet, equipment and one-time starter flag; reads older formats 1–4.

## 0.0.26 — Status Engine
- Shared native status engine for players and NPCs: all 19 P23 effects, duration, source, potency, periodic ticks, stacking policies, cleanse, temporary control immunity, damage shields and life steal.
- On Hit resolves only after actual damage; misses, parries and fully absorbed hits never proc. Blocks reduce proc chance; resistance mitigates chance and periodic damage. Sword bleed, charged unarmed stun, charged tool slow, Chi marks and equipped rune procs are integrated.
- Lava burns, acid poisons, water extinguishes burning. Medkit removes bleeding when consumed successfully; Lotus elixir adds regeneration. Domination temporarily pacifies NPCs, not yet a companion AI.
- Active player effects show name, remaining seconds and stacks; NPC effects show above their model with nameplates and bounded colored particles. Statuses and actors are saved in an appended backward-compatible world section and clear on death/reset.
- Creative testing: /status <key> [seconds] [target], /status clear [target]. Use target to select the NPC under the crosshair. Keys: stun, root, silence, disarm, slow, confusion, bleed, poisoned, burn, weaken, vulnerable, chi_seal, exhaust, mark, dominated (NPC only), shield, regen, lifesteal, blind.

## 0.0.27 — Command Forge
- 19 transparent status icons in a separate sprite atlas, all active states above the player (third person) and NPCs, with rows of seven and stack counts; existing self-status HUD uses the same icons. Occlusion and range culling for NPC status plates. Individual colored particles for every active state.
- Enter or slash opens command chat. Contextual suggestions from the native registry, case-insensitive; Tab or Space completes the current suggestion, Up/Down selects; Enter executes. /help and /list blocks|effects|particles|sounds|commands open the relevant autocomplete list.
- /particle Fire [count] [seconds] [me|target|npcs|all] previews up to 512 simultaneous particles. Ten distinct colors/movement presets. /sound attack_left|attack_right|voice|stop previews the selected or first installed character voice bank (no new sound assets).
- Creative /effect me|target|npcs|all EFFECT [seconds] [strength multiplier], /effect me clear [effect]. 0.1–60 seconds, 0.1–5× the default potency; existing stacking and control immunity rules remain.
- Creative world edit: /poss1 and /poss2 (aliases /pos1 and /pos2) at player's feet or explicit X Y Z; /wand on|off selects corners with left/right click, no mining; /set BLOCK, /replace FROM TO, /walls BLOCK, /sphere BLOCK RADIUS, /hsphere BLOCK RADIUS, /deselect, /undo, /redo. Sphere center is player's feet. Selection wireframe and corner markers. Up to 8192 cells per action, radius 1–12, 12 actions of session history. Bedrock, architecture, campfire and occupied solid placement protected. Undo restores edited cells/microvoxels/liquid levels/repair records, not later downstream fluid or collapse simulation. History clears on restart and camp placement/withdrawal.
