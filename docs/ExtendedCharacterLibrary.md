# Biblioteca de personajes 0.0.37

En ECC abre **Peinados** para seleccionar el cabello y arrastra sobre la rueda para teñirlo. Los índices guardados 1–8 siguen siendo LowPoly y 9–12 corresponden a MorePlayerModels. Los índices 13–48 siguen el orden del API V68 de JRHC. El 13 es el primer preset, con 56 longitudes cero. Los índices 49–54 usan la zona de la cabeza de las seis texturas de CustomNPCs, proyectada sobre Base Blank. Las tarjetas de MorePlayerModels conservan la máscara y el sombreado del recorte de 8 × 12 píxeles. La geometría queda fija respecto al hueso Head. Los cuatro segmentos articulados de JRHC se calculan al cargar el catálogo.

**Animaciones** permite saltar por grupo y F11 permite buscar por nombre. Los 19 clips previos y Running Slide mantienen sus índices. El banco extended.edb añade 512 clips con pistas numéricas distintas tras el ajuste a Base Blank.

| Fuente | Adiciones |
| --- | ---: |
| Studio 2 | 12 |
| Base Blank | 39 |
| Default Girl | 72 |
| MorePlayerModels | 3 |
| Kimetsu | 107 |
| Epic Fight | 240 |
| ParCool | 39 |

Default Boy y la copia de Base Blank en Yes Steve Model repiten pistas. El importador conserva las pistas numéricas reconocidas y usa interpolación lineal. Omite expresiones dinámicas, pistas vacías, huesos incompatibles y traslaciones que separarían las articulaciones. Los cuadrúpedos y las colas necesitan su propio esqueleto. El adaptador EAN2 usa las máscaras originales y transforma los ángulos de siete grupos al sistema de Base Blank. Es una adaptación al esqueleto del juego, sin simulación de los controladores Java.

## Regeneración para desarrollo

Desde la raíz del repositorio, con Python 3 y Pillow para la extracción de texturas, ejecuta los siguientes comandos con la ruta al JAR V68.

```powershell
python tools/extract_hair.py "C:\ruta\V68.jar"
python tools/import_extended.py "C:\ruta\V68.jar"
```

## Banco YSM local opcional

El catálogo de YSM mantiene el filtro CC0 de tools/import_identity.py en la distribución. Para usar los otros recursos de tu copia en una instalación local autorizada, cierra el juego y pasa también la carpeta de instalación. Solo este paso de conversión requiere Python 3. Usa el mismo JAR V68. Conserva los créditos y revisa los permisos de cada fuente antes de compartir recursos.

```powershell
python tools/import_extended.py "C:\ruta\CustomNPCs-1.20.1-Eternal-Biblioteca-V68-JAVA17(4).jar" "D:\actions-runner-edw\EternalDarknessWorld"
```

Esto escribe ysm-local.edb y ysm-local-credits.json en assets/identity de la instalación y añade 63 clips únicos al final. Para mantener sus referencias en los personajes guardados, conserva el mismo banco local. El juego carga los bancos directamente en C++.
