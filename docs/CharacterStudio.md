# Character Studio 0.0.40

**Insert** abre una copia del jugador actual. **Aplicar modelo** actualiza character.edw y vuelve al juego. **Guardar** escribe una plantilla en Modelos y conserva al jugador anterior. **Cerrar** descarta la edición en curso. El formato EDW_MODEL_4 añade volumen y asignaciones de movimiento. Se leen modelos V1 a V3 y apariencias anteriores.

- **ECC** abre Forma. Pechos y Glúteos ofrecen siete niveles, del 0 al 6. La ropa ajustada usa el mismo cambio de volumen.
- **EAL** abre la biblioteca de recursos. Esc o F11 regresa al editor sin perder la edición.
- **EAS** abre Animaciones. Elige el estado con las flechas, prueba un clip y pulsa Asignar. Por defecto retira la asignación. El modelo guarda una elección por estado. AFK entra tras 30 segundos sin movimiento ni cambios de vista. Si no tienen clip propio, AFK, agachado en movimiento y caída pueden heredar los de reposo, agachado y salto respectivamente.
- Seleccionar una pieza abre Transformar con ejes de posición, giro, escala, anclaje, muestras y rueda RGB. Catálogo permite volver a elegir. Añadir otra crea una capa separada.
- **Raza** guarda una copia completa de la apariencia y sus animaciones en races.edw. Nueva raza captura el diseño actual. Al elegir una raza con diseño guardado, ECC carga una copia. Edita en cualquier sección y vuelve a Raza para guardar sus cambios. Las seis etiquetas iniciales conservan la apariencia actual hasta que guardes su primer diseño. Renombrar y eliminar solo afectan al catálogo. En la primera apertura se buscan nombres personalizados en los archivos .edmodel existentes.

El cabello utiliza contactos aproximados con la cabeza, el cuello, los hombros, los brazos, el torso y la pelvis. Las piezas con anclaje manual conservan sus transformaciones explícitas. Peinados extremos, armaduras voluminosas y poses muy flexionadas pueden requerir ajustes.
