/*
Zarate Lozano Luis Axel
5BM1
*/

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <cstdlib>
#include <thread>
#include <chrono>

using namespace std;
int visCinta = 10; //Visibilidad de la cinta "infinita" a la izq y der
int tiempo = 1000; //Tiempo en ms

class Estado{ //Representacion de cada estado
    public:
        int nom;
        map<int, vector<vector<int>>> transiciones;
        bool esFinal = false;

        vector<vector<int>> resTransicion(int lecFCinta){
            try {
                return transiciones.at(lecFCinta);
            } catch (std::out_of_range& e) {
                return {};
            }
        }

        bool crearTransicion(int lecFCinta, int estadoDest, int putICinta, int dirDesp){
            if(transiciones[lecFCinta].size() == 0)
                transiciones[lecFCinta] = {{estadoDest, putICinta, dirDesp}};
            else{
                vector<vector<int>> temp = transiciones[lecFCinta];
                temp.push_back({estadoDest, putICinta, dirDesp});
                transiciones[lecFCinta] = temp;
            }

            return transiciones.at(lecFCinta).size()>0;
        }
};

class MUT{ //Representacion de una maquina universal de Turing
    public:
        int tamCinta; //La cinta en la practica no puede ser infinita
        vector<int> cinta;
        vector<Estado> estados;
        bool tieneEstAceptacion = false;
        Estado estAct;
        Estado inicial;
        int currInd;
        int tamCadena = 0;
        int indIniCad = 0;

        MUT(int tC){
            if(tC == 0) return;
            tamCinta = tC;
            for(int i = 0; i < tamCinta; i++){
                cinta.push_back(66);
            }
            currInd = (int)(tamCinta/2) - 1;
        }

        void setEstadoActual(Estado &e){
            estAct = e;
        }

        void setCadenaEnCinta(vector<int> cadena){
            indIniCad = (int)(tamCinta/2) - 1;
            tamCadena = cadena.size();
            for(int i = indIniCad, j = 0; j < tamCadena; i++, j++)
                cinta[i] = cadena[j];
        }

        void reiniciarCinta(){
            for(int i = 0; i < tamCinta; i++){
                cinta[i] = 66;
            }
            currInd = (int)(tamCinta/2) - 1;
            indIniCad = 0;
            tamCadena = 0;
        }
};

bool leerAutomata(MUT &mut, string); //Carga el automata que describe la maquina
bool crearEstados(vector<Estado> &, int &); //Declara los estados del automata
void impEstados(vector<Estado> &); //Imprimir Estados
void imprimirTransiciones(const Estado &e); //Imprimir las transiciones
void setCadena(string entrada, MUT &mt); //Asigna la cadena a la cinta
void imprimirCinta(MUT &mt); //Imprime el contenido de la cinta
void cabezal(MUT &mt, bool &solAlcanzada, vector<vector<int>> &rec, vector<vector<int>> &fR); //Simula el cabezal de la maquina.
void runMaquina(MUT &mt); //Ejecuta la maquina
vector<int> addCabezal(MUT &mt); //Auxiliar para la funcion cabezal y runMaquina

int main() {
    int seg = 1, tamCin = 100;
    string cadena, arch;
    MUT mt(tamCin);

    cout << "Indique el archivo que contiene al automata: \n";
    getline(cin, arch);

    cout << "Indique la duracion de cada transicion en ms: \n";
    cin >> tiempo;

    if(!leerAutomata(mt, arch)){
        cout << "Error en la ejecucion (!).";
        return -404;
    }

    impEstados(mt.estados);

    while(seg){
        cout << "Ingrese la cadena: \n";
        cin >> cadena;
        setCadena(cadena, mt);
        runMaquina(mt);
        cout << "Desea probar otro lenguaje (?): 1. Si 0. No \n";
        cin >> seg;
        mt.reiniciarCinta();
    }

    cout << "Adios!";

    return 0;
}

bool leerAutomata(MUT &mt, string arch){
    string finales;
    int total;
    int inicial;

    ifstream autoTXT(arch);

    if(!autoTXT.is_open()){
        cout << "Error(!): Hubo un error al leer el archivo." << endl;
        return false;
    }

    autoTXT >> total;
    autoTXT >> inicial;

    if(!crearEstados(mt.estados, total)){
        cout << "Error(!): No se pudo alocar memoria para los estados." << endl;
        return false;
    }

    getline(autoTXT >> ws, finales);

    stringstream temp1(finales); //String stream de los estados finales
    string temp2; //String temp para cada estado final
    int temp3; //Num del estado final
    vector<int> tempTrans; //Temporal transiciones

    bool tieneFinales = true;
    for(char c: finales){
        cout << (int)c << endl;
        if(c == '_'){
            tieneFinales = false;
            break;
        }
    }

    if(tieneFinales){ //Si _, no hay estados de aceptacion
        while(getline(temp1, temp2, ',')){
            temp3 = stoi(temp2);

            mt.estados[temp3].esFinal = true;
        }
        mt.tieneEstAceptacion = true;
    }

    string fila; //Fila de la tabla de transición
    int iter = 0; //Iterador entre estados
    while(getline(autoTXT, fila)) {
        if(fila.empty()) continue;
        if(fila == "."){
            ++iter;
            continue;
        }

        if(iter >= (int)mt.estados.size()) break;

        istringstream lineSS(fila);
        string tupla;

        while(getline(lineSS, tupla, '\t')) {
            if(tupla.empty()) {continue; }

            //separar la tupla por comas y trim
            vector<string> parts;
            istringstream tupSS(tupla);
            string part;
            while(getline(tupSS, part, ',')) {
                size_t a = part.find_first_not_of(" \t\r\n");
                size_t b = part.find_last_not_of(" \t\r\n");
                if (a == string::npos) parts.push_back("");
                else parts.push_back(part.substr(a, b - a + 1));
            }

            //lectura de la cinta, estado destino, a poner en la cinta, dirección del mov del cabezal
            int lecFCinta = 0;
            int estadoDest = -1;
            int putICinta = 0;
            int dirDesp = 0; // 1 = D, -1 = I

            if(parts.size() > 0 && !parts[0].empty()){
                if(parts[0][0] == '1' || parts[0][0] == '0')
                    lecFCinta = stoi(parts[0]);
                else
                    lecFCinta = (int) parts[0][0];
            }
            if(parts.size() > 1 && !parts[1].empty()) estadoDest = stoi(parts[1]);
            if(parts.size() > 2 && !parts[2].empty()){
                if(parts[2][0] == '1' || parts[2][0] == '0')
                    putICinta = stoi(parts[2]);
                else
                    putICinta = (int) parts[2][0];
            }


            if(parts.size() > 3 && !parts[3].empty()) {
                char c = parts[3][0];
                if (c == 'D' || c == 'd') dirDesp =  1;
                else if (c == 'I' || c == 'i') dirDesp = -1;
            }

            if(estadoDest >= 0) {
                mt.estados[iter].crearTransicion(lecFCinta, estadoDest, putICinta, dirDesp);
            }
        }

        ++iter;
    }

    mt.inicial = mt.estados[inicial];
    mt.setEstadoActual(mt.inicial);

    cout << "Automata cargado(!) \n";
    return true;
}

bool crearEstados(vector<Estado> &estados, int &total){
    vector<Estado> ests(total);

    for(int i = 0; i < ests.size(); i++){
        ests[i].nom = i;
    }

    estados = ests;

    return estados.size() > 0;
}

void impEstados(vector<Estado> &estados){
    for(Estado e: estados){
        cout << "->Estado Q" << e.nom << ": " << endl;
        imprimirTransiciones(e);
    }
}

void imprimirTransiciones(const Estado &e){
    cout << "-->Transiciones del estado Q" << e.nom << ":\n";
    if(e.transiciones.empty()) {
        cout << "  (ninguna)\n";
        return;
    }

    for(auto &par : e.transiciones) { //Recorre todas las transiciones
        int lect = par.first;
        auto &vecs = par.second;

        if(lect == 1 || lect == 0)
            cout << "  Lect = " << lect << " -> [";
        else
            cout << "  Lect = " << (char)lect << " -> [";

        bool first = true;
        for(const auto &tr : vecs) {
            if (!first) cout << ", ";
            first = false;

            int estadoDest = (tr.size() > 0) ? tr[0] : -1;
            int putICinta   = (tr.size() > 1) ? tr[1] : 0;
            int dirDesp     = (tr.size() > 2) ? tr[2] : 0;
            char dirChar = (dirDesp == 1 ? 'D' : (dirDesp == -1 ? 'I' : 'S'));

            cout << "(Q" << estadoDest << ",";
            if(putICinta == 0 || putICinta == 1)
                cout << putICinta << "," << dirChar << ")";
            else{
                cout << (char)putICinta << "," << dirChar << ")";
            }
        }

        cout << "]\n";
    }
}

void setCadena(string entrada, MUT &mt){
    vector<int> cadena = {};
    for(char c: entrada){ //Transforma la cadena de entrada en un formato que acepte la maquina
        if (c == '\n') continue;

        if (c == '1')
            cadena.push_back(1);
        else if (c == '0')
            cadena.push_back(0);
        else
            cadena.push_back((int)c); //Internamente, todo se trabaja en ints
    }

    mt.setCadenaEnCinta(cadena);
}

void imprimirCinta(MUT &mt){
    int elem = -1;
    cout << "[...,";
    int lim = (mt.indIniCad + mt.tamCadena + visCinta); //Limite del espacio de impresion
    for(int i = mt.indIniCad - visCinta; i < lim; i++){
        elem = mt.cinta[i];
        if(elem == 0 || elem == 1)
            cout << elem;
        else
            cout << (char)elem;
        if(i + 1 != lim)
            cout << ",";
    }
    cout << ",...]" << endl;
}

vector<int> addCabezal(MUT &mt){
    vector<int> v = {};
    v = mt.cinta; //Cinta
    v.push_back(mt.currInd); //Se le añade el indice para facilitar la impresion en la animacion
    v.push_back(mt.estAct.nom); //Se añade el num del estado para motrarlo
    return v;
}

void runMaquina(MUT &mt){
    bool solAlcanzada = false;
    mt.estAct = mt.inicial;
    vector<vector<int>> recorrido = {};
    vector<vector<int>> fullRec = {};

    recorrido.push_back(addCabezal(mt));
    fullRec.push_back(addCabezal(mt));

    cabezal(mt, solAlcanzada, recorrido, fullRec);

    int posC = -1;

    if(mt.tieneEstAceptacion && !solAlcanzada)
        recorrido = fullRec;

    for(vector<int> &v: recorrido){
        system("cls");
        cout << "Q" << v.back() << endl;
        v.pop_back();
        posC = v.back();
        v.pop_back();
        posC = posC - mt.indIniCad; //Posicion del cabezal relativa
        for(int i = 0; i <= posC + 5 + visCinta*2 - 1 + posC * 1; i++){ //Posicion + [..., + visibilidad*2 (considerando comas) - 1 coma + posC * 1 (comas)
            cout << " ";
        }
        cout << (char) 190 << endl; //Simbolo del cabezal
        mt.cinta = v;
        imprimirCinta(mt);
        std::this_thread::sleep_for(std::chrono::milliseconds(tiempo)); //Tiempo de espera para mostrar la siguiente fase de la cinta
    }

    if(mt.tieneEstAceptacion)
        cout << (solAlcanzada ? "Cadena aceptada\n" : "Cadena rechazada\n") << endl;
    else
        cout << "Cadena procesada" << endl;
}

void cabezal(MUT &mt, bool &solAlcanzada, vector<vector<int>> &rec, vector<vector<int>> &fR){ //Recursion insana
    if(solAlcanzada) return;

    if(mt.currInd < 0 || mt.currInd >= mt.tamCinta) return; //Por si llegara a salirse de los limites de la cinta

    int lec = mt.cinta[mt.currInd]; //Lo que se lee de la cinta
    vector<vector<int>> transiciones = mt.estAct.resTransicion(lec); //Se obtienen las transiciones posibles

    if(transiciones.empty()){
        if(mt.tieneEstAceptacion){
            if(mt.estAct.esFinal){
                solAlcanzada = true; //Si tiene estado de aceptacion y es final, la cadena ha sido aceptada
            }
        }else{
            solAlcanzada = true; //Si no tiene estados de aceptacion pero ya se llego a un punto donde no hay transiciones para la entrada
        }
        return;
    }

    for(vector<int> &t : transiciones){ //Explorar todas las transiciones
        int sigEst = t[0];
        int putICinta = t[1];
        int dirDesp = t[2];

        //Guardar lo que había antes de la recursion
        Estado antEst = mt.estAct;
        int antValCinta = mt.cinta[mt.currInd];
        int antInd = mt.currInd;

        if(sigEst >= 0 && sigEst < (int)mt.estados.size()){ //Por si llegara a pasar
            mt.estAct = mt.estados[sigEst];
        } else {
            continue;
        }
        mt.cinta[antInd] = putICinta;
        mt.currInd = antInd + dirDesp;

        rec.push_back(addCabezal(mt)); //Guardar las modificaciones a la cinta
        fR.push_back(addCabezal(mt)); //Guarda todas las modificaciones a la cinta

        cabezal(mt, solAlcanzada, rec, fR); //Llamada recursiva

        if(solAlcanzada) break;

        rec.pop_back(); //Por si el camino no lleva a lo esperado
        mt.currInd = antInd;
        mt.cinta[antInd] = antValCinta;
        mt.estAct = antEst;
    }
}
