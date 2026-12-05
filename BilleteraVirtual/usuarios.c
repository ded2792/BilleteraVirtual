/*
 * usuarios.c
 * Implementación de la librería de usuarios.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "usuarios.h"
#include "consola.h"

/* ---------------------------------------------------------------------------
 * Validaciones
 * ------------------------------------------------------------------------- */

int esDniValido(const char *dni)
{
    int largo = (int) strlen(dni);
    int i;

    if (largo < 7 || largo > 8) {
        return 0;
    }
    for (i = 0; i < largo; i++) {
        if (!isdigit((unsigned char) dni[i])) {
            return 0;
        }
    }
    return 1;
}

int esCorreoValido(const char *correo)
{
    const char *arroba = strchr(correo, '@');
    const char *punto;
    int i;

    for (i = 0; correo[i] != '\0'; i++) {
        if (isspace((unsigned char) correo[i])) {
            return 0;
        }
    }
    /* Debe haber texto antes de la @, una sola @ y un punto después del dominio. */
    if (arroba == NULL || arroba == correo || strchr(arroba + 1, '@') != NULL) {
        return 0;
    }
    punto = strrchr(arroba, '.');
    return punto != NULL && punto > arroba + 1 && punto[1] != '\0';
}

int esContraseniaValida(const char *contrasenia)
{
    return (int) strlen(contrasenia) >= MIN_CONTRASENIA;
}

const char *textoEstado(int estado)
{
    return estado == ESTADO_ACTIVO ? "ACTIVO" : "INACTIVO";
}

/* ---------------------------------------------------------------------------
 * Búsquedas y altas
 * ------------------------------------------------------------------------- */

int buscarUsuarioPorId(const ListaUsuarios *lista, int id)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].id == id) {
            return i;
        }
    }
    return -1;
}

int buscarUsuarioPorCorreo(const ListaUsuarios *lista, const char *correo)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (compararSinMayusculas(lista->elementos[i].correo, correo) == 0) {
            return i;
        }
    }
    return -1;
}

int buscarUsuarioPorDni(const ListaUsuarios *lista, const char *dni)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (strcmp(lista->elementos[i].dni, dni) == 0) {
            return i;
        }
    }
    return -1;
}

int generarIdUsuario(const ListaUsuarios *lista)
{
    int mayor = 0;
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].id > mayor) {
            mayor = lista->elementos[i].id;
        }
    }
    return mayor + 1;
}

int agregarUsuario(ListaUsuarios *lista, Usuario nuevo)
{
    if (lista->cantidad >= MAX_USUARIOS) {
        return 0;
    }
    lista->elementos[lista->cantidad] = nuevo;
    lista->cantidad++;
    return 1;
}

int autenticarUsuario(const ListaUsuarios *lista, const char *correo, const char *contrasenia)
{
    int posicion = buscarUsuarioPorCorreo(lista, correo);

    if (posicion == -1 || strcmp(lista->elementos[posicion].contrasenia, contrasenia) != 0) {
        return LOGIN_INCORRECTO;
    }
    if (lista->elementos[posicion].estado != ESTADO_ACTIVO) {
        return LOGIN_INACTIVO;
    }
    return posicion;
}

/* ---------------------------------------------------------------------------
 * Presentación
 * ------------------------------------------------------------------------- */

void mostrarEncabezadoUsuarios(void)
{
    printf("%-4s %-22s %-9s %-28s %-10s %-8s\n",
           "ID", "APELLIDO, NOMBRE", "DNI", "CORREO", "ALTA", "ESTADO");
    printf("-------------------------------------------------------------------------------------\n");
}

void mostrarUsuario(const Usuario *usuario)
{
    char nombreCompleto[2 * LARGO_NOMBRE + 2];
    char alta[LARGO_TEXTO_FECHA];

    sprintf(nombreCompleto, "%s, %s", usuario->apellido, usuario->nombre);
    fechaATexto(usuario->fechaAlta, alta);
    printf("%-4d %-22.22s %-9s %-28.28s %-10s %-8s\n",
           usuario->id, nombreCompleto, usuario->dni, usuario->correo, alta,
           textoEstado(usuario->estado));
}

void listarUsuarios(const ListaUsuarios *lista)
{
    int i;

    if (lista->cantidad == 0) {
        mostrarAdvertencia("No hay usuarios registrados.");
        return;
    }
    mostrarEncabezadoUsuarios();
    for (i = 0; i < lista->cantidad; i++) {
        mostrarUsuario(&lista->elementos[i]);
    }
    printf("\nTotal de usuarios: %d\n", lista->cantidad);
}

int seleccionarUsuario(const ListaUsuarios *lista)
{
    int id;
    int posicion;

    listarUsuarios(lista);
    if (lista->cantidad == 0) {
        return -1;
    }
    id = leerEntero("\nIngrese el ID del usuario (0 para volver): ", 0, 1000000);
    if (id == 0) {
        return -1;
    }
    posicion = buscarUsuarioPorId(lista, id);
    if (posicion == -1) {
        mostrarError("No existe un usuario con ese ID.");
    }
    return posicion;
}

/* ---------------------------------------------------------------------------
 * Lectura validada de cada dato
 * ------------------------------------------------------------------------- */

/* Lee un DNI válido que no pertenezca a otro usuario (idPropio = 0 en un alta). */
static void leerDniUnico(const ListaUsuarios *lista, char *dni, int idPropio)
{
    int posicion;
    char ingresado[LARGO_LINEA];

    do {
        leerTexto("DNI (solo números, 7 u 8 dígitos): ", ingresado, LARGO_LINEA, 0);
        if (!esDniValido(ingresado)) {
            mostrarError("El DNI debe ser numérico y tener 7 u 8 dígitos.");
            continue;
        }
        posicion = buscarUsuarioPorDni(lista, ingresado);
        if (posicion != -1 && lista->elementos[posicion].id != idPropio) {
            mostrarError("Ya existe un usuario con ese DNI.");
            continue;
        }
        copiarTexto(dni, ingresado, LARGO_DNI);
        return;
    } while (1);
}

static void leerCorreoUnico(const ListaUsuarios *lista, char *correo, int idPropio)
{
    int posicion;

    do {
        leerTexto("Correo electrónico: ", correo, LARGO_CORREO, 0);
        if (!esCorreoValido(correo)) {
            mostrarError("El correo electrónico no tiene un formato válido (ej: nombre@dominio.com).");
            continue;
        }
        posicion = buscarUsuarioPorCorreo(lista, correo);
        if (posicion != -1 && lista->elementos[posicion].id != idPropio) {
            mostrarError("El correo electrónico ya está registrado.");
            continue;
        }
        return;
    } while (1);
}

static void leerContraseniaValida(char *contrasenia)
{
    char mensaje[80];

    sprintf(mensaje, "Contraseña (mínimo %d caracteres): ", MIN_CONTRASENIA);
    do {
        leerContrasenia(mensaje, contrasenia, LARGO_CONTRASENIA);
        if (esContraseniaValida(contrasenia)) {
            return;
        }
        printf("[ERROR] La contraseña debe tener al menos %d caracteres.\n", MIN_CONTRASENIA);
    } while (1);
}

static Fecha leerFechaNacimiento(void)
{
    Fecha fecha;

    do {
        fecha = leerFecha("Fecha de nacimiento (dd/mm/aaaa): ", 0);
        if (!esFechaFutura(fecha)) {
            return fecha;
        }
        mostrarError("La fecha de nacimiento no puede ser futura.");
    } while (1);
}

/* ---------------------------------------------------------------------------
 * ABM
 * ------------------------------------------------------------------------- */

int altaUsuario(ListaUsuarios *lista)
{
    Usuario nuevo;

    mostrarTitulo("ALTA DE USUARIO");
    if (lista->cantidad >= MAX_USUARIOS) {
        mostrarError("Se alcanzó la cantidad máxima de usuarios.");
        return 0;
    }

    leerTexto("Nombre: ", nuevo.nombre, LARGO_NOMBRE, 0);
    leerTexto("Apellido: ", nuevo.apellido, LARGO_NOMBRE, 0);
    leerDniUnico(lista, nuevo.dni, 0);
    leerCorreoUnico(lista, nuevo.correo, 0);
    leerContraseniaValida(nuevo.contrasenia);
    nuevo.fechaNacimiento = leerFechaNacimiento();
    nuevo.fechaAlta = fechaActual();
    nuevo.estado = ESTADO_ACTIVO;
    nuevo.id = generarIdUsuario(lista);

    if (!leerConfirmacion("¿Confirma el alta del usuario?")) {
        mostrarAdvertencia("Alta cancelada.");
        return 0;
    }
    agregarUsuario(lista, nuevo);
    printf("[OK] Usuario registrado correctamente con ID %d.\n", nuevo.id);
    return 1;
}

int bajaUsuario(ListaUsuarios *lista)
{
    int posicion;
    Usuario *usuario;

    mostrarTitulo("BAJA LÓGICA DE USUARIO");
    posicion = seleccionarUsuario(lista);
    if (posicion == -1) {
        return 0;
    }
    usuario = &lista->elementos[posicion];
    if (usuario->estado == ESTADO_INACTIVO) {
        mostrarAdvertencia("El usuario ya se encuentra inactivo.");
        return 0;
    }
    printf("\nUsuario: %s %s (%s)\n", usuario->nombre, usuario->apellido, usuario->correo);
    printf("Su historial de movimientos se conservará.\n");
    if (!leerConfirmacion("¿Confirma la baja (bloqueo) del usuario?")) {
        mostrarAdvertencia("Operación cancelada.");
        return 0;
    }
    usuario->estado = ESTADO_INACTIVO;
    mostrarExito("Usuario dado de baja. Ya no podrá operar en el sistema.");
    return 1;
}

int reactivarUsuario(ListaUsuarios *lista)
{
    int posicion;
    Usuario *usuario;

    mostrarTitulo("REACTIVAR USUARIO");
    posicion = seleccionarUsuario(lista);
    if (posicion == -1) {
        return 0;
    }
    usuario = &lista->elementos[posicion];
    if (usuario->estado == ESTADO_ACTIVO) {
        mostrarAdvertencia("El usuario ya se encuentra activo.");
        return 0;
    }
    if (!leerConfirmacion("¿Confirma la reactivación del usuario?")) {
        mostrarAdvertencia("Operación cancelada.");
        return 0;
    }
    usuario->estado = ESTADO_ACTIVO;
    mostrarExito("Usuario reactivado correctamente.");
    return 1;
}

int modificarUsuario(ListaUsuarios *lista)
{
    int posicion;
    int opcion;
    Usuario copia;

    mostrarTitulo("MODIFICACIÓN DE USUARIO");
    posicion = seleccionarUsuario(lista);
    if (posicion == -1) {
        return 0;
    }
    /* Se trabaja sobre una copia y se guarda solo si la persona confirma. */
    copia = lista->elementos[posicion];

    do {
        char nacimiento[LARGO_TEXTO_FECHA];

        fechaATexto(copia.fechaNacimiento, nacimiento);
        printf("\n");
        mostrarTitulo("DATOS DEL USUARIO");
        printf(" 1. Nombre: %s\n", copia.nombre);
        printf(" 2. Apellido: %s\n", copia.apellido);
        printf(" 3. DNI: %s\n", copia.dni);
        printf(" 4. Correo electrónico: %s\n", copia.correo);
        printf(" 5. Contraseña: ******\n");
        printf(" 6. Fecha de nacimiento: %s\n", nacimiento);
        printf(" 7. Guardar cambios y volver\n");
        printf(" 8. Descartar cambios y volver\n");
        opcion = leerOpcion(8);

        switch (opcion) {
            case 1: leerTexto("Nuevo nombre: ", copia.nombre, LARGO_NOMBRE, 0); break;
            case 2: leerTexto("Nuevo apellido: ", copia.apellido, LARGO_NOMBRE, 0); break;
            case 3: leerDniUnico(lista, copia.dni, copia.id); break;
            case 4: leerCorreoUnico(lista, copia.correo, copia.id); break;
            case 5: leerContraseniaValida(copia.contrasenia); break;
            case 6: copia.fechaNacimiento = leerFechaNacimiento(); break;
            case 7:
                lista->elementos[posicion] = copia;
                mostrarExito("Usuario modificado correctamente.");
                return 1;
            default:
                mostrarAdvertencia("No se guardaron cambios.");
                return 0;
        }
    } while (1);
}
