/*
 * movimientos.c
 * Implementación de la librería de movimientos.
 */
#include <stdio.h>
#include "movimientos.h"
#include "consola.h"

const char *textoTipoMovimiento(int tipo)
{
    switch (tipo) {
        case MOV_INGRESO: return "INGRESO";
        case MOV_GASTO: return "GASTO";
        case MOV_TRANSFERENCIA_ENVIADA: return "TRANSF. ENVIADA";
        case MOV_TRANSFERENCIA_RECIBIDA: return "TRANSF. RECIBIDA";
        default: return "DESCONOCIDO";
    }
}

const char *textoEstadoMovimiento(int estado)
{
    return estado == MOV_CONFIRMADO ? "CONFIRMADO" : "CANCELADO";
}

int esMovimientoEntrada(int tipo)
{
    return tipo == MOV_INGRESO || tipo == MOV_TRANSFERENCIA_RECIBIDA;
}

int buscarMovimientoPorId(const ListaMovimientos *lista, int id)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].id == id) {
            return i;
        }
    }
    return -1;
}

int generarIdMovimiento(const ListaMovimientos *lista)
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

double calcularSaldo(const ListaMovimientos *lista, int idUsuario)
{
    double saldo = 0;
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        if (movimiento->idUsuario != idUsuario || movimiento->estado != MOV_CONFIRMADO) {
            continue;
        }
        if (esMovimientoEntrada(movimiento->tipo)) {
            saldo += movimiento->importe;
        } else {
            saldo -= movimiento->importe;
        }
    }
    return saldo;
}

int contarMovimientosUsuario(const ListaMovimientos *lista, int idUsuario)
{
    int cantidad = 0;
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].idUsuario == idUsuario &&
            lista->elementos[i].estado == MOV_CONFIRMADO) {
            cantidad++;
        }
    }
    return cantidad;
}

double calcularGastoCategoriaMes(const ListaMovimientos *lista, int idUsuario,
                                 int codigoCategoria, int mes, int anio)
{
    double total = 0;
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        if (movimiento->idUsuario == idUsuario && movimiento->tipo == MOV_GASTO &&
            movimiento->estado == MOV_CONFIRMADO &&
            movimiento->codigoCategoria == codigoCategoria &&
            fechaEnPeriodo(movimiento->fecha, mes, anio)) {
            total += movimiento->importe;
        }
    }
    return total;
}

int registrarMovimiento(ListaMovimientos *lista, int idUsuario, Fecha fecha, int tipo,
                        double importe, int codigoCategoria, const char *descripcion)
{
    Movimiento nuevo;

    if (lista->cantidad >= MAX_MOVIMIENTOS) {
        return 0;
    }
    nuevo.id = generarIdMovimiento(lista);
    nuevo.idUsuario = idUsuario;
    nuevo.fecha = fecha;
    nuevo.tipo = tipo;
    nuevo.importe = importe;
    nuevo.codigoCategoria = codigoCategoria;
    copiarTexto(nuevo.descripcion, descripcion, LARGO_DESCRIPCION);
    nuevo.estado = MOV_CONFIRMADO;
    nuevo.idMovimientoRelacionado = 0;
    nuevo.fechaCancelacion = fecha;

    lista->elementos[lista->cantidad] = nuevo;
    lista->cantidad++;
    return nuevo.id;
}

int registrarTransferencia(ListaMovimientos *lista, int idEmisor, int idReceptor, Fecha fecha,
                           double importe, const char *descripcion)
{
    int idSalida;
    int idEntrada;

    /* Atomicidad: antes de registrar nada se verifica que entren los dos movimientos. */
    if (lista->cantidad + 2 > MAX_MOVIMIENTOS) {
        return 0;
    }
    if (idEmisor == idReceptor || importe <= 0 || calcularSaldo(lista, idEmisor) + TOLERANCIA_IMPORTE < importe) {
        return 0;
    }

    idSalida = registrarMovimiento(lista, idEmisor, fecha, MOV_TRANSFERENCIA_ENVIADA,
                                   importe, SIN_CATEGORIA, descripcion);
    idEntrada = registrarMovimiento(lista, idReceptor, fecha, MOV_TRANSFERENCIA_RECIBIDA,
                                    importe, SIN_CATEGORIA, descripcion);
    if (idSalida == 0 || idEntrada == 0) {
        /* No debería ocurrir por la verificación previa, pero se deshace por seguridad. */
        if (idSalida != 0) {
            lista->cantidad--;
        }
        return 0;
    }

    /* Se relacionan las dos mitades de la transferencia. */
    lista->elementos[lista->cantidad - 2].idMovimientoRelacionado = idEntrada;
    lista->elementos[lista->cantidad - 1].idMovimientoRelacionado = idSalida;
    return 1;
}

int puedeCancelarMovimiento(const ListaMovimientos *lista, const Movimiento *movimiento,
                            char *motivo, int tamanioMotivo)
{
    Fecha hoy = fechaActual();

    if (movimiento->estado == MOV_CANCELADO) {
        snprintf(motivo, tamanioMotivo, "El movimiento ya se encuentra cancelado.");
        return 0;
    }
    if (movimiento->tipo != MOV_INGRESO && movimiento->tipo != MOV_GASTO) {
        snprintf(motivo, tamanioMotivo, "Las transferencias no pueden cancelarse.");
        return 0;
    }
    if (!fechaEnPeriodo(movimiento->fecha, hoy.mes, hoy.anio)) {
        snprintf(motivo, tamanioMotivo, "Solo pueden cancelarse movimientos del mes en curso.");
        return 0;
    }
    if (movimiento->tipo == MOV_INGRESO &&
        calcularSaldo(lista, movimiento->idUsuario) + TOLERANCIA_IMPORTE < movimiento->importe) {
        snprintf(motivo, tamanioMotivo,
                 "Cancelar este ingreso dejaría el saldo en negativo.");
        return 0;
    }
    motivo[0] = '\0';
    return 1;
}

void cancelarMovimiento(Movimiento *movimiento)
{
    movimiento->estado = MOV_CANCELADO;
    movimiento->fechaCancelacion = fechaActual();
}

void mostrarEncabezadoMovimientos(void)
{
    printf("%-5s %-10s  %-16s %-16s %13s  %-10s %s\n",
           "ID", "FECHA", "TIPO", "CATEGORÍA", "IMPORTE", "ESTADO", "DESCRIPCIÓN");
    printf("---------------------------------------------------------------------------------------------------\n");
}

void mostrarMovimiento(const Movimiento *movimiento, const ListaCategorias *categorias)
{
    char fecha[LARGO_TEXTO_FECHA];
    char signo = esMovimientoEntrada(movimiento->tipo) ? '+' : '-';

    fechaATexto(movimiento->fecha, fecha);
    printf("%-5d %-10s  %-16s %-16.16s %c%12.2f  %-10s %.25s\n",
           movimiento->id, fecha, textoTipoMovimiento(movimiento->tipo),
           nombreCategoria(categorias, movimiento->codigoCategoria),
           signo, movimiento->importe, textoEstadoMovimiento(movimiento->estado),
           movimiento->descripcion);
}
