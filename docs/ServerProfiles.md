# EDW 0.1.4 · Configuración y extensiones

## Cliente

Los dos archivos de `config` viven junto al ejecutable y son comunes a todas las cuentas de esa instalación. Cierra los clientes antes de sustituirlos. El juego vuelve a generar los archivos ausentes al arrancar. Al migrar una instalación anterior importa un `render.edw` válido y conserva una copia `render.edw.bak`.

En `config/edw.toml` puedes elegir el tamaño inicial de ventana y si se abre maximizada.

```toml
[window]
width = 1280
height = 720
maximized = false
```

En `config/edw-client.toml` se guardan los ajustes gráficos y la sensibilidad del ratón. EDW admite los campos enteros y booleanos de estos ejemplos. Los cambios de la pantalla de ajustes vuelven a escribir los campos conocidos del archivo del cliente.

```toml
[client]
viewDistance = 75
entityDistance = 50
quality = 0
animation = 1
effects = true
labels = true
minimap = true
mouseSensitivity = 100
```

La distancia de vista acepta 25–105 metros y la de entidades 10–50. Calidad y animación aceptan 0–2. La sensibilidad acepta 10–300 por ciento.

## Cuenta y mundos

Al iniciar sesión se guarda una sesión cifrada para el usuario de Windows durante 30 días. La última cuenta válida se selecciona al arrancar. Cambiar de cuenta conserva las demás sesiones. Cerrar sesión borra la activa del dispositivo. Olvidar sesión permite retirar una entrada concreta. En una PC compartida cierra u olvida tus sesiones antes de salir.

La vista de Cuenta muestra el avatar base. El servidor guarda las prendas equipadas en `Worlds/<mundo>/Equipment`, la posición en `Players` y la mochila en `Inventories`. Los archivos de cada jugador usan su UUID. Los diseños locales de sastrería se separan por cuenta y mundo. Para copiar un mundo completo detén el servidor y conserva también `world.id`. Si clonas un mundo y quieres independizar su caché local de sastrería, quita el archivo de ID solo de la copia antes de abrirla.

## Servidor

Arranca el servidor una vez para crear sus carpetas. Edita los archivos con el servidor cerrado. Conserva una copia del mundo antes de moverlo. La base de cuentas sigue fuera de Server.

| Archivo dentro de Server | Función |
| --- | --- |
| Config.json | Nombre, puerto, capacidad, mundo, autoguardado, PvP, NPC, daño y chat |
| server.properties | Mensaje de entrada, lista blanca, tiempo de inactividad y permiso de efectos externos |
| Worlds/<mundo>/world.properties | Semilla al crear el mundo y radio protegido alrededor de la aparición |
| Permissions/<mundo>/Players | Registro de jugadores y sus UUID |
| Permissions/<mundo>/Admins | Administradores con comandos |
| Permissions/<mundo>/Builders | Excavación dentro del alcance permitido y fuera del área protegida |
| Permissions/<mundo>/Allowed | Excepciones de acceso para la lista blanca |
| Permissions/<mundo>/Banned | Bloqueo incluso para administradores |

Crea archivos vacíos con el UUID como nombre sin extensión en la carpeta del permiso. Para retirarlo elimina el archivo. Se aplica al reconectar. En consola también puedes usar `/admin set nombre`, `/admin del nombre`, `/list`, `/save` y `/kick nombre`. También puedes usar `/ban`, `/pardon`, `/allow`, `/disallow`, `/builder set` y `/builder del` seguidos de un nombre conectado o un UUID. Añade tu UUID a Allowed o Admins antes de activar la lista blanca.

```properties
motd=Bienvenido a EDW
white-list=false
player-idle-timeout=0
allow-external-shaders=false
allow-external-textures=false
```

El tiempo se mide en minutos sin desplazamiento. Cero lo desactiva. La semilla se configura antes del primer arranque creando `Worlds/<mundo>/world.properties` con `level-seed=12345`. Cero elige una semilla aleatoria. Usa `spawn-protection=8` para proteger ocho metros. Los administradores pueden excavar dentro del radio.

## Paquetes EDW

Las carpetas del servidor están en Server. Las personales están en `Profiles/<UUID>` junto al juego, o en `Profiles/Guest` para invitados. Para probar un paquete, quita el sufijo `.example` de un ejemplo y vuelve a entrar al mundo. Reinicia el servidor si modificaste sus paquetes. Solo se leen archivos con extensión `.edwpack`, hasta 16 KiB por archivo. Usa una opción por línea sin espacios alrededor del signo igual. Si hay varias definiciones gana el último archivo en orden alfabético.

| Carpeta | Opciones compatibles |
| --- | --- |
| Mods | `chiRegenPercent=140` ajusta la regeneración de Chi entre 25 y 300 % |
| Shaders | `red=115`, `green=100` y `blue=85` ajustan la iluminación RGB entre 25 y 200 % |
| TexturePacks | `terrain8` usa 64 dígitos hexadecimales en minúsculas para una textura repetida de 8 × 8 sobre el terreno |
| Plugins | Solo servidor. `welcome` sustituye el mensaje de entrada y `blockChat=true` desactiva el chat de jugadores |

En Historia se aplican los paquetes personales. En línea el servidor envía los valores efectivos. Los mods personales quedan fuera. El servidor puede permitir por separado que cada cliente reemplace shaders y texturas. Salir restaura el perfil local. Esta versión admite datos declarativos de EDW. No ejecuta archivos JAR, DLL, scripts ni código de shaders descargado.
