#pragma once
#include <string>
using namespace std;

struct PeticionHTTP {
    string metodo;
    string ruta;
    string cabeceras;
    string cuerpo;
    static PeticionHTTP parsear(const string& crudo);
    string obtenerCookie(const string& nombre) const;
};

struct RespuestaHTTP {
    int codigo = 200;
    string mime;
    string cuerpo;
    string setCookie;
    string serializar() const;
};

string obtenerMIME(const string& ruta);
