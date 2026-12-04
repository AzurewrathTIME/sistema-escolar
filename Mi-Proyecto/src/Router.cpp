#include "../include/Router.h"

Router::Router() {
    auto add = [this](const string& r, const string& m, initializer_list<string> roles) {
        permisos[{r, m}] = set<string>(roles);
    };
    add("/api/perfil", "GET", {"admin", "maestro", "alumno"});
    add("/api/usuarios", "GET", {"admin"});
    add("/api/usuarios", "POST", {"admin"});
    add("/api/usuarios", "PUT", {"admin"});
    add("/api/eliminarUsuario", "DELETE", {"admin"});
    add("/api/archivos", "GET", {"admin", "maestro", "alumno"});
    add("/api/subir", "POST", {"admin", "maestro", "alumno"});
}

bool Router::autorizado(const string& ruta, const string& metodo, const string& rol) const {
    auto it = permisos.find({ruta, metodo});
    if (it == permisos.end()) return false;
    return it->second.count(rol) > 0;
}
