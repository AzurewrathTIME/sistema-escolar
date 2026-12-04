#pragma once
#include "HTTP.h"
#include "Router.h"
#include "BaseDatosTXT.h"
#include <map>
#include <vector>
#include <ctime>

struct Sesion {
    string usuario;
    string rol;
    time_t creada;
};

class Servidor {
private:
    int puerto;
    int socketServidor;
    BaseDatosTXT db;
    Router router;
    vector<Usuario> usuarios;
    map<string, Sesion> sesiones;

    int crearSocket();
    string leerPeticionCompleta(int cliente);
    void enviarRespuesta(int cliente, const string& resp);
    string manejarAPI(const PeticionHTTP& p);
    string servirArchivo(const string& ruta, int cliente);
    string extraerValorJSON(const string& json, const string& clave);
    bool parsearMultipart(const string& cuerpo, const string& boundary, string& nombre, string& mime, string& contenido);
    string sanitizarNombre(const string& nombre);

public:
    Servidor(int puerto, string rutaBD);
    ~Servidor();
    void ejecutar();
};
