#pragma once
#include <string>
using namespace std;

class Usuario {
protected:
    string nombre;
    string username;
    string password;
    string rol;
public:
    Usuario(string n, string u, string p, string r);
    virtual ~Usuario() {}
    string getNombre() const { return nombre; }
    string getUsername() const { return username; }
    string getPassword() const { return password; }
    string getRol() const { return rol; }
    void setNombre(string n) { nombre = n; }
    void setPassword(string p) { password = p; }
    void setRol(string r) { rol = r; }
    bool esValido() const;
};
