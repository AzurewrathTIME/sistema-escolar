#include "../include/Servidor.h"

int main() {
    Servidor servidor(8080, "data/cuentas.txt");
    servidor.ejecutar();
    return 0;
}
