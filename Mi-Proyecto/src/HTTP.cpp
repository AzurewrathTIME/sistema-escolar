
#include "../include/HTTP.h"
#include <sstream>
#include <map>

PeticionHTTP PeticionHTTP::parsear(const string& crudo) {
    PeticionHTTP p;
    size_t finLinea = crudo.find("\r\n");
    string primera = crudo.substr(0, finLinea);
    size_t p1 = primera.find(' ');
    size_t p2 = primera.find(' ', p1 + 1);
    p.metodo = primera.substr(0, p1);
    p.ruta = primera.substr(p1 + 1, p2 - p1 - 1);
    size_t posCab = crudo.find("\r\n\r\n");
    if (posCab != string::npos) {
        p.cabeceras = crudo.substr(finLinea + 2, posCab - finLinea - 2);
        p.cuerpo = crudo.substr(posCab + 4);
    }
    return p;
}

string PeticionHTTP::obtenerCookie(const string& nombre) const {
    size_t pos = cabeceras.find("Cookie:");
    if (pos == string::npos) return "";
    size_t fin = cabeceras.find("\r\n", pos);
    string linea = cabeceras.substr(pos + 7, fin - pos - 7);
    size_t p = linea.find(nombre + "=");
    if (p == string::npos) return "";
    size_t ini = p + nombre.length() + 1;
    size_t finVal = linea.find(';', ini);
    if (finVal == string::npos) finVal = linea.length();
    return linea.substr(ini, finVal - ini);
}

string RespuestaHTTP::serializar() const {
    string estado = "200 OK";
    if (codigo == 201) estado = "201 Created";
    else if (codigo == 400) estado = "400 Bad Request";
    else if (codigo == 401) estado = "401 Unauthorized";
    else if (codigo == 403) estado = "403 Forbidden";
    else if (codigo == 404) estado = "404 Not Found";
    else if (codigo == 409) estado = "409 Conflict";
    else if (codigo == 413) estado = "413 Payload Too Large";
    else if (codigo == 500) estado = "500 Internal Server Error";

    string r = "HTTP/1.1 " + estado + "\r\n";
    r += "Content-Type: " + mime + "\r\n";
    r += "Content-Length: " + to_string(cuerpo.size()) + "\r\n";
    if (!setCookie.empty()) r += "Set-Cookie: " + setCookie + "\r\n";
    r += "Connection: close\r\n\r\n";
    r += cuerpo;
    return r;
}

string obtenerMIME(const string& ruta) {
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".html") return "text/html; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".css")  return "text/css; charset=utf-8";
    if (ruta.size() >= 3 && ruta.substr(ruta.size() - 3) == ".js")   return "application/javascript; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".png")  return "image/png";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".gif")  return "image/gif";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".jpg")  return "image/jpeg";
    return "application/octet-stream";
}