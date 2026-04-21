#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <fstream>
#include <iomanip>
#include <algorithm>

using namespace std;

typedef string Simbolo;
typedef vector<Simbolo> Produccion;
typedef vector<Produccion> Reglas;

class GramaticaTINY {
public:
    Simbolo inicial;
    set<Simbolo> terminales;
    set<Simbolo> noTerminales;
    map<Simbolo, Reglas> producciones;
    map<Simbolo, set<Simbolo>> tablaFirst;
    const string EPSILON = "epsilon";

    GramaticaTINY() {
        // 1. Definir los Terminales (lo que aparece en la imagen)
        terminales = {
            "if", "then", "else", "end", "repeat", "until", "read", "write",
            ":=", "=", "<", ">", "+", "-", "*", "/", "(", ")", ";", "id", "num"
        };

        // 2. Definir Símbolo Inicial
        inicial = "PROGRAMA";

        // 3. Definir las Reglas (Producciones) basadas en el código del factorial
        // PROGRAMA -> LISTA_SENTENCIAS
        producciones["PROGRAMA"] = { {"LISTA_SENTENCIAS"} };

        // LISTA_SENTENCIAS -> SENTENCIA ; LISTA_SENTENCIAS | SENTENCIA
        producciones["LISTA_SENTENCIAS"] = { {"SENTENCIA", ";", "LISTA_SENTENCIAS"}, {"SENTENCIA"} };

        // SENTENCIA -> IF_STMT | REPEAT_STMT | ASIG_STMT | READ_STMT | WRITE_STMT
        producciones["SENTENCIA"] = { {"IF_STMT"}, {"REPEAT_STMT"}, {"ASIG_STMT"}, {"READ_STMT"}, {"WRITE_STMT"} };

        // IF_STMT -> if EXP then LISTA_SENTENCIAS end
        producciones["IF_STMT"] = { {"if", "EXP", "then", "LISTA_SENTENCIAS", "end"} };

        // REPEAT_STMT -> repeat LISTA_SENTENCIAS until EXP
        producciones["REPEAT_STMT"] = { {"repeat", "LISTA_SENTENCIAS", "until", "EXP"} };

        // ASIG_STMT -> id := EXP
        producciones["ASIG_STMT"] = { {"id", ":=", "EXP"} };

        // READ_STMT -> read id
        producciones["READ_STMT"] = { {"read", "id"} };

        // WRITE_STMT -> write EXP
        producciones["WRITE_STMT"] = { {"write", "EXP"} };

        // EXP -> VALOR OP VALOR | VALOR
        producciones["EXP"] = { {"VALOR", "OP", "VALOR"}, {"VALOR"} };
        producciones["OP"] = { {"+"}, {"-"}, {"*"}, {"/"}, {"<"}, {">"}, {"="} };
        producciones["VALOR"] = { {"id"}, {"num"}, {"(", "EXP", ")"} };

        // Llenar el set de No Terminales automáticamente desde el mapa
        for(auto const& [nt, _] : producciones) noTerminales.insert(nt);
    }

    // Funciones de prueba
    bool esTerminal(Simbolo s) { return terminales.count(s); }
    bool esNoTerminal(Simbolo s) { return noTerminales.count(s); }
    bool esEpsilon(Simbolo s) { return s == EPSILON; }

    // Mostrar la estructura de la gramática
    void imprimirReporteGramatica() {
        cout << "========================================" << endl;
        cout << "           GRAMATICA TINY        " << endl;
        cout << "========================================" << endl;
        cout << "Simbolo Inicial: " << inicial << endl << endl;

        cout << "--- SIMBOLOS NO TERMINALES ---" << endl;
        for (const auto& nt : noTerminales) cout << "[" << nt << "] ";
        cout << "\n\n--- SIMBOLOS TERMINALES ---" << endl;
        for (const auto& t : terminales) cout << "[" << t << "] ";
        cout << "\n\n--- PRODUCCIONES ---" << endl;
        for (auto const& [nt, reglas] : producciones) {
            cout << left << setw(15) << nt << " ::= ";
            for (size_t i = 0; i < reglas.size(); ++i) {
                for (const auto& s : reglas[i]) cout << s << " ";
                if (i < reglas.size() - 1) cout << "| ";
            }
            cout << endl;
        }
        cout << "========================================\n" << endl;
    }

    // Analizar el archivo .txt
    void analizarArchivo(string nombreArchivo) {
    ifstream archivo(nombreArchivo);
    string palabra;

    if (!archivo.is_open()) {
        cout << "ERROR: No se pudo abrir el archivo" << endl;
        return;
    }

    cout << left << setw(15) << "PALABRA" << "CATEGORIA" << endl;
    cout << "------------------------------------------------" << endl;

    while (archivo >> palabra) {
        cout << left << setw(15) << palabra;

        // 1. Clasificar Palabras Reservadas (if, then, repeat...)
        set<string> reservadas = {"if", "then", "else", "end", "repeat", "until", "read", "write"};
        set<string> simbolos = {":=", "=", "<", ">", "+", "-", "*", "/", "(", ")", ";"};

        if (reservadas.count(palabra)) {
            cout << "Palabra Reservada" << endl;
        } 
        // 2. Clasificar Símbolos y Operadores
        else if (simbolos.count(palabra)) {
            cout << "Simbolo / Operador" << endl;
        }
        // 3. Clasificar Números
        else if (isdigit(palabra[0])) {
            cout << "Numerico" << endl;
        }
        // 4. Clasificar Identificadores (Nombres de variables)
        else {
            cout << "Identificador (Variable: " << palabra << ")" << endl;
        }
    }
    archivo.close();
    }

    // --- ALGORITMO DEL PROFESOR (PUNTO FIJO) ---
    void calcularFirst() {
        // 1. Inicializacion
        for (const Simbolo& t : terminales) tablaFirst[t].insert(t);
        for (const Simbolo& nt : noTerminales) tablaFirst[nt] = {};

        // 2. Bucle principal (While FIRST sets are still changing)
        bool cambioDetectado = true;
        while (cambioDetectado) {
            cambioDetectado = false;

            for (auto const& [A, reglasA] : producciones) {
                for (const Produccion& beta : reglasA) {
                    
                    set<Simbolo> rhs; 
                    size_t k = beta.size();
                    
                    // Inicializar rhs con FIRST(beta[0]) - {epsilon}
                    set<Simbolo> first_beta0 = tablaFirst[beta[0]];
                    for(auto const& s : first_beta0) if(s != EPSILON) rhs.insert(s);

                    // Bucle para manejar la cadena beta1, beta2... betak
                    size_t i = 0;
                    while (i < k - 1 && tablaFirst[beta[i]].count(EPSILON)) {
                        set<Simbolo> nextFirst = tablaFirst[beta[i+1]];
                        for(auto const& s : nextFirst) if(s != EPSILON) rhs.insert(s);
                        i++;
                    }

                    // Si todos los símbolos en la producción tienen epsilon
                    if (i == k - 1 && tablaFirst[beta[i]].count(EPSILON)) {
                        rhs.insert(EPSILON);
                    }

                    // Verificar si hubo cambios en FIRST(A)
                    size_t tamanoOriginal = tablaFirst[A].size();
                    tablaFirst[A].insert(rhs.begin(), rhs.end());
                    
                    if (tablaFirst[A].size() > tamanoOriginal) cambioDetectado = true;
                }
            }
        }
    }

    void imprimirReporteFirst() {
        cout << "\n========================================" << endl;
        cout << "           CONJUNTO FIRST       " << endl;
        cout << "========================================" << endl;
        cout << left << setw(20) << "NO TERMINAL" << "FIRST(X)" << endl;
        cout << "----------------------------------------" << endl;
        for (const auto& nt : noTerminales) {
            cout << left << setw(20) << nt << "{ ";
            for (const auto& s : tablaFirst[nt]) cout << s << " ";
            cout << "}" << endl;
        }
        cout << "========================================\n" << endl;
    }

};

int main() {

    GramaticaTINY tiny;
    
    tiny.imprimirReporteGramatica();
    tiny.analizarArchivo("test.txt");
    tiny.calcularFirst();
    tiny.imprimirReporteFirst();

    return 0;
}