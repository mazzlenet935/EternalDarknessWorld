# Cómo compartir una función en EDW

Elige qué necesita recibir quien entra tarde.

| Dato | Mecanismo | Al entrar |
| --- | --- | --- |
| Apariencia, tela, manos | Flow::Cosmetic | Último valor por jugador conectado |
| Vida visible | Flow::ServerState | Último valor publicado por el servidor |
| Lanzamiento de orbe | Flow::ServerEvent | Solo eventos nuevos |
| Cambios del terreno | WorldJournal con TerrainEdit | Historial del mundo guardado |

## Ejemplo de aspecto nuevo

Para compartir un aura con ocho variantes, añade este campo a RemoteState en src/RemoteState.h.

```cpp
std::map<uint64_t,int> aura;
```

En src/SharedFeatures.h define el lector antes de catalog.

```cpp
inline bool auraValue(std::string_view data,int& n){
    return fields(data,n)&&n>=0&&n<=7;
}
```

Añade una entrada a catalog. El límite es de un byte y el intervalo mínimo entre envíos es de 100 ms.

```cpp
state<&RemoteState::aura,auraValue>("player.aura.v1",Flow::Cosmetic,1,100),
```

Al conectar y cuando cambie la selección local, llama a
`onlineGame.publish("player.aura.v1",std::to_string(n))`.
Para dibujar, consulta `onlineGame.aura.find(actorId)`. Usa la apariencia base si falta el dato.
El sistema asigna el autor según la sesión, agrupa cambios rápidos, entrega el último valor a quien entra y limpia la selección remota al salir. Usa claves únicas y versionadas. Distribuye los recursos gráficos con el juego.

## Poderes y bloques

Para un efecto instantáneo, sigue CAST en src/SharedFeatures.h y src/server/SharedCombat.inl. Registra la cola y su lector. El servidor comprueba la acción antes de publicar el evento. Para un efecto duradero, registra también el estado con su vencimiento. Separa el daño de la presentación visual.

Para bloques nuevos con el mismo comportamiento de excavación usa DIG. Para operaciones distintas, como colocar un bloque con orientación, define una regla con Value, limit, valid, encode y decode en src/WorldJournal.h. Incluye el identificador estable del bloque y las coordenadas. Valida permisos, alcance y recursos en el servidor. Conecta commit al guardado del mundo, difunde solo tras el éxito, recupera los datos al abrir y usa replay al conectar. Implementa la aplicación en el cliente. Consulta src/server/ServerWorld.hpp y src/Online.cpp. DIG conserva el límite actual de 128 cambios.

Los canales públicos no son adecuados para inventarios privados, permisos o invitaciones. Esos datos requieren destinatarios y autorización explícitos.

## Verificación

Ejecuta ReplicationChannels y OnlineDedicated con CTest. Comprueba el cambio con dos clientes, reconecta el segundo y reinicia el servidor para probar los datos persistentes. Prueba también cargas malformadas y acciones sin permiso.
