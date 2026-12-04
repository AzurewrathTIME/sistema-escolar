#include "../include/Usuario.h"

Usuario::Usuario(string n, string u, string p, string r) 
    : nombre(n), username(u), password(p), rol(r) {}

bool Usuario::esValido() const {
    return !nombre.empty() && !username.empty() && !password.empty() && !rol.empty();
}
