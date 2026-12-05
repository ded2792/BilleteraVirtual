/*
 * reportes.h
 * Interfaz de la librería de reportes y listados.
 * En las funciones que reciben idUsuario, el valor TODOS_LOS_USUARIOS (0)
 * indica que el reporte es global (solo lo usa el administrador).
 */
#ifndef REPORTES_H
#define REPORTES_H

#include "sistema.h"

#define TODOS_LOS_USUARIOS 0

/* Listados generales */
void listarMovimientos(const Sistema *sistema, int idUsuario);
void listarPresupuestos(const Sistema *sistema, int idUsuario);

/* 1. Listado de usuarios registrados, con estado y fecha de alta. */
void reporteUsuariosRegistrados(const Sistema *sistema);

/* 2. Historial de movimientos de un usuario, ordenado cronológicamente. */
void reporteHistorialUsuario(const Sistema *sistema, int idUsuario);

/* 3. Resumen mensual de ingresos, gastos y ahorro de un usuario. */
void reporteResumenMensual(const Sistema *sistema, int idUsuario);

/* 4. Gastos de un usuario agrupados por categoría. */
void reporteGastosPorCategoria(const Sistema *sistema, int idUsuario);

/* 5. Categoría con mayor importe gastado durante un período. */
void reporteCategoriaMayorGasto(const Sistema *sistema, int idUsuario);

/* 6. Listado de presupuestos alcanzados o excedidos. */
void reportePresupuestosAlcanzados(const Sistema *sistema, int idUsuario);

/* 7. Ranking de usuarios según cantidad de movimientos realizados. */
void reporteRankingMovimientos(const Sistema *sistema);

/* 8. Ranking de usuarios según saldo disponible. */
void reporteRankingSaldo(const Sistema *sistema);

/* 9. Listado de transferencias enviadas y recibidas por un usuario. */
void reporteTransferencias(const Sistema *sistema, int idUsuario);

/* 10. Mes con mayor nivel de gasto para un usuario. */
void reporteMesMayorGasto(const Sistema *sistema, int idUsuario);

/* Extra: categorías más utilizadas (cantidad de movimientos por categoría). */
void reporteCategoriasMasUtilizadas(const Sistema *sistema);

#endif
