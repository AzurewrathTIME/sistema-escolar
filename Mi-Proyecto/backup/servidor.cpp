#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>

using namespace std;

#define INVALID_SOCKET -1
#define CLOSE_SOCKET close

struct Alumno { string nombre; int edad; string matricula; };
struct DatosAlumno { string nombre; int edad; string matricula; bool valido; };
struct Usuario { string nombre; string username; string password; string rol; };
struct Sesion { string usuario; string rol; time_t creada; };

struct InfoArchivo {
    int id;
    string nombreOriginal;
    string nombreDisco;
    string mime;
    long tamano;
    string fecha;
    string usuario;
};

vector<Alumno> alumnos;
vector<Usuario> usuarios;
map<string, Sesion> sesiones;
map<pair<string, string>, set<string>> permisos;

const string ARCHIVO_ALUMNOS = "usuarios.txt";
const string ARCHIVO_USUARIOS = "cuentas.txt";
const string CARPETA_UPLOADS = "data/uploads/";
const string RUTA_INDICE = "data/uploads/index.txt";
const int PUERTO = 8080;

int crearSocketServidor(int puerto);
string leerPeticionCompleta(int cliente);
void enviarRespuesta(int cliente, const string& respuesta);
string extraerMetodo(const string& peticion);
string extraerRuta(const string& peticion);
string extraerCuerpo(const string& peticion);
string extraerCookie(const string& peticion, const string& nombre);
string normalizarRuta(string ruta);
string obtenerMIME(const string& ruta);
string construirRespuesta(int codigo, const string& mime, const string& cuerpo, const string& setCookie = "");
string manejarAPI(const string& peticion, const string& ruta, const string& metodo, const string& cuerpo, int cliente);
string servirArchivo(const string& ruta, int cliente);
bool cargarDatos();
bool guardarUsuarios();
string leerArchivo(const string& ruta);
string escaparJSON(const string& s);
string extraerValorJSON(const string& json, const string& clave);
DatosAlumno parsearAlumno(const string& cuerpo);
int buscarPorMatricula(const string& matricula);
string sanitizarNombre(const string& nombre);
string extraerBoundary(const string& peticion);
bool parsearMultipart(const string& cuerpo, const string& boundary, string& nombreArchivo, string& mime, string& contenido);
vector<InfoArchivo> listarArchivos();
bool buscarArchivo(int id, InfoArchivo& out);

void cargarPermisos() {
    auto add = [](const string& ruta, const string& metodo, initializer_list<string> roles) {
        permisos[{ruta, metodo}] = set<string>(roles);
    };
    add("/api/perfil", "GET", {"admin", "maestro", "alumno"});
    add("/api/alumnos", "GET", {"admin", "maestro"});
    add("/api/alumnos", "POST", {"admin"});
    add("/api/alumnos", "PUT", {"admin"});
    add("/api/alumnos", "DELETE", {"admin"});
    add("/api/calificaciones", "GET", {"admin", "maestro"});
    add("/api/calificaciones", "POST", {"admin", "maestro"});
    add("/api/eliminarUsuario", "DELETE", {"admin"});
    add("/api/usuarios", "GET", {"admin"});
    add("/api/usuarios", "POST", {"admin"});
    add("/api/usuarios", "PUT", {"admin"});
    add("/api/usuarios/rol", "PUT", {"admin"});
    
    add("/api/archivos", "GET", {"admin", "maestro", "alumno"});
    add("/api/subir", "POST", {"admin", "maestro", "alumno"});
}

bool autorizado(const string& ruta, const string& metodo, const string& rol) {
    auto it = permisos.find({ruta, metodo});
    if (it == permisos.end()) return false;
    return it->second.count(rol) > 0;
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    cargarPermisos();
    cargarDatos();

    int servidor = crearSocketServidor(PUERTO);
    if (servidor == INVALID_SOCKET) return 1;

    cout << "Servidor escuchando en http://localhost:" << PUERTO << "\n";

    while (true) {
        sockaddr_in clienteDir;
        socklen_t tam = sizeof(clienteDir);
        int cliente = accept(servidor, (sockaddr*)&clienteDir, &tam);
        if (cliente == INVALID_SOCKET) continue;

        string peticion = leerPeticionCompleta(cliente);
        if (peticion.empty()) { CLOSE_SOCKET(cliente); continue; }

        string metodo = extraerMetodo(peticion);
        string ruta   = normalizarRuta(extraerRuta(peticion));
        string cuerpo = extraerCuerpo(peticion);

        cout << "[REQ] " << metodo << " " << ruta << "\n";

        string respuesta;
        if (ruta.rfind("/api/", 0) == 0) {
            respuesta = manejarAPI(peticion, ruta, metodo, cuerpo, cliente);
        } else if (ruta.rfind("/archivo/", 0) == 0) {
            respuesta = servirArchivo(ruta, cliente);
        } else {
            respuesta = servirArchivo(ruta, cliente);
        }

        if (!respuesta.empty()) enviarRespuesta(cliente, respuesta);
        CLOSE_SOCKET(cliente);
    }

    close(servidor);
    return 0;
}

string manejarAPI(const string& peticion, const string& ruta, const string& metodo, const string& cuerpo, int cliente) {
    if (metodo == "OPTIONS") return construirRespuesta(204, "text/plain", "");

    if (ruta == "/api/login" && metodo == "POST") {
        string user = extraerValorJSON(cuerpo, "usuario");
        string pass = extraerValorJSON(cuerpo, "contrasena");
        bool encontrado = false; string rol = "";
        for (const auto& u : usuarios) {
            if (u.username == user && u.password == pass) { encontrado = true; rol = u.rol; break; }
        }
        if (!encontrado) return construirRespuesta(401, "application/json; charset=utf-8", "{\"error\":\"Credenciales inválidas\"}");
        string sessionId = to_string(time(nullptr)) + to_string(rand() % 10000);
        sesiones[sessionId] = {user, rol, time(nullptr)};
        string setCookie = "sessionId=" + sessionId + "; Path=/; HttpOnly";
        string json = "{\"ok\":true,\"rol\":\"" + rol + "\",\"usuario\":\"" + user + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json, setCookie);
    }

    if (ruta == "/api/logout" && metodo == "POST") {
        string sessionId = extraerCookie(peticion, "sessionId");
        sesiones.erase(sessionId);
        return construirRespuesta(200, "application/json; charset=utf-8", "{\"ok\":true}", "sessionId=; Path=/; Max-Age=0");
    }

    string sessionId = extraerCookie(peticion, "sessionId");
    if (sessionId.empty() || sesiones.find(sessionId) == sesiones.end()) {
        return construirRespuesta(401, "application/json; charset=utf-8", "{\"error\":\"No autenticado\"}");
    }
    Sesion sesion = sesiones[sessionId];

    string rutaBase = ruta;
    if (ruta.rfind("/api/alumnos/", 0) == 0) rutaBase = "/api/alumnos";
    if (ruta == "/api/usuarios/rol") rutaBase = "/api/usuarios/rol";

    if (!autorizado(rutaBase, metodo, sesion.rol)) {
        cout << "[403] " << sesion.usuario << " (" << sesion.rol << ") intentó acceder a " << metodo << " " << ruta << "\n";
        return construirRespuesta(403, "application/json; charset=utf-8", "{\"error\":\"Acceso denegado\"}");
    }

    if (ruta == "/api/perfil" && metodo == "GET") {
        string json = "{\"usuario\":\"" + escaparJSON(sesion.usuario) + "\",\"rol\":\"" + escaparJSON(sesion.rol) + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    
    if (ruta == "/api/usuarios" && metodo == "GET") {
        string json = "[";
        for (size_t i = 0; i < usuarios.size(); i++) {
            const auto& u = usuarios[i];
            if (i > 0) json += ",";
            json += "{\"nombre\":\"" + escaparJSON(u.nombre) + "\",\"usuario\":\"" + escaparJSON(u.username) + "\",\"rol\":\"" + escaparJSON(u.rol) + "\"}";
        }
        json += "]";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/usuarios" && metodo == "POST") {
        string nombre = extraerValorJSON(cuerpo, "nombre");
        string user = extraerValorJSON(cuerpo, "usuario");
        string pass = extraerValorJSON(cuerpo, "contrasena");
        string rol = extraerValorJSON(cuerpo, "rol");
        if (nombre.empty() || user.empty() || pass.empty() || rol.empty()) return construirRespuesta(400, "application/json", "{\"error\":\"Faltan datos\"}");
        for (const auto& u : usuarios) if (u.username == user) return construirRespuesta(409, "application/json", "{\"error\":\"Usuario ya existe\"}");
        usuarios.push_back({nombre, user, pass, rol});
        guardarUsuarios();
        return construirRespuesta(201, "application/json", "{\"ok\":true}");
    }
    
    if (ruta == "/api/usuarios" && metodo == "PUT") {
        string nombre = extraerValorJSON(cuerpo, "nombre");
        string user = extraerValorJSON(cuerpo, "usuario");
        string pass = extraerValorJSON(cuerpo, "contrasena");
        string rol = extraerValorJSON(cuerpo, "rol");
        for (auto& u : usuarios) {
            if (u.username == user) {
                u.nombre = nombre; if (!pass.empty()) u.password = pass; u.rol = rol;
                guardarUsuarios();
                return construirRespuesta(200, "application/json", "{\"ok\":true}");
            }
        }
        return construirRespuesta(404, "application/json", "{\"error\":\"No encontrado\"}");
    }
    
    if (ruta == "/api/eliminarUsuario" && metodo == "DELETE") {
        string user = extraerValorJSON(cuerpo, "usuario");
        for (auto it = usuarios.begin(); it != usuarios.end(); ++it) {
            if (it->username == user) { usuarios.erase(it); guardarUsuarios(); return construirRespuesta(200, "application/json", "{\"ok\":true}"); }
        }
        return construirRespuesta(404, "application/json", "{\"error\":\"No encontrado\"}");
    }

    if (ruta == "/api/archivos" && metodo == "GET") {
        auto lista = listarArchivos();
        string json = "[";
        for (size_t i = 0; i < lista.size(); i++) {
            if (i > 0) json += ",";
            json += "{\"id\":" + to_string(lista[i].id) + ",\"nombre\":\"" + escaparJSON(lista[i].nombreOriginal) + "\",\"tamano\":" + to_string(lista[i].tamano) + ",\"fecha\":\"" + escaparJSON(lista[i].fecha) + "\"}";
        }
        json += "]";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/subir" && metodo == "POST") {
        string boundary = extraerBoundary(peticion);
        if (boundary.empty()) return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"Se esperaba multipart/form-data\"}");
        
        string nombre, mime, contenido;
        if (!parsearMultipart(cuerpo, boundary, nombre, mime, contenido)) {
            return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"No se encontró archivo\"}");
        }
        
        if (contenido.size() > 10 * 1024 * 1024) {
            return construirRespuesta(413, "application/json; charset=utf-8", "{\"error\":\"Archivo demasiado grande (máx 10 MB)\"}");
        }

        string nombreSanit = sanitizarNombre(nombre);
        string nombreDisco = to_string(time(nullptr)) + "_" + nombreSanit;
        string rutaFinal = CARPETA_UPLOADS + nombreDisco;

        ofstream out(rutaFinal, ios::binary);
        if (!out.is_open()) return construirRespuesta(500, "application/json", "{\"error\":\"Error al escribir archivo\"}");
        out.write(contenido.data(), contenido.size());
        out.close();

        int maxId = 0;
        ifstream checkIdx(RUTA_INDICE);
        string l;
        while (getline(checkIdx, l)) {
            int id = 0;
            try { id = stoi(l.substr(0, l.find('|'))); } catch (...) {}
            if (id > maxId) maxId = id;
        }
        checkIdx.close();
        int nextId = maxId + 1;

        time_t ahora = time(nullptr);
        char fecha[32];
        strftime(fecha, sizeof(fecha), "%Y-%m-%d", localtime(&ahora));

        ofstream idx(RUTA_INDICE, ios::app);
        idx << nextId << "|" << nombre << "|" << nombreDisco << "|" << mime << "|" << contenido.size() << "|" << fecha << "|" << sesion.usuario << "\n";
        idx.close();

        string json = "{\"id\":" + to_string(nextId) + ",\"nombre\":\"" + escaparJSON(nombre) + "\",\"tamano\":" + to_string(contenido.size()) + "}";
        return construirRespuesta(201, "application/json; charset=utf-8", json);
    }

    return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"Ruta no encontrada\"}");
}

string servirArchivo(const string& ruta, int cliente) {
    if (ruta.rfind("/archivo/", 0) == 0) {
        int id = 0;
        try { id = stoi(ruta.substr(9)); } catch (...) { return construirRespuesta(400, "text/plain", "ID inválido"); }
        InfoArchivo info;
        if (!buscarArchivo(id, info)) return construirRespuesta(404, "text/plain", "No encontrado");

        ifstream in(CARPETA_UPLOADS + info.nombreDisco, ios::binary);
        if (!in.is_open()) return construirRespuesta(404, "text/plain", "Archivo físico no encontrado");

        ostringstream ss; ss << in.rdbuf();
        string contenido = ss.str();

        string cabeceras = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: " + info.mime + "\r\n"
                           "Content-Length: " + to_string(contenido.size()) + "\r\n"
                           "Content-Disposition: attachment; filename=\"" + info.nombreOriginal + "\"\r\n"
                           "Connection: close\r\n\r\n";
        
        send(cliente, cabeceras.c_str(), cabeceras.size(), 0);
        send(cliente, contenido.data(), contenido.size(), 0);
        return "";
    }

    if (ruta.find("..") != string::npos) return construirRespuesta(400, "text/plain", "Ruta no permitida");
    string archivo = ruta.substr(1);
    string contenido = leerArchivo(archivo);
    if (contenido.empty()) contenido = leerArchivo("Public/" + archivo);
    if (contenido.empty()) return construirRespuesta(404, "text/html", "<h1>404 - No encontrado</h1>");
    return construirRespuesta(200, obtenerMIME(archivo), contenido);
}

int crearSocketServidor(int puerto) {
    int servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor == INVALID_SOCKET) return INVALID_SOCKET;
    int opt = 1; setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    sockaddr_in dir; memset(&dir, 0, sizeof(dir));
    dir.sin_family = AF_INET; dir.sin_addr.s_addr = INADDR_ANY; dir.sin_port = htons(puerto);
    if (bind(servidor, (sockaddr*)&dir, sizeof(dir)) != 0) return INVALID_SOCKET;
    if (listen(servidor, 10) != 0) return INVALID_SOCKET;
    return servidor;
}

string leerPeticionCompleta(int cliente) {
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

void enviarRespuesta(int cliente, const string& respuesta) {
    send(cliente, respuesta.c_str(), respuesta.length(), 0);
}

string extraerMetodo(const string& peticion) {
    size_t fin = peticion.find("\r\n"); string primera = peticion.substr(0, fin);
    size_t p = primera.find(' '); return (p != string::npos) ? primera.substr(0, p) : "";
}

string extraerRuta(const string& peticion) {
    size_t fin = peticion.find("\r\n"); string primera = peticion.substr(0, fin);
    size_t p1 = primera.find(' '); if (p1 == string::npos) return "/";
    size_t p2 = primera.find(' ', p1 + 1); if (p2 == string::npos) return "/";
    return primera.substr(p1 + 1, p2 - p1 - 1);
}

string extraerCuerpo(const string& peticion) {
    size_t pos = peticion.find("\r\n\r\n"); return (pos != string::npos) ? peticion.substr(pos + 4) : "";
}

string extraerCookie(const string& peticion, const string& nombre) {
    size_t pos = peticion.find("Cookie:"); if (pos == string::npos) return "";
    size_t fin = peticion.find("\r\n", pos); string linea = peticion.substr(pos + 7, fin - pos - 7);
    size_t p = linea.find(nombre + "="); if (p == string::npos) return "";
    size_t ini = p + nombre.length() + 1;
    size_t finVal = linea.find(';', ini); if (finVal == string::npos) finVal = linea.length();
    return linea.substr(ini, finVal - ini);
}

string normalizarRuta(string ruta) {
    size_t q = ruta.find('?'); if (q != string::npos) ruta = ruta.substr(0, q);
    size_t h = ruta.find('#'); if (h != string::npos) ruta = ruta.substr(0, h);
    if (ruta == "/" || ruta.empty()) ruta = "/index.html";
    return ruta;
}

string obtenerMIME(const string& ruta) {
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".html") return "text/html; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".css")  return "text/css; charset=utf-8";
    if (ruta.size() >= 3 && ruta.substr(ruta.size() - 3) == ".js")   return "application/javascript; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".png")  return "image/png";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".gif")  return "image/gif";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".jpg")  return "image/jpeg";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".pdf")  return "application/pdf";
    return "text/plain; charset=utf-8";
}

string construirRespuesta(int codigo, const string& mime, const string& cuerpo, const string& setCookie) {
    string estado = "200 OK";
    if (codigo == 201) estado = "201 Created";
    else if (codigo == 400) estado = "400 Bad Request";
    else if (codigo == 401) estado = "401 Unauthorized";
    else if (codigo == 403) estado = "403 Forbidden";
    else if (codigo == 404) estado = "404 Not Found";
    else if (codigo == 409) estado = "409 Conflict";
    else if (codigo == 413) estado = "413 Payload Too Large";
    else if (codigo == 500) estado = "500 Internal Server Error";

    string resp = "HTTP/1.1 " + estado + "\r\n";
    resp += "Content-Type: " + mime + "\r\n";
    resp += "Content-Length: " + to_string(cuerpo.size()) + "\r\n";
    if (!setCookie.empty()) resp += "Set-Cookie: " + setCookie + "\r\n";
    resp += "Connection: close\r\n\r\n";
    resp += cuerpo;
    return resp;
}

bool cargarDatos() {
    usuarios.clear();
    ifstream f2(ARCHIVO_USUARIOS);
    string linea; bool vacio = true;
    if (f2.is_open()) {
        while (getline(f2, linea)) {
            if (linea.empty()) continue;
            vacio = false; stringstream ss(linea);
            string n, u, p, r;
            if (getline(ss, n, '|') && getline(ss, u, '|') && getline(ss, p, '|') && getline(ss, r)) usuarios.push_back({n, u, p, r});
        }
        f2.close();
    }
    if (vacio) {
        usuarios.clear();
        usuarios.push_back({"Administrador", "admin", "123", "admin"});
        usuarios.push_back({"Profesor", "maestro", "123", "maestro"});
        usuarios.push_back({"Estudiante", "alumno", "123", "alumno"});
        guardarUsuarios();
    }
    return true;
}

bool guardarUsuarios() {
    ofstream f(ARCHIVO_USUARIOS);
    if (!f.is_open()) return false;
    for (const auto& u : usuarios) f << u.nombre << "|" << u.username << "|" << u.password << "|" << u.rol << "\n";
    f.close();
    return true;
}

string leerArchivo(const string& ruta) {
    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) return "";
    ostringstream ss;
    ss << archivo.rdbuf();
    return ss.str();
}

string escaparJSON(const string& s) {
    string r;
    for (char c : s) {
        if (c == '"') r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else r += c;
    }
    return r;
}

string extraerValorJSON(const string& json, const string& clave) {
    string patron = "\"" + clave + "\"";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "";
    size_t dosPuntos = json.find(':', pos + patron.length());
    if (dosPuntos == string::npos) return "";
    size_t i = dosPuntos + 1;
    while (i < json.length() && (json[i] == ' ' || json[i] == '\t')) i++;
    if (i < json.length() && json[i] == '"') {
        i++;
        string valor;
        while (i < json.length() && json[i] != '"') valor += json[i++];
        return valor;
    } else {
        string valor;
        while (i < json.length() && json[i] != ',' && json[i] != '}') valor += json[i++];
        return valor;
    }
}

DatosAlumno parsearAlumno(const string& cuerpo) {
    DatosAlumno d;
    d.valido = false;
    d.nombre = extraerValorJSON(cuerpo, "nombre");
    d.matricula = extraerValorJSON(cuerpo, "matricula");
    string edadStr = extraerValorJSON(cuerpo, "edad");
    if (d.nombre.empty() || d.matricula.empty() || edadStr.empty()) return d;
    for (char c : edadStr) if (!isdigit(c)) return d;
    d.edad = atoi(edadStr.c_str());
    if (d.edad <= 0) return d;
    d.valido = true;
    return d;
}

int buscarPorMatricula(const string& matricula) {
    for (size_t i = 0; i < alumnos.size(); i++) {
        if (alumnos[i].matricula == matricula) return (int)i;
    }
    return -1;
}

string sanitizarNombre(const string& nombre) {
    string r;
    for (char c : nombre) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|' || c == ' ') r += '_';
        else r += c;
    }
    if (r.empty()) r = "archivo";
    if (r.size() > 100) r = r.substr(0, 100);
    return r;
}

string extraerBoundary(const string& peticion) {
    size_t pos = peticion.find("boundary=");
    if (pos == string::npos) return "";
    size_t ini = pos + 9;
    size_t fin = peticion.find("\r\n", ini);
    if (fin == string::npos) fin = peticion.size();
    string boundary = peticion.substr(ini, fin - ini);
    if (!boundary.empty() && boundary.front() == '"') boundary = boundary.substr(1, boundary.size() - 2);
    return boundary;
}

bool parsearMultipart(const string& cuerpo, const string& boundary, string& nombreArchivo, string& mime, string& contenido) {
    string delim = "--" + boundary;
    size_t pos = 0;
    while ((pos = cuerpo.find(delim, pos)) != string::npos) {
        pos += delim.size();
        if (pos + 2 <= cuerpo.size() && cuerpo.substr(pos, 2) == "--") break;
        if (cuerpo.substr(pos, 2) == "\r\n") pos += 2;

        size_t finCab = cuerpo.find("\r\n\r\n", pos);
        if (finCab == string::npos) return false;

        string cabecera = cuerpo.substr(pos, finCab - pos);
        size_t iniCont = finCab + 4;
        size_t finCont = cuerpo.find("\r\n" + delim, iniCont);
        if (finCont == string::npos) return false;

        if (cabecera.find("filename=") != string::npos) {
            size_t p = cabecera.find("filename=");
            size_t ini = p + 9;
            if (cabecera[ini] == '"') ini++;
            size_t fin = cabecera.find('"', ini);
            nombreArchivo = cabecera.substr(ini, fin - ini);

            size_t pc = cabecera.find("Content-Type:");
            if (pc != string::npos) {
                size_t finMime = cabecera.find("\r\n", pc);
                mime = cabecera.substr(pc + 14, finMime - pc - 14);
                size_t i = mime.find_first_not_of(" \t");
                if (i != string::npos) mime = mime.substr(i);
            } else {
                mime = "application/octet-stream";
            }

            contenido = cuerpo.substr(iniCont, finCont - iniCont);
            return true;
        }
        pos = finCont + 2;
    }
    return false;
}

vector<InfoArchivo> listarArchivos() {
    vector<InfoArchivo> lista;
    ifstream in(RUTA_INDICE);
    if (!in.is_open()) return lista;

    string linea;
    while (getline(in, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        InfoArchivo a;
        string id, tam;
        getline(ss, id, '|'); getline(ss, a.nombreOriginal, '|');
        getline(ss, a.nombreDisco, '|'); getline(ss, a.mime, '|');
        getline(ss, tam, '|'); getline(ss, a.fecha, '|');
        getline(ss, a.usuario, '|');
        try { a.id = stoi(id); a.tamano = stol(tam); } catch (...) { continue; }
        lista.push_back(a);
    }
    return lista;
}

bool buscarArchivo(int id, InfoArchivo& out) {
    for (const auto& a : listarArchivos()) {
        if (a.id == id) { out = a; return true; }
    }
    return false;
}