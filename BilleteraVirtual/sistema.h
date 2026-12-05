/*
 * sistema.h
 * Agrupa todas las colecciones del programa en una sola estructura
 * y define las credenciales del administrador.
 */
#ifndef SISTEMA_H
#define SISTEMA_H

#include "usuarios.h"
#include "categorias.h"
#include "movimientos.h"
#include "presupuestos.h"

/* Credenciales del administrador, definidas previamente por la cátedra/equipo. */
#define ADMIN_USUARIO "admin"
#define ADMIN_CONTRASENIA "admin123"

typedef struct {
    ListaUsuarios usuarios;
    ListaCategorias categorias;
    ListaMovimientos movimientos;
    ListaPresupuestos presupuestos;
} Sistema;

/* Deja todas las colecciones vacías. */
void inicializarSistema(Sistema *sistema);

/* Carga categorías por defecto y datos de prueba (solo en la primera ejecución). */
void cargarDatosDePrueba(Sistema *sistema);

#endif
