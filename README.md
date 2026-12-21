# Eternal Darkness World — 0.0.2 Embodiment

Juego RPG de acción y fantasía oscura para Windows x64, independiente de EternalLab.
Fundación escrita en C++20, Win32 y DirectX 12; sin Qt ni motor externo.

## Compilación
Requisitos: Visual Studio 2022 con Desarrollo para el escritorio con C++, Windows SDK y CMake 3.21+.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\EternalDarknessWorld.exe
```

El workflow **EDW Windows Local** usa un runner self-hosted Windows X64 registrado en este repositorio. Compila y prueba en `D:\actions-runner\ESS Native 2\EternalDarknessWorld\build` y copia el ejecutable verificado a `D:\actions-runner\ESS Native 2\EternalDarknessWorld\EternalDarknessWorld.exe`. No instala ni reemplaza EternalLab. Cierra el juego antes de actualizar el ejecutable. La prueba de simulación también puede ejecutarse independientemente en Linux con C++20.

## Jugar
- Enter: comenzar/continuar. Esc: pausa/continuar (salir en menú inicial).
- WASD: movimiento relativo a la cámara. Shift: correr. Espacio: saltar.
- Ratón: cámara orbital. F5: primera/tercera persona. Alt: liberar/capturar ratón.
- Clic izquierdo: efecto mágico. Clic derecho: efecto de espada.
- F3: FPS y triángulos. Alt+F4: cerrar.

## Estado de Embodiment
Escena de ruinas original generada por código, cámara con evitación básica de pilares,
modelo Eter Base Blank original, iluminación por cara, niebla, suelo ondulado,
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
