#pragma once
#include <vector>
#include <string>
#include "Usuario.h"
using namespace std;

class BaseDatosTXT {
private:
    string rutaArchivo;
public:
    BaseDatosTXT(const string& ruta);
    bool cargar(vector<Usuario>& usuarios);
    bool guardar(const vector<Usuario>& usuarios);
};