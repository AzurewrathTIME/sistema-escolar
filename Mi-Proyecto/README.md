markdown

# 🎓 Sistema Escolar Integral

Sistema de gestión escolar completo con backend en **C++** (utilizando sockets puros y sin frameworks externos) y frontend en **HTML, CSS y JavaScript**. Implementa autenticación, autorización por roles (RBAC), un panel administrativo y gestión de archivos.

---

## 📋 Tabla de Contenidos

- [Descripción](#-descripción)
- [Objetivo](#-objetivo)
- [Características](#-características)
- [Capturas de Pantalla](#-capturas-de-pantalla)
- [Tecnologías Usadas](#️-tecnologías-usadas)
- [Requisitos](#-requisitos)
- [Instalación y Compilación](#-instalación-y-compilación)
- [Ejecución](#️-ejecución)
- [Estructura del Proyecto](#-estructura-del-proyecto)
- [Uso y Ejemplos](#-uso-y-ejemplos)
- [API Endpoints](#-api-endpoints)
- [Formato de Datos](#️-formato-de-datos)
- [Arquitectura y Refactorización](#-arquitectura-y-refactorización)
- [Autor](#-autor)

---

## 📖 Descripción

Aplicación web educativa que expone una API REST sobre HTTP y sirve una interfaz para administrar usuarios y archivos escolares. El servidor está construido desde cero en C++ usando Sockets POSIX para la comunicación en red y maneja la persistencia mediante archivos de texto plano.

## 🎯 Objetivo

Este proyecto tiene como objetivo demostrar el dominio de los siguientes conceptos:
- Creación de un servidor HTTP desde cero usando sockets.
- Programación Orientada a Objetos (POO) en C++.
- Autenticación mediante sesiones y cookies `HttpOnly`.
- Autorización basada en roles (Admin, Maestro, Alumno).
- Refactorización de código, arquitectura limpia y modularización.
- Integración de un frontend dinámico con un backend en C++.

## ✨ Características

- **Autenticación:** Login con usuario y contraseña, generación de cookies de sesión.
- **Autorización (RBAC):** Restricción de rutas según el rol del usuario.
- **Panel Administrativo:** CRUD completo de usuarios (Crear, Leer, Editar, Eliminar).
- **Gestión de Archivos:** Subida, listado y descarga de archivos con límite de tamaño (10 MB).
- **Seguridad:** Protección contra *Path Traversal* y sanitización de nombres de archivos.
- **Persistencia:** Almacenamiento de usuarios y metadatos de archivos en archivos `.txt`.

---

## 📸 Capturas de Pantalla

*(Nota: Guarda tus imágenes en la carpeta `docs/screenshots/` para que se visualicen aquí).*

### Pantalla de Login
![Login](docs/screenshots/login.png)

### Panel Administrativo
![Panel Admin](docs/screenshots/panel-admin.png)

### Gestión de Archivos
![Archivos](docs/screenshots/archivos.png)

---

## 🛠️ Tecnologías Usadas

- **Backend:** C++17, Sockets (POSIX), File I/O.
- **Frontend:** HTML5, CSS3, JavaScript (ES6+ - Fetch API).
- **Persistencia:** Archivos de texto plano (`.txt`).
- **Compilación:** Makefile.
- **Control de versiones:** Git.

---

## 📦 Requisitos

- Compilador con soporte C++17 (`g++ 9+` o superior).
- Herramienta `make` (para compilación automatizada).
- Navegador web moderno (Chrome, Firefox, Edge, etc.).
- Sistema Operativo: Linux, macOS o Windows (con WSL).

---

## 🚀 Instalación y Compilación

1. **Clona el repositorio o descarga los archivos:**
   Asegúrate de tener todos los archivos en una misma carpeta.

2. **Crea las carpetas de datos:**
   Verifica que existan las carpetas `data/` y `data/uploads/` en la raíz del proyecto.

3. **Compila el proyecto:**
   Abre tu terminal en la raíz del proyecto y ejecuta:
   ```bash
   make

(Si necesitas limpiar la compilación anterior, usa make clean).
▶️ Ejecución

Inicia el servidor con el siguiente comando:
bash

./servidor

Luego, abre tu navegador web y visita:
👉 http://localhost:8080

Credenciales de Prueba (por defecto):

    Usuario: admin

    Contraseña: 123

(El servidor creará automáticamente el archivo data/cuentas.txt con estas credenciales si no existe).
📁 Estructura del Proyecto

El código ha sido refactorizado siguiendo una arquitectura de capas:
text

Proyecto/
├── src/                    # Código fuente C++ (.cpp)
│   ├── main.cpp            # Punto de entrada (menos de 10 líneas)
│   ├── Servidor.cpp        # Bucle principal y sockets
│   ├── Router.cpp          # Enrutamiento y matriz de permisos
│   ├── HTTP.cpp            # Parseo de peticiones y respuestas
│   ├── Usuario.cpp         # Modelo de datos de usuario
│   └── BaseDatosTXT.cpp    # Persistencia en archivos de texto
├── include/                # Cabeceras (.h)
│   ├── Servidor.h
│   ├── Router.h
│   ├── HTTP.h
│   ├── Usuario.h
│   └── BaseDatosTXT.h
├── public/                 # Frontend (Servido por el servidor)
│   ├── index.html
│   ├── panel.html
│   ├── admin.html
│   ├── archivos.html
│   ├── styless.css
│   ├── app.js
│   ├── admin.js
│   ├── mi.png
│   └── fondo.gif
├── data/                   # Datos Persistentes
│   ├── cuentas.txt         # BD de Usuarios
│   ├── usuarios.txt        # BD de Alumnos (CRUD)
│   └── uploads/            # Carpeta para archivos subidos
├── docs/                   # Documentación adicional y capturas
├── Makefile                # Script de compilación
└── README.md               # Este archivo

💻 Uso y Ejemplos

    Abre http://localhost:8080/ en el navegador.

    Inicia sesión con el usuario admin y contraseña 123.

    Serás redirigido al panel de control. Desde ahí puedes:

        Ir al Panel de Administración para crear, editar o eliminar usuarios.

        Ir a la Gestión de Archivos para subir o descargar documentos.

Ejemplo de Petición (cURL)
bash

curl -X POST -H "Content-Type: application/json" \
-d '{"usuario":"admin","contrasena":"123"}' \
http://localhost:8080/api/login

🔌 API Endpoints
Método	Ruta	Rol Requerido	Descripción
POST	/api/login	Público	Inicia sesión (devuelve cookie).
POST	/api/logout	Cualquiera	Cierra sesión (borra cookie).
GET	/api/perfil	Cualquiera	Obtiene los datos de la sesión actual.
GET	/api/usuarios	Admin	Lista todos los usuarios.
POST	/api/usuarios	Admin	Crea un nuevo usuario.
PUT	/api/usuarios	Admin	Actualiza un usuario.
DELETE	/api/eliminarUsuario	Admin	Elimina un usuario.
GET	/api/archivos	Cualquiera	Lista los archivos subidos.
POST	/api/subir	Cualquiera	Sube un archivo (multipart/form-data).
GET	/archivo/{id}	Cualquiera	Descarga un archivo por su ID.
🗄️ Formato de Datos
data/cuentas.txt

Almacena los usuarios del sistema separados por el carácter | (pipe).
text

nombre|usuario|contrasena|rol
Administrador|admin|123|admin

data/uploads/index.txt

Almacena los metadatos de los archivos subidos.
text

id|nombreOriginal|nombreDisco|mime|tamano|fecha|usuario
1|tarea.pdf|1682345_tarea.pdf|application/pdf|1024|2023-10-25|admin

🏗️ Arquitectura y Refactorización

Este proyecto fue refactorizado (Actividad 42) para eliminar el "God Object" y separar responsabilidades:

    Capa de Red (Servidor): Solo maneja sockets y acepta conexiones.

    Capa HTTP (HTTP): Parsea peticiones y construye respuestas.

    Capa de Enrutamiento (Router): Decide qué handler llamar y verifica los roles.

    Capa de Persistencia (BaseDatosTXT): Abstrae la lectura/escritura de archivos.

    Modelo (Usuario): Representa los datos del dominio.

👤 Autor

    Oscar Guadalupe Perez Verdugo

    Institución: Universidad Tecnológica de Culiacán

    Proyecto académico desarrollado para la clase de Programación.

📄 Licencia

Este proyecto es de uso académico y educativo. Libre para ser estudiado y modificado.Prueba de PR
