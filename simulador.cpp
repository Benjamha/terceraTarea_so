#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>

using namespace std;

const int TAMANO_PUNTERO = 4;

enum Mecanismo { CONTIGUA = 1, ENLAZADA = 2, INDEXADA = 3 };

struct Parametros {
    long tamanoDiscoMB;
    long tamanoBloqueKB;
    Mecanismo mecanismo;
    long minimoArchivoKB;
    long maximoArchivoKB;
};

struct Disco {
    int totalBloques;
    int bloquesLibres;
    long bytesPorBloque;
    vector<int> bloques;
    vector<int> siguiente;
};

struct Estadisticas {
    int creados;
    int eliminados;
    long sumaAccesos;
    int busquedas;
};

struct Archivo {
    int id;
    bool activo;
    long tamanoKB;
    long tamanoBytes;
    vector<int> bloquesDatos;
    vector<int> bloquesIndice;
};

string nombreMecanismo(Mecanismo mecanismo) {
    if (mecanismo == CONTIGUA) return "contigua";
    if (mecanismo == ENLAZADA) return "enlazada";
    return "indexada";
}

long leerNumero(const string& mensaje, long minimo) {
    long numero;
    while (true) {
        cout << mensaje;
        if (cin >> numero) {
            if (numero >= minimo) return numero;
            cout << "El valor debe ser mayor o igual a " << minimo << endl;
        } else {
            if (cin.eof()) {
                cout << "Entrada terminada" << endl;
                exit(1);
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Debe ingresar un numero entero" << endl;
        }
    }
}

Parametros pedirParametros() {
    Parametros p;
    p.tamanoDiscoMB = leerNumero("Tamano del disco (MB): ", 1);

    while (true) {
        p.tamanoBloqueKB = leerNumero("Tamano de cada bloque (KB): ", 1);
        if (p.tamanoBloqueKB <= p.tamanoDiscoMB * 1024) break;
        cout << "El bloque no puede ser mas grande que el disco" << endl;
    }

    while (true) {
        long opcion = leerNumero("Mecanismo (1 = contigua, 2 = enlazada, 3 = indexada): ", 1);
        if (opcion >= 1 && opcion <= 3) {
            p.mecanismo = static_cast<Mecanismo>(opcion);
            break;
        }
        cout << "Opcion invalida" << endl;
    }

    p.minimoArchivoKB = leerNumero("Tamano minimo de archivo (KB): ", 1);
    while (true) {
        p.maximoArchivoKB = leerNumero("Tamano maximo de archivo (KB): ", 1);
        if (p.maximoArchivoKB >= p.minimoArchivoKB) break;
        cout << "El maximo debe ser mayor o igual al minimo" << endl;
    }
    return p;
}

Disco crearDisco(const Parametros& p) {
    Disco disco;
    disco.bytesPorBloque = p.tamanoBloqueKB * 1024;
    disco.totalBloques = static_cast<int>(p.tamanoDiscoMB * 1024 / p.tamanoBloqueKB);
    disco.bloquesLibres = disco.totalBloques;
    disco.bloques.assign(disco.totalBloques, -1);
    disco.siguiente.assign(disco.totalBloques, -1);
    return disco;
}

void mostrarResumen(const Parametros& p, const Disco& disco) {
    cout << endl;
    cout << "Disco de " << p.tamanoDiscoMB << " MB con " << disco.totalBloques
         << " bloques de " << p.tamanoBloqueKB << " KB" << endl;
    cout << "Mecanismo: " << nombreMecanismo(p.mecanismo) << endl;
    cout << "Archivos de " << p.minimoArchivoKB << " a " << p.maximoArchivoKB << " KB" << endl;
    cout << endl;
}

void mostrarMapa(const Disco& disco) {
    for (int i = 0; i < disco.totalBloques && i < 200; i++) {
        cout << (disco.bloques[i] == -1 ? '.' : '#');
    }
    cout << endl;
}

long numeroAleatorio(long minimo, long maximo) {
    return minimo + rand() % (maximo - minimo + 1);
}

int bloquesDatosNecesarios(long tamanoBytes, const Disco& disco, Mecanismo mecanismo) {
    long bytesUtiles = disco.bytesPorBloque;
    if (mecanismo == ENLAZADA) bytesUtiles -= TAMANO_PUNTERO;
    return static_cast<int>((tamanoBytes + bytesUtiles - 1) / bytesUtiles);
}

int bloquesIndiceNecesarios(int bloquesDatos, const Disco& disco, Mecanismo mecanismo) {
    if (mecanismo != INDEXADA) return 0;
    int punterosPorBloque = static_cast<int>(disco.bytesPorBloque / TAMANO_PUNTERO);
    if (bloquesDatos <= punterosPorBloque) return 1;
    return (bloquesDatos - 1 + punterosPorBloque - 2) / (punterosPorBloque - 1);
}

int buscarHuecoContiguo(const Disco& disco, int cantidad) {
    int seguidos = 0;
    for (int i = 0; i < disco.totalBloques; i++) {
        if (disco.bloques[i] == -1) {
            seguidos++;
            if (seguidos == cantidad) return i - cantidad + 1;
        } else {
            seguidos = 0;
        }
    }
    return -1;
}

int asignarArchivo(Disco& disco, Mecanismo mecanismo, Archivo& archivo) {
    int datos = bloquesDatosNecesarios(archivo.tamanoBytes, disco, mecanismo);
    int indices = bloquesIndiceNecesarios(datos, disco, mecanismo);
    int total = datos + indices;

    if (disco.bloquesLibres < total) return 1;

    if (mecanismo == CONTIGUA) {
        int inicio = buscarHuecoContiguo(disco, total);
        if (inicio == -1) return 2;
        for (int i = 0; i < total; i++) {
            disco.bloques[inicio + i] = archivo.id;
            archivo.bloquesDatos.push_back(inicio + i);
        }
    } else {
        int asignados = 0;
        for (int i = 0; i < disco.totalBloques && asignados < total; i++) {
            if (disco.bloques[i] != -1) continue;
            disco.bloques[i] = archivo.id;
            if (asignados < indices) archivo.bloquesIndice.push_back(i);
            else archivo.bloquesDatos.push_back(i);
            asignados++;
        }
    }

    if (mecanismo == ENLAZADA) {
        for (int i = 0; i < datos; i++) {
            if (i + 1 < datos) disco.siguiente[archivo.bloquesDatos[i]] = archivo.bloquesDatos[i + 1];
            else disco.siguiente[archivo.bloquesDatos[i]] = -1;
        }
    }

    disco.bloquesLibres -= total;
    return 0;
}

void mostrarBloquesArchivo(const Archivo& archivo, Mecanismo mecanismo) {
    if (mecanismo == CONTIGUA) {
        cout << "bloques [" << archivo.bloquesDatos.front() << " - " << archivo.bloquesDatos.back() << "]";
        return;
    }
    if (mecanismo == INDEXADA) {
        cout << "indices {";
        for (size_t i = 0; i < archivo.bloquesIndice.size() && i < 5; i++) {
            if (i > 0) cout << ",";
            cout << archivo.bloquesIndice[i];
        }
        if (archivo.bloquesIndice.size() > 5) cout << ",...";
        cout << "} ";
    }
    cout << "datos {";
    for (size_t i = 0; i < archivo.bloquesDatos.size() && i < 10; i++) {
        if (i > 0) cout << ",";
        cout << archivo.bloquesDatos[i];
    }
    if (archivo.bloquesDatos.size() > 10) cout << ",...";
    cout << "}";
}

int crearArchivo(Disco& disco, const Parametros& p, vector<Archivo>& archivos, int segundo) {
    Archivo archivo;
    archivo.id = archivos.size();
    archivo.activo = true;
    archivo.tamanoKB = numeroAleatorio(p.minimoArchivoKB, p.maximoArchivoKB);
    archivo.tamanoBytes = archivo.tamanoKB * 1024;

    int resultado = asignarArchivo(disco, p.mecanismo, archivo);

    if (resultado == 1) {
        cout << "[" << segundo << "s] No hay espacio para el archivo " << archivo.id
             << " (" << archivo.tamanoKB << " KB), bloques libres: " << disco.bloquesLibres << endl;
        return resultado;
    }
    if (resultado == 2) {
        cout << "[" << segundo << "s] La fragmentacion externa impide asignar el archivo " << archivo.id
             << " (" << archivo.tamanoKB << " KB)" << endl;
        return resultado;
    }

    archivos.push_back(archivo);
    cout << "[" << segundo << "s] CREAR archivo " << archivo.id << " (" << archivo.tamanoKB << " KB): "
         << archivo.bloquesDatos.size() << " bloques de datos";
    if (!archivo.bloquesIndice.empty()) cout << " + " << archivo.bloquesIndice.size() << " de indice";
    cout << " -> ";
    mostrarBloquesArchivo(archivo, p.mecanismo);
    cout << endl;
    return 0;
}

int elegirArchivoActivo(const vector<Archivo>& archivos) {
    vector<int> activos;
    for (size_t i = 0; i < archivos.size(); i++) {
        if (archivos[i].activo) activos.push_back(i);
    }
    if (activos.empty()) return -1;
    return activos[rand() % activos.size()];
}

void eliminarArchivoAleatorio(Disco& disco, vector<Archivo>& archivos, Estadisticas& estadisticas, int segundo) {
    int posicion = elegirArchivoActivo(archivos);
    if (posicion == -1) return;

    Archivo& archivo = archivos[posicion];
    int liberados = archivo.bloquesDatos.size() + archivo.bloquesIndice.size();

    for (size_t i = 0; i < archivo.bloquesDatos.size(); i++) {
        disco.bloques[archivo.bloquesDatos[i]] = -1;
        disco.siguiente[archivo.bloquesDatos[i]] = -1;
    }
    for (size_t i = 0; i < archivo.bloquesIndice.size(); i++) {
        disco.bloques[archivo.bloquesIndice[i]] = -1;
    }

    disco.bloquesLibres += liberados;
    archivo.activo = false;
    archivo.bloquesDatos.clear();
    archivo.bloquesIndice.clear();
    estadisticas.eliminados++;

    cout << "[" << segundo << "s] ELIMINAR archivo " << archivo.id << " (" << archivo.tamanoKB
         << " KB), libera " << liberados << " bloques" << endl;
}

void accederArchivoAleatorio(const Disco& disco, Mecanismo mecanismo, vector<Archivo>& archivos,
                             Estadisticas& estadisticas, int segundo) {
    int posicionArchivo = elegirArchivoActivo(archivos);
    if (posicionArchivo == -1) return;

    Archivo& archivo = archivos[posicionArchivo];
    long posicionLogica = numeroAleatorio(0, archivo.tamanoBytes - 1);

    long bytesUtiles = disco.bytesPorBloque;
    if (mecanismo == ENLAZADA) bytesUtiles -= TAMANO_PUNTERO;
    int bloqueLogico = static_cast<int>(posicionLogica / bytesUtiles);

    int bloqueFisico = archivo.bloquesDatos[bloqueLogico];
    int accesos = 0;

    if (mecanismo == CONTIGUA) {
        accesos = 1;
    } else if (mecanismo == ENLAZADA) {
        int actual = archivo.bloquesDatos[0];
        accesos = 1;
        for (int i = 0; i < bloqueLogico; i++) {
            actual = disco.siguiente[actual];
            accesos++;
        }
        bloqueFisico = actual;
    } else {
        int punterosPorBloque = static_cast<int>(disco.bytesPorBloque / TAMANO_PUNTERO);
        int indiceUsado = bloqueLogico / (punterosPorBloque - 1);
        int ultimoIndice = archivo.bloquesIndice.size() - 1;
        if (indiceUsado > ultimoIndice) indiceUsado = ultimoIndice;
        accesos = indiceUsado + 1 + 1;
    }

    estadisticas.sumaAccesos += accesos;
    estadisticas.busquedas++;

    cout << "[" << segundo << "s] ACCESO archivo " << archivo.id << ", posicion " << posicionLogica
         << " B (bloque logico " << bloqueLogico << ") -> bloque fisico " << bloqueFisico
         << ", accesos necesarios: " << accesos << endl;
}

double calcularFragmentacion(const Disco& disco, int& huecos, int& huecoMayor) {
    huecos = 0;
    huecoMayor = 0;
    int seguidos = 0;
    for (int i = 0; i < disco.totalBloques; i++) {
        if (disco.bloques[i] == -1) {
            if (seguidos == 0) huecos++;
            seguidos++;
            if (seguidos > huecoMayor) huecoMayor = seguidos;
        } else {
            seguidos = 0;
        }
    }
    if (disco.bloquesLibres == 0) return 0.0;
    return (1.0 - static_cast<double>(huecoMayor) / disco.bloquesLibres) * 100.0;
}

void mostrarFragmentacion(const Disco& disco) {
    int huecos, huecoMayor;
    double fragmentacion = calcularFragmentacion(disco, huecos, huecoMayor);
    cout << "    Fragmentacion externa: " << fragmentacion << "% (libres: " << disco.bloquesLibres
         << ", huecos: " << huecos << ", hueco mayor: " << huecoMayor << ")" << endl;
}

void mostrarEstadisticas(const Parametros& p, const Disco& disco, const vector<Archivo>& archivos,
                         const Estadisticas& estadisticas, int segundo) {
    int huecos, huecoMayor;
    double fragmentacion = calcularFragmentacion(disco, huecos, huecoMayor);
    int bloquesUsados = disco.totalBloques - disco.bloquesLibres;
    int activos = 0;
    int bloquesIndice = 0;
    for (size_t i = 0; i < archivos.size(); i++) {
        if (archivos[i].activo) {
            activos++;
            bloquesIndice += archivos[i].bloquesIndice.size();
        }
    }

    cout << endl;
    cout << "========== ESTADISTICAS FINALES ==========" << endl;
    cout << "Mecanismo de asignacion: " << nombreMecanismo(p.mecanismo) << endl;
    cout << "Tiempo simulado: " << segundo << " segundos" << endl;
    cout << "Bloques totales: " << disco.totalBloques << endl;
    cout << "Bloques usados: " << bloquesUsados << " ("
         << 100.0 * bloquesUsados / disco.totalBloques << "% del disco)" << endl;
    cout << "Bloques libres: " << disco.bloquesLibres << endl;
    if (p.mecanismo == INDEXADA) cout << "Bloques de indice en uso: " << bloquesIndice << endl;
    cout << "Archivos creados: " << estadisticas.creados << endl;
    cout << "Archivos eliminados: " << estadisticas.eliminados << endl;
    cout << "Archivos activos: " << activos << endl;
    cout << "Fragmentacion externa: " << fragmentacion << "% (huecos: " << huecos
         << ", hueco mayor: " << huecoMayor << " bloques)" << endl;
    if (estadisticas.busquedas > 0) {
        cout << "Promedio de accesos por busqueda: "
             << static_cast<double>(estadisticas.sumaAccesos) / estadisticas.busquedas
             << " (en " << estadisticas.busquedas << " busquedas)" << endl;
    } else {
        cout << "Promedio de accesos por busqueda: sin busquedas realizadas" << endl;
    }
    cout << "==========================================" << endl;
}

int main() {
    srand(time(NULL));
    Parametros parametros = pedirParametros();
    Disco disco = crearDisco(parametros);
    mostrarResumen(parametros, disco);

    vector<Archivo> archivos;
    Estadisticas estadisticas = {0, 0, 0, 0};
    bool rapido = getenv("SIM_RAPIDO") != NULL;
    int segundo = 0;
    bool seguir = true;

    while (seguir) {
        if (!rapido) this_thread::sleep_for(chrono::seconds(1));
        segundo++;

        if (segundo % 2 == 0) {
            if (crearArchivo(disco, parametros, archivos, segundo) == 0) estadisticas.creados++;
            else seguir = false;
        }

        if (seguir && segundo >= 30 && segundo % 5 == 0) {
            eliminarArchivoAleatorio(disco, archivos, estadisticas, segundo);
            accederArchivoAleatorio(disco, parametros.mecanismo, archivos, estadisticas, segundo);
            mostrarFragmentacion(disco);
        }
    }

    mostrarMapa(disco);
    return 0;
}