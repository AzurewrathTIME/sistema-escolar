#pragma once
#include <map>
#include <set>
#include <string>
using namespace std;

class Router {
private:
    map<pair<string, string>, set<string>> permisos;
public:
    Router();
    bool autorizado(const string& ruta, const string& metodo, const string& rol) const;
};
