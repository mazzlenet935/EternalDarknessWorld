# Movimiento secundario en EDW 0.0.39

En V68, Default Girl tiene una jerarquía bajo Head → Hair_All con ramas para flequillo, laterales, coletas y cabello trasero. La animación Hair_Physics evalúa expresiones de segundo orden con velocidad vertical, horizontal, giro e inclinación de cabeza. En paralelo, parallel0 transforma Breast, hijo de UpperBody. Su movimiento combina la velocidad vertical y la horizontal, y su rotación lateral sigue la velocidad angular.

El formato YSM de piezas del inventario ya trae todos los triángulos del cabello en Head (10). Base Blank declara Chest (5) y Hair (13), pero la malla femenina y las tres prendas inspeccionadas asignan el torso a UpperBody (4). Las animaciones numéricas importadas tampoco conservan expresiones dinámicas. Por eso un cambio directo de nombre de huesos no transmite el movimiento.

## Adaptación

- SecondaryMotion.h calcula los filtros en C++ por personaje, después de componer la animación y los ajustes del editor. El reloj de la vista previa y el cambio de modelo reinician el historial cuando corresponde.
- Cuatro tramos virtuales propagan el movimiento desde la cabeza. Una función continua de altura mantiene fija la coronilla. La profundidad modula la respuesta del flequillo y los mechones laterales. Las piezas con anclaje manual mantienen su transformación explícita.
- El torso femenino, o un personaje con forma de pecho seleccionada, usa un pivote virtual en la parte frontal de UpperBody. Piel y prendas superiores comparten los pesos y la transformación. Se conservan los tamaños existentes.
- No se evalúa MoLang en ejecución. Esta versión no reconstruye cadenas individuales por peinado ni resuelve colisiones físicas del cabello con armaduras.

## Comprobación visual

En ECC, seleccionar un peinado largo y alternar entre reposo y carrera desde Animaciones. Revisar también de perfil con una prenda superior. En el mundo, girar, saltar y detenerse en tercera persona. Verificar que la coronilla quede unida, que el cabello se estabilice y que la ropa acompañe al torso. La rotación de la cámara libre del editor no altera el movimiento del personaje.
