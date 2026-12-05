/*
 * archivos.h
 * Interfaz de la librería de persistencia: guarda y recupera las colecciones
 * en archivos binarios para que los datos se conserven entre ejecuciones.
 */
#ifndef ARCHIVOS_H
#define ARCHIVOS_H

#include "sistema.h"

#define ARCHIVO_USUARIOS "usuarios.dat"
#define ARCHIVO_CATEGORIAS "categorias.dat"
#define ARCHIVO_MOVIMIENTOS "movimientos.dat"
#define ARCHIVO_PRESUPUESTOS "presupuestos.dat"

/* Cada función devuelve 1 si la operación fue exitosa. */
int guardarUsuarios(const ListaUsuarios *lista);
int guardarCategorias(const ListaCategorias *lista);
int guardarMovimientos(const ListaMovimientos *lista);
int guardarPresupuestos(const ListaPresupuestos *lista);
int guardarTodo(const Sistema *sistema);

/*
 * Carga todas las colecciones. Devuelve 1 si existían los archivos de datos,
 * o 0 si es la primera ejecución (no hay datos guardados).
 */
int cargarTodo(Sistema *sistema);

#endif
