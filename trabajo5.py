estudiantes = {}

def agregar_estudiante():
    id_est = input("ID del estudiante: ").strip().upper()
    if id_est in estudiantes:
        print("Ese ID ya existe.")
        return
        
    nombre = input("Nombre completo: ")
    try:
        edad = int(input("Edad: "))
    except ValueError:
        print("La edad debe ser un número.")
        return
        
    calificaciones = []
    print("Escribe las calificaciones. Escribe 'fin' para terminar.")
    while True:
        entrada = input("Calificación: ").strip()
        if entrada.lower() == 'fin':
            break
        try:
            nota = float(entrada)
            if 0 <= nota <= 10:  # Rango estándar opcional
                calificaciones.append(nota)
            else:
                print("La calificación debe estar entre 0 y 10.")
        except ValueError:
            print("La calificación debe ser un número válido.")
            
    estudiantes[id_est] = {
        'nombre': nombre, 
        'edad': edad, 
        'calificaciones': calificaciones
    }
    print("Estudiante agregado correctamente.")

def mostrar_estudiantes():
    if not estudiantes:
        print("No hay estudiantes registrados.")
        return
    for id_est, datos in estudiantes.items():
        print(f"\nID: {id_est}")
        print(f"Nombre: {datos['nombre']}")
        print(f"Edad: {datos['edad']}")
        print(f"Calificaciones: {datos['calificaciones']}")

def mostrar_promedio():
    id_est = input("ID del estudiante: ").strip().upper()
    if id_est not in estudiantes:
        print("El estudiante no existe.")
        return
        
    notas = estudiantes[id_est]['calificaciones']
    promedio = sum(notas) / len(notas) if notas else 0
    
    print(f"Estudiante: {estudiantes[id_est]['nombre']}")
    print(f"Promedio: {promedio:.1f}")

def eliminar_estudiante():
    id_est = input("ID del estudiante: ").strip().upper()
    if id_est not in estudiantes:
        print("El estudiante no existe.")
        return
    del estudiantes[id_est]
    print("Estudiante eliminado correctamente.")

def menu():
    while True:
        print("\n==============================")
        print("     GESTOR DE ESTUDIANTES    ")
        print("==============================")
        print("1. Agregar estudiante")
        print("2. Mostrar estudiantes")
        print("3. Calcular promedio")
        print("4. Eliminar estudiante")
        print("5. Salir")
        print("==============================")
        
        opcion = input("Seleccione una opción: ").strip()
        
        if opcion == '1':
            agregar_estudiante()
        elif opcion == '2':
            mostrar_estudiantes()
        elif opcion == '3':
            mostrar_promedio()
        elif opcion == '4':
            eliminar_estudiante()
        elif opcion == '5':
            print("¡Hasta luego!")
            break
        else:
            print("Opción inválida.")

if __name__ == "__main__":
    menu()
