#include <fstream>
#include <vector>
#include <iostream>
#include <string>
using namespace std;

const int MEMORIA_TOTAL = 2000;
const int UNIDAD_ASIGNACION = 100;

struct Proceso{
	string nombre;
	int instante_llegada;
	int memoria_requerida;
	int tiempo_ejecucion;
};

struct Particion{
	int direccion_inicio;
	string estado;
	int tamano;
	int tiempo_restante;
};

int redondearUnidad(int memoria){
	return ((memoria + UNIDAD_ASIGNACION - 1) / UNIDAD_ASIGNACION) * UNIDAD_ASIGNACION;
}

bool leerProcesos(string nombre_fichero, vector<Proceso> &procesos){
	ifstream fichero(nombre_fichero);
	bool lectura_correcta = false;
	Proceso nuevo;
	if(fichero.is_open()){
		lectura_correcta = true;
		fichero >> nuevo.nombre;
		while(!fichero.eof()){
			fichero >> nuevo.instante_llegada
			>> nuevo.memoria_requerida
			>> nuevo.tiempo_ejecucion;
			nuevo.memoria_requerida = redondearUnidad(nuevo.memoria_requerida);
			procesos.push_back(nuevo);
			fichero >> nuevo.nombre;
		}
	}
	return lectura_correcta;
}

void imprimirProcesos(const vector<Proceso> &procesos){
	cout << "Procesos leidos del fichero (memoria ya redondeada a la unidad de asignacion)" << endl;
	for(Proceso p : procesos){
		cout << p.nombre << " " << p.instante_llegada << " " << p.memoria_requerida << " " << p.tiempo_ejecucion << endl;
	}
	cout << endl;
}

void escribirMemoria(ostream &salida, int instante, const vector<Particion> &particiones){
	salida << instante;
	for(Particion particion : particiones){
		salida << " [" << particion.direccion_inicio << " ";
		if(particion.estado == ""){
			salida << "hueco";
		}
		else{
			salida << particion.estado;
		}
		salida << " " << particion.tamano << "]";
	}
	salida << endl;
}

void dibujarMemoria(int instante, const vector<Particion> &particiones){
	cout << instante << "\t";
	for(Particion particion : particiones){
		int ancho = (particion.tamano / UNIDAD_ASIGNACION) * 4;
		char relleno = (particion.estado == "") ? '.' : '#';
		string celda(ancho, relleno);
		for(int j = 0; j < (int)particion.estado.size() && j < ancho - 1; j++){
			celda[j] = particion.estado[j];
		}
		cout << "|" << celda;
	}
	cout << "|" << endl;
}

int buscarPeorHueco(const vector<Particion> &particiones, const Proceso &proceso){
	int posicion = -1;
	for(int i = 0; i < (int)particiones.size(); i++){
		if(particiones[i].estado == "" && proceso.memoria_requerida <= particiones[i].tamano){
			if(posicion == -1 || particiones[i].tamano > particiones[posicion].tamano){
				posicion = i;
			}
		}
	}
	return posicion;
}

int buscarMejorHueco(const vector<Particion> &particiones, const Proceso &proceso){
	int posicion = -1;
	for(int i = 0; i < (int)particiones.size(); i++){
		if(particiones[i].estado == "" && proceso.memoria_requerida <= particiones[i].tamano){
			if(posicion == -1 || particiones[i].tamano < particiones[posicion].tamano){
				posicion = i;
			}
		}
	}
	return posicion;
}

void liberarProcesosTerminados(vector<Particion> &particiones){
	int i;

	i = 0;
	while(i < (int)particiones.size()){
		if(particiones[i].tiempo_restante != 0){
			particiones[i].tiempo_restante--;
			if(particiones[i].tiempo_restante == 0){
				particiones[i].estado = "";
			}
		}
		if(particiones[i].estado == ""){
			if(i > 0 && particiones[i-1].estado == ""){
				particiones[i-1].tamano += particiones[i].tamano;
				particiones.erase(particiones.begin() + i);
			}
			else{
				i++;
			}
		}
		else{
			i++;
		}
	}
}

bool memoriaVacia(const vector<Particion> &particiones){
	return particiones.size() == 1 && particiones[0].estado == "";
}

void descartarProcesosImposibles(vector<Proceso> &procesos){
	int i = 0;
	while(i < (int)procesos.size()){
		if(procesos[i].memoria_requerida > MEMORIA_TOTAL){
			cout << "El proceso " << procesos[i].nombre << " necesita mas memoria que la total y se descarta" << endl;
			procesos.erase(procesos.begin() + i);
		}
		else{
			i++;
		}
	}
}

int pedirAlgoritmo(){
	int opcion = 0;
	while(opcion != 1 && opcion != 2){
		cout << "Algoritmo de asignacion de particiones:" << endl;
		cout << "1. Peor hueco" << endl;
		cout << "2. Mejor hueco" << endl;
		cout << "Opcion: ";
		if(!(cin >> opcion)){
			cin.clear();
			cin.ignore(1000, '\n');
			opcion = 0;
		}
	}
	return opcion;
}

void gestorMemoria(vector<Proceso> procesos, int algoritmo){
	vector<Particion> particiones;
	int instante, i, posicion;
	Particion nueva;
	ofstream salida("particiones.txt");

	if(!salida.is_open()){
		cout << "Error al crear el fichero particiones.txt" << endl;
		return;
	}

	descartarProcesosImposibles(procesos);

	particiones.push_back({0, "", MEMORIA_TOTAL, 0});
	escribirMemoria(salida, 0, particiones);
	dibujarMemoria(0, particiones);
	instante = 1;
	while(!procesos.empty() || !memoriaVacia(particiones)){
		i = 0;
		while(i < (int)procesos.size()){
			if(procesos[i].instante_llegada <= instante){
				if(algoritmo == 1){
					posicion = buscarPeorHueco(particiones, procesos[i]);
				}
				else{
					posicion = buscarMejorHueco(particiones, procesos[i]);
				}
				if(posicion == -1){
					i++;
				}
				else{
					if(particiones[posicion].tamano == procesos[i].memoria_requerida){
						particiones[posicion].estado = procesos[i].nombre;
						particiones[posicion].tiempo_restante = procesos[i].tiempo_ejecucion;
					}
					else{
						nueva.tamano = procesos[i].memoria_requerida;
						nueva.estado = procesos[i].nombre;
						nueva.tiempo_restante = procesos[i].tiempo_ejecucion;
						nueva.direccion_inicio = particiones[posicion].direccion_inicio;
						particiones[posicion].direccion_inicio += nueva.tamano;
						particiones[posicion].tamano  -= nueva.tamano;
						particiones.insert(particiones.begin() + posicion, nueva);
					}
					procesos.erase(procesos.begin() + i);
				}
			}
			else{
				i++;
			}
		}
		escribirMemoria(salida, instante, particiones);
		dibujarMemoria(instante, particiones);
		liberarProcesosTerminados(particiones);
		instante++;
	}
	escribirMemoria(salida, instante, particiones);
	dibujarMemoria(instante, particiones);
	salida.close();
	cout << endl << "Resultado guardado en particiones.txt" << endl;
}

int main(int argc, char *argv[]){
	vector<Proceso> procesos;
	bool lectura_correcta;
	int algoritmo;
	if(argc == 2){
		lectura_correcta = leerProcesos(argv[1], procesos);
		if(lectura_correcta){
			imprimirProcesos(procesos);
			algoritmo = pedirAlgoritmo();
			cout << endl;
			gestorMemoria(procesos, algoritmo);
		}
		else{
			cout << "Error al leer el fichero " << argv[1] << endl;
		}
	}
	else{
		cout << "Uso: gestormemoria <fichero_procesos>" << endl;
	}
	return 0;
}
