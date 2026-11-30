#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <cstdlib>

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

int main() {
    Parametros parametros = pedirParametros();
    Disco disco = crearDisco(parametros);
    mostrarResumen(parametros, disco);
    mostrarMapa(disco);
    return 0;
}