/*
 * usuarios.h
 * Interfaz de la librería de usuarios: estructura, validaciones, búsquedas y ABM.
 */
#ifndef USUARIOS_H
#define USUARIOS_H

#include "fecha.h"

#define MAX_USUARIOS 100
#define LARGO_NOMBRE 41
#define LARGO_DNI 9            /* hasta 8 dígitos + '\0' */
#define LARGO_CORREO 61
#define LARGO_CONTRASENIA 31
#define MIN_CONTRASENIA 6

#define ESTADO_INACTIVO 0
#define ESTADO_ACTIVO 1

/* Resultados de la autenticación. */
#define LOGIN_INCORRECTO -1
#define LOGIN_INACTIVO -2

typedef struct {
    int id;
    char nombre[LARGO_NOMBRE];
    char apellido[LARGO_NOMBRE];
    char dni[LARGO_DNI];
    char correo[LARGO_CORREO];
    char contrasenia[LARGO_CONTRASENIA];
    Fecha fechaNacimiento;
    Fecha fechaAlta;
    int estado;
} Usuario;

typedef struct {
    Usuario elementos[MAX_USUARIOS];
    int cantidad;
} ListaUsuarios;

/* Validaciones */
int esDniValido(const char *dni);
int esCorreoValido(const char *correo);
int esContraseniaValida(const char *contrasenia);
const char *textoEstado(int estado);

/* Búsquedas: devuelven la posición en el arreglo o -1 si no existe. */
int buscarUsuarioPorId(const ListaUsuarios *lista, int id);
int buscarUsuarioPorCorreo(const ListaUsuarios *lista, const char *correo);
int buscarUsuarioPorDni(const ListaUsuarios *lista, const char *dni);

int generarIdUsuario(const ListaUsuarios *lista);
int agregarUsuario(ListaUsuarios *lista, Usuario nuevo);

/* Devuelve la posición del usuario, LOGIN_INCORRECTO o LOGIN_INACTIVO. */
int autenticarUsuario(const ListaUsuarios *lista, const char *correo, const char *contrasenia);

/* Presentación */
void mostrarEncabezadoUsuarios(void);
void mostrarUsuario(const Usuario *usuario);
void listarUsuarios(const ListaUsuarios *lista);

/* Pide un ID de usuario por teclado y devuelve su posición o -1 si se canceló/no existe. */
int seleccionarUsuario(const ListaUsuarios *lista);

/* Operaciones del administrador. Devuelven 1 si hubo cambios que guardar. */
int altaUsuario(ListaUsuarios *lista);
int bajaUsuario(ListaUsuarios *lista);
int modificarUsuario(ListaUsuarios *lista);
int reactivarUsuario(ListaUsuarios *lista);

#endif
