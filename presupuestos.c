/*
 * presupuestos.c
 * Implementación de la librería de presupuestos.
 */
#include "presupuestos.h"
#include "movimientos.h"   /* TOLERANCIA_IMPORTE */

int buscarPresupuestoPorId(const ListaPresupuestos *lista, int id)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].id == id) {
            return i;
        }
    }
    return -1;
}

int buscarPresupuesto(const ListaPresupuestos *lista, int idUsuario, int codigoCategoria,
                      int mes, int anio)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        const Presupuesto *presupuesto = &lista->elementos[i];
        if (presupuesto->idUsuario == idUsuario &&
            presupuesto->codigoCategoria == codigoCategoria &&
            presupuesto->mes == mes && presupuesto->anio == anio) {
            return i;
        }
    }
    return -1;
}

int generarIdPresupuesto(const ListaPresupuestos *lista)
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

int agregarPresupuesto(ListaPresupuestos *lista, Presupuesto nuevo)
{
    if (lista->cantidad >= MAX_PRESUPUESTOS) {
        return 0;
    }
    lista->elementos[lista->cantidad] = nuevo;
    lista->cantidad++;
    return 1;
}

int calcularNivelPresupuesto(double gastado, double limite)
{
    double diferencia = gastado - limite;

    if (diferencia > TOLERANCIA_IMPORTE) {
        return NIVEL_EXCEDIDO;
    }
    if (diferencia >= -TOLERANCIA_IMPORTE) {
        return NIVEL_ALCANZADO;
    }
    if (gastado * 100.0 >= limite * PORCENTAJE_PROXIMO_LIMITE) {
        return NIVEL_PROXIMO_LIMITE;
    }
    return NIVEL_DISPONIBLE;
}

const char *textoNivelPresupuesto(int nivel)
{
    switch (nivel) {
        case NIVEL_PROXIMO_LIMITE: return "PRÓXIMO AL LÍMITE";
        case NIVEL_ALCANZADO: return "ALCANZADO";
        case NIVEL_EXCEDIDO: return "EXCEDIDO";
        default: return "DISPONIBLE";
    }
}
