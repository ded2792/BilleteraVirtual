/*
 * movimientos.h
 * Interfaz de la librería de movimientos: registro, saldo, transferencias y cancelaciones.
 */
#ifndef MOVIMIENTOS_H
#define MOVIMIENTOS_H

#include "fecha.h"
#include "categorias.h"

#define MAX_MOVIMIENTOS 3000
#define LARGO_DESCRIPCION 61

/* Margen para comparar importes con decimales (medio centavo). */
#define TOLERANCIA_IMPORTE 0.005

/* Tipos de movimiento */
#define MOV_INGRESO 1
#define MOV_GASTO 2
#define MOV_TRANSFERENCIA_ENVIADA 3
#define MOV_TRANSFERENCIA_RECIBIDA 4

/* Estados de un movimiento */
#define MOV_CONFIRMADO 1
#define MOV_CANCELADO 2

typedef struct {
    int id;
    int idUsuario;
    Fecha fecha;
    int tipo;
    double importe;               /* siempre positivo: el signo lo da el tipo */
    int codigoCategoria;          /* SIN_CATEGORIA en las transferencias */
    char descripcion[LARGO_DESCRIPCION];
    int estado;
    int idMovimientoRelacionado;  /* la otra mitad de una transferencia, 0 si no aplica */
    Fecha fechaCancelacion;       /* solo tiene sentido si estado == MOV_CANCELADO */
} Movimiento;

typedef struct {
    Movimiento elementos[MAX_MOVIMIENTOS];
    int cantidad;
} ListaMovimientos;

const char *textoTipoMovimiento(int tipo);
const char *textoEstadoMovimiento(int estado);

/* Devuelve 1 si el tipo suma al saldo (ingreso o transferencia recibida). */
int esMovimientoEntrada(int tipo);

int buscarMovimientoPorId(const ListaMovimientos *lista, int id);
int generarIdMovimiento(const ListaMovimientos *lista);

/* Saldo = entradas confirmadas - salidas confirmadas. */
double calcularSaldo(const ListaMovimientos *lista, int idUsuario);

/* Cantidad de movimientos confirmados de un usuario. */
int contarMovimientosUsuario(const ListaMovimientos *lista, int idUsuario);

/* Total de gastos confirmados de un usuario en una categoría durante un mes/año. */
double calcularGastoCategoriaMes(const ListaMovimientos *lista, int idUsuario,
                                 int codigoCategoria, int mes, int anio);

/* Agrega un movimiento confirmado. Devuelve el ID asignado o 0 si no hay espacio. */
int registrarMovimiento(ListaMovimientos *lista, int idUsuario, Fecha fecha, int tipo,
                        double importe, int codigoCategoria, const char *descripcion);

/*
 * Registra una transferencia de forma atómica: genera la salida del emisor y la
 * entrada del receptor, relacionadas entre sí. Si no puede registrar las dos,
 * no registra ninguna. Devuelve 1 si se completó.
 */
int registrarTransferencia(ListaMovimientos *lista, int idEmisor, int idReceptor, Fecha fecha,
                           double importe, const char *descripcion);

/*
 * Reglas de cancelación definidas para este trabajo (ver documentación).
 * Devuelve 1 si el movimiento puede cancelarse; si no, escribe el motivo.
 */
int puedeCancelarMovimiento(const ListaMovimientos *lista, const Movimiento *movimiento,
                            char *motivo, int tamanioMotivo);

/* Marca el movimiento como cancelado (no lo borra). */
void cancelarMovimiento(Movimiento *movimiento);

/* Presentación */
void mostrarEncabezadoMovimientos(void);
void mostrarMovimiento(const Movimiento *movimiento, const ListaCategorias *categorias);

#endif
