#include "../include/BaseDatosTXT.h"
#include <fstream>
#include <sstream>
#include <iostream>

BaseDatosTXT::BaseDatosTXT(const string& ruta) : rutaArchivo(ruta) {}

bool BaseDatosTXT::cargar(vector<Usuario>& usuarios) {
    usuarios.clear();
    ifstream f(rutaArchivo);
    if (!f.is_open()) return false;
    
    string linea;
    while (getline(f, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        string n, u, p, r;
        if (getline(ss, n, '|') && getline(ss, u, '|') && getline(ss, p, '|') && getline(ss, r)) {
            usuarios.push_back(Usuario(n, u, p, r));
        }
    }
    return true;
}

bool BaseDatosTXT::guardar(const vector<Usuario>& usuarios) {
    ofstream f(rutaArchivo);
    if (!f.is_open()) return false;
    for (const auto& u : usuarios) {
        f << u.getNombre() << "|" << u.getUsername() << "|" << u.getPassword() << "|" << u.getRol() << "\n";
    }
    return true;
}