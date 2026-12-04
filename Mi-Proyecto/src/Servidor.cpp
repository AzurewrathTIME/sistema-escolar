#include "../include/Servidor.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <csignal>

using namespace std;

Servidor::Servidor(int p, string rutaBD) : puerto(p), db(rutaBD) {
    db.cargar(usuarios);
    if (usuarios.empty()) {
        usuarios.push_back(Usuario("Administrador", "admin", "123", "admin"));
        db.guardar(usuarios);
    }
}

Servidor::~Servidor() {
    close(socketServidor);
}

int Servidor::crearSocket() {
    socketServidor = socket(AF_INET, SOCK_STREAM, 0);
    if (socketServidor == -1) return -1;
    int opt = 1;
    setsockopt(socketServidor, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    sockaddr_in dir; memset(&dir, 0, sizeof(dir));
    dir.sin_family = AF_INET;
    dir.sin_addr.s_addr = INADDR_ANY;
    dir.sin_port = htons(puerto);
    if (bind(socketServidor, (sockaddr*)&dir, sizeof(dir)) != 0) return -1;
    if (listen(socketServidor, 10) != 0) return -1;
    return socketServidor;
}

void Servidor::ejecutar() {
    signal(SIGPIPE, SIG_IGN);
    if (crearSocket() == -1) {
        cerr << "Error al crear el socket\n";
        return;
    }
    cout << "Servidor escuchando en http://localhost:" << puerto << "\n";

    while (true) {
        sockaddr_in clienteDir; socklen_t tam = sizeof(clienteDir);
        int cliente = accept(socketServidor, (sockaddr*)&clienteDir, &tam);
        if (cliente == -1) continue;

        string peticionCruda = leerPeticionCompleta(cliente);
        if (peticionCruda.empty()) { close(cliente); continue; }

        PeticionHTTP req = PeticionHTTP::parsear(peticionCruda);
        
        string ruta = req.ruta;
        size_t q = ruta.find('?'); if (q != string::npos) ruta = ruta.substr(0, q);
        if (ruta == "/") ruta = "/index.html";

        if (ruta.rfind("/api/", 0) == 0) {
            string respuesta = manejarAPI(req);
            enviarRespuesta(cliente, respuesta);
        } else {
            servirArchivo(ruta, cliente);
        }
        close(cliente);
    }
}

string Servidor::leerPeticionCompleta(int cliente) {
    string peticion; char buffer[8192];
    while (peticion.find("\r\n\r\n") == string::npos) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) return peticion;
        peticion.append(buffer, n);
    }
    size_t posFin = peticion.find("\r\n\r\n");
    string cabeceras = peticion.substr(0, posFin);
    int contentLength = 0;
    size_t p = cabeceras.find("Content-Length:");
    if (p != string::npos) {
        size_t fin = cabeceras.find("\r\n", p);
        if (fin == string::npos) fin = cabeceras.size();
        string valor = cabeceras.substr(p + 15, fin - (p + 15));
        try { contentLength = stoi(valor); } catch (...) {}
    }
    size_t bodyInicio = posFin + 4;
    while (peticion.size() - bodyInicio < (size_t)contentLength) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        peticion.append(buffer, n);
    }
    return peticion;
}

void Servidor::enviarRespuesta(int cliente, const string& resp) {
    send(cliente, resp.c_str(), resp.length(), 0);
}

string Servidor::manejarAPI(const PeticionHTTP& req) {
    RespuestaHTTP res;
    res.mime = "application/json; charset=utf-8";

    if (req.metodo == "OPTIONS") {
        res.codigo = 204;
        return res.serializar();
    }

    if (req.ruta == "/api/login" && req.metodo == "POST") {
        string user = extraerValorJSON(req.cuerpo, "usuario");
        string pass = extraerValorJSON(req.cuerpo, "contrasena");
        string rol = "";
        for (const auto& u : usuarios) {
            if (u.getUsername() == user && u.getPassword() == pass) { rol = u.getRol(); break; }
        }
        if (rol.empty()) {
            res.codigo = 401;
            res.cuerpo = "{\"error\":\"Credenciales inválidas\"}";
            return res.serializar();
        }
        string sessionId = to_string(time(nullptr)) + to_string(rand() % 10000);
        sesiones[sessionId] = {user, rol, time(nullptr)};
        res.setCookie = "sessionId=" + sessionId + "; Path=/; HttpOnly";
        res.cuerpo = "{\"ok\":true,\"rol\":\"" + rol + "\"}";
        return res.serializar();
    }

    if (req.ruta == "/api/logout" && req.metodo == "POST") {
        sesiones.erase(req.obtenerCookie("sessionId"));
        res.setCookie = "sessionId=; Path=/; Max-Age=0";
        res.cuerpo = "{\"ok\":true}";
        return res.serializar();
    }

    string sessionId = req.obtenerCookie("sessionId");
    if (sessionId.empty() || sesiones.find(sessionId) == sesiones.end()) {
        res.codigo = 401;
        res.cuerpo = "{\"error\":\"No autenticado\"}";
        return res.serializar();
    }

    Sesion sesion = sesiones[sessionId];

    string rutaBase = req.ruta;
    if (rutaBase.rfind("/api/alumnos/", 0) == 0) rutaBase = "/api/alumnos";

    if (!router.autorizado(rutaBase, req.metodo, sesion.rol)) {
        res.codigo = 403;
        res.cuerpo = "{\"error\":\"Acceso denegado\"}";
        return res.serializar();
    }

    if (req.ruta == "/api/perfil" && req.metodo == "GET") {
        res.cuerpo = "{\"usuario\":\"" + sesion.usuario + "\",\"rol\":\"" + sesion.rol + "\"}";
    }
    else if (req.ruta == "/api/usuarios" && req.metodo == "GET") {
        string json = "[";
        for (size_t i = 0; i < usuarios.size(); i++) {
            const auto& u = usuarios[i];
            if (i > 0) json += ",";
            json += "{\"nombre\":\"" + u.getNombre() + "\",\"usuario\":\"" + u.getUsername() + "\",\"rol\":\"" + u.getRol() + "\"}";
        }
        json += "]";
        res.cuerpo = json;
    }
    else if (req.ruta == "/api/usuarios" && req.metodo == "POST") {
        string n = extraerValorJSON(req.cuerpo, "nombre");
        string u = extraerValorJSON(req.cuerpo, "usuario");
        string p = extraerValorJSON(req.cuerpo, "contrasena");
        string r = extraerValorJSON(req.cuerpo, "rol");
        usuarios.push_back(Usuario(n, u, p, r));
        db.guardar(usuarios);
        res.codigo = 201;
        res.cuerpo = "{\"ok\":true}";
    }
    else if (req.ruta == "/api/archivos" && req.metodo == "GET") {
        res.cuerpo = "[]"; // Implementación simplificada
    }
    else {
        res.codigo = 404;
        res.cuerpo = "{\"error\":\"Ruta no encontrada\"}";
    }

    return res.serializar();
}

string Servidor::servirArchivo(const string& ruta, int cliente) {
    if (ruta.find("..") != string::npos) return "";
    string archivo = "public" + ruta;
    ifstream f(archivo, ios::binary);
    
    RespuestaHTTP res;
    if (f.is_open()) {
        ostringstream ss; ss << f.rdbuf();
        res.cuerpo = ss.str();
        res.mime = obtenerMIME(ruta);
    } else {
        res.codigo = 404;
        res.mime = "text/html";
        res.cuerpo = "<h1>404 - No encontrado</h1>";
    }
    
    string strResp = res.serializar();
    send(cliente, strResp.c_str(), strResp.size(), 0);
    return "";
}

string Servidor::extraerValorJSON(const string& json, const string& clave) {
    string patron = "\"" + clave + "\"";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "";
    size_t dosPuntos = json.find(':', pos);
    if (dosPuntos == string::npos) return "";
    size_t i = dosPuntos + 1;
    while (i < json.length() && (json[i] == ' ' || json[i] == '\t')) i++;
    if (i < json.length() && json[i] == '"') {
        i++;
        string valor;
        while (i < json.length() && json[i] != '"') valor += json[i++];
        return valor;
    }
    return "";
}
