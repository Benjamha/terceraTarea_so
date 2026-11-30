# Tarea 3 - Simulación de asignación de archivos

Sistemas Operativos, Universidad Diego Portales.

Simulador en C++ de tres mecanismos de asignación de almacenamiento secundario: **contigua**, **enlazada** e **indexada**.

Integrantes: Benjamín Herrera

Video: https://drive.google.com/file/d/1ym8b3rtM7706hUezPkrzfoc4q6igqhsJ/view?usp=drive_link

## Compilar y ejecutar

Probado en Linux (Ubuntu en WSL2).

```bash
g++ -Wall -Wextra -std=c++17 -o simulador simulador.cpp -lpthread
./simulador
```

Para pruebas rápidas, sin esperar un segundo real por cada tick de la simulación:

```bash
SIM_RAPIDO=1 ./simulador
```

## Parámetros

El programa los pide por teclado y los valida (deben ser enteros positivos):

1. Tamaño del disco (MB).
2. Tamaño de cada bloque (KB). No puede superar el tamaño del disco.
3. Mecanismo: `1` = contigua, `2` = enlazada, `3` = indexada.
4. Tamaño mínimo de archivo (KB).
5. Tamaño máximo de archivo (KB). Debe ser mayor o igual al mínimo.

Ejemplo: disco `10`, bloque `4`, mecanismo `1`, mínimo `8`, máximo `64`.

## Funcionamiento

- El disco se divide en `tamaño del disco / tamaño de bloque` bloques. El vector `bloques` guarda el id del archivo dueño de cada bloque, o `-1` si está libre.
- **Cada 2 segundos** se crea un archivo de tamaño aleatorio dentro del rango dado. Cada archivo guarda la lista de sus bloques de datos y, en el caso indexado, de sus bloques índice.
- **Desde los 30 segundos, cada 5 segundos**:
  - Se elimina un archivo aleatorio y se liberan sus bloques.
  - Se simula el acceso a una posición lógica de un archivo aleatorio. Se muestra la posición, el bloque lógico, el bloque físico y la cantidad de accesos necesarios.
  - Se muestra la fragmentación externa del disco.
- La simulación termina cuando no hay espacio para un nuevo archivo o, en el caso contiguo, cuando la fragmentación externa impide encontrar un hueco suficiente. Al terminar se muestran las estadísticas.

## Funciones principales

| Función | Qué hace |
|---|---|
| `pedirParametros` / `leerNumero` | Lee y valida los datos de entrada |
| `crearDisco` | Divide el disco en bloques y los marca como libres |
| `asignarArchivo` | Asigna bloques según el mecanismo elegido |
| `buscarHuecoContiguo` | Busca el primer hueco de bloques seguidos (first-fit) |
| `crearArchivo` | Crea un archivo aleatorio y reporta si no hay espacio |
| `eliminarArchivoAleatorio` | Libera los bloques de un archivo activo al azar |
| `accederArchivoAleatorio` | Localiza el bloque físico de una posición lógica y cuenta accesos |
| `calcularFragmentacion` / `mostrarFragmentacion` | Calcula y muestra la fragmentación externa |
| `mostrarEstadisticas` | Muestra las estadísticas finales |

## Decisiones de diseño

- Un puntero o número de bloque ocupa 4 bytes.
- **Contigua:** se usa first-fit. El acceso cuesta 1, porque la dirección se calcula como inicio más desplazamiento.
- **Enlazada:** cada bloque usa 4 bytes para el puntero al siguiente, así que guarda `tamaño de bloque - 4` bytes de datos. Para acceder al bloque lógico `i` se recorre la lista desde el primer bloque, por lo que cuesta `i + 1` accesos.
- **Indexada:** un bloque índice guarda `tamaño de bloque / 4` punteros. Si un archivo necesita más, se encadenan bloques índice (la última entrada de cada uno apunta al siguiente). Los bloques índice cuentan como espacio usado. Acceder cuesta los bloques índice recorridos más 1 bloque de datos.
- **Fragmentación externa:** `(1 - hueco libre mayor / bloques libres) * 100`. Se muestra también la cantidad de huecos. Es significativa en la asignación contigua; en enlazada e indexada se muestra por completitud, porque esos mecanismos pueden usar bloques no contiguos.
- Los archivos eliminados quedan marcados como inactivos, sin borrarse del vector, para mantener estables los identificadores.

## Estadísticas finales

Al terminar se muestran: bloques usados y libres (y porcentaje de utilización), bloques índice en uso (indexada), archivos creados, eliminados y activos, fragmentación externa y promedio de accesos por búsqueda.
