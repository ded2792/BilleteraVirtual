/*
 * presupuestos.h
 * Interfaz de la librería de presupuestos mensuales por categoría.
 */
#ifndef PRESUPUESTOS_H
#define PRESUPUESTOS_H

#define MAX_PRESUPUESTOS 500

/* A partir de este porcentaje del límite, el presupuesto está "próximo al límite". */
#define PORCENTAJE_PROXIMO_LIMITE 80.0

/* Nivel de consumo de un presupuesto */
#define NIVEL_DISPONIBLE 1
#define NIVEL_PROXIMO_LIMITE 2
#define NIVEL_ALCANZADO 3
#define NIVEL_EXCEDIDO 4

typedef struct {
    int id;
    int idUsuario;
    int codigoCategoria;
    int mes;
    int anio;
    double montoLimite;
    int estado;        /* ESTADO_ACTIVO / ESTADO_INACTIVO */
} Presupuesto;

typedef struct {
    Presupuesto elementos[MAX_PRESUPUESTOS];
    int cantidad;
} ListaPresupuestos;

int buscarPresupuestoPorId(const ListaPresupuestos *lista, int id);

/* Busca el presupuesto de un usuario para una categoría, mes y año (cualquier estado). */
int buscarPresupuesto(const ListaPresupuestos *lista, int idUsuario, int codigoCategoria,
                      int mes, int anio);

int generarIdPresupuesto(const ListaPresupuestos *lista);
int agregarPresupuesto(ListaPresupuestos *lista, Presupuesto nuevo);

/* Compara lo gastado con el límite y devuelve el nivel de consumo. */
int calcularNivelPresupuesto(double gastado, double limite);
const char *textoNivelPresupuesto(int nivel);

#endif
