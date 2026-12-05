/*
 * reportes.c
 * Implementación de los reportes. Recorren los arreglos, acumulan importes,
 * buscan máximos y ordenan resultados.
 */
#include <stdio.h>
#include "reportes.h"
#include "consola.h"

#define MAX_PERIODOS 600

static const char *nombresMeses[] = {
    "Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio", "Julio",
    "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre"
};

/* ---------------------------------------------------------------------------
 * Funciones auxiliares
 * ------------------------------------------------------------------------- */

static int perteneceAlUsuario(int idMovimientoUsuario, int idUsuario)
{
    return idUsuario == TODOS_LOS_USUARIOS || idMovimientoUsuario == idUsuario;
}

static const char *correoDeUsuario(const Sistema *sistema, int idUsuario)
{
    int posicion = buscarUsuarioPorId(&sistema->usuarios, idUsuario);

    return posicion == -1 ? "(desconocido)" : sistema->usuarios.elementos[posicion].correo;
}

/* Ordena posiciones de movimientos por fecha y, a igual fecha, por ID (inserción). */
static void ordenarMovimientosPorFecha(const ListaMovimientos *lista, int posiciones[], int cantidad)
{
    int i;
    int j;

    for (i = 1; i < cantidad; i++) {
        int actual = posiciones[i];
        const Movimiento *movimientoActual = &lista->elementos[actual];

        j = i - 1;
        while (j >= 0) {
            const Movimiento *anterior = &lista->elementos[posiciones[j]];
            int comparacion = compararFechas(anterior->fecha, movimientoActual->fecha);
            if (comparacion > 0 || (comparacion == 0 && anterior->id > movimientoActual->id)) {
                posiciones[j + 1] = posiciones[j];
                j--;
            } else {
                break;
            }
        }
        posiciones[j + 1] = actual;
    }
}

/* Ordena posiciones de mayor a menor según los valores indicados (burbujeo). */
static void ordenarPorValorDescendente(int posiciones[], const double valores[], int cantidad)
{
    int i;
    int j;

    for (i = 0; i < cantidad - 1; i++) {
        for (j = 0; j < cantidad - 1 - i; j++) {
            if (valores[posiciones[j]] < valores[posiciones[j + 1]]) {
                int auxiliar = posiciones[j];
                posiciones[j] = posiciones[j + 1];
                posiciones[j + 1] = auxiliar;
            }
        }
    }
}

/* Pide un rango de fechas válido (desde <= hasta). */
static void leerRangoFechas(Fecha *desde, Fecha *hasta)
{
    do {
        *desde = leerFecha("Fecha desde (dd/mm/aaaa): ", 0);
        *hasta = leerFecha("Fecha hasta (dd/mm/aaaa, ENTER = hoy): ", 1);
        if (compararFechas(*desde, *hasta) <= 0) {
            return;
        }
        mostrarError("La fecha desde no puede ser posterior a la fecha hasta.");
    } while (1);
}

/* ---------------------------------------------------------------------------
 * Listados generales
 * ------------------------------------------------------------------------- */

void listarMovimientos(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    int encontrados = 0;
    int i;

    if (idUsuario == TODOS_LOS_USUARIOS) {
        printf("%-8s ", "USUARIO");
    }
    mostrarEncabezadoMovimientos();
    for (i = 0; i < lista->cantidad; i++) {
        if (perteneceAlUsuario(lista->elementos[i].idUsuario, idUsuario)) {
            if (idUsuario == TODOS_LOS_USUARIOS) {
                printf("%-8d ", lista->elementos[i].idUsuario);
            }
            mostrarMovimiento(&lista->elementos[i], &sistema->categorias);
            encontrados++;
        }
    }
    if (encontrados == 0) {
        mostrarAdvertencia("No hay movimientos registrados.");
    } else {
        printf("\nTotal de movimientos: %d\n", encontrados);
    }
}

void listarPresupuestos(const Sistema *sistema, int idUsuario)
{
    const ListaPresupuestos *lista = &sistema->presupuestos;
    int encontrados = 0;
    int i;

    printf("%-4s %-7s %-16s %-8s %12s %12s %6s  %-18s %s\n", "ID", "USUARIO", "CATEGORÍA",
           "PERÍODO", "LÍMITE", "GASTADO", "%", "NIVEL", "ESTADO");
    printf("---------------------------------------------------------------------------------------------------\n");
    for (i = 0; i < lista->cantidad; i++) {
        const Presupuesto *presupuesto = &lista->elementos[i];
        double gastado;
        double porcentaje;

        if (!perteneceAlUsuario(presupuesto->idUsuario, idUsuario)) {
            continue;
        }
        gastado = calcularGastoCategoriaMes(&sistema->movimientos, presupuesto->idUsuario,
                                            presupuesto->codigoCategoria, presupuesto->mes,
                                            presupuesto->anio);
        porcentaje = gastado * 100.0 / presupuesto->montoLimite;
        printf("%-4d %-7d %-16.16s %02d/%04d  %12.2f %12.2f %5.1f%%  %-18s %s\n",
               presupuesto->id, presupuesto->idUsuario,
               nombreCategoria(&sistema->categorias, presupuesto->codigoCategoria),
               presupuesto->mes, presupuesto->anio, presupuesto->montoLimite, gastado, porcentaje,
               textoNivelPresupuesto(calcularNivelPresupuesto(gastado, presupuesto->montoLimite)),
               textoEstado(presupuesto->estado));
        encontrados++;
    }
    if (encontrados == 0) {
        mostrarAdvertencia("No hay presupuestos registrados.");
    }
}

/* ---------------------------------------------------------------------------
 * Reportes
 * ------------------------------------------------------------------------- */

void reporteUsuariosRegistrados(const Sistema *sistema)
{
    int activos = 0;
    int i;

    mostrarTitulo("USUARIOS REGISTRADOS");
    listarUsuarios(&sistema->usuarios);
    for (i = 0; i < sistema->usuarios.cantidad; i++) {
        if (sistema->usuarios.elementos[i].estado == ESTADO_ACTIVO) {
            activos++;
        }
    }
    if (sistema->usuarios.cantidad > 0) {
        printf("Activos: %d | Inactivos: %d\n", activos, sistema->usuarios.cantidad - activos);
    }
}

void reporteHistorialUsuario(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    int posiciones[MAX_MOVIMIENTOS];
    int cantidad = 0;
    double saldoAcumulado = 0;
    int i;

    mostrarTitulo("HISTORIAL DE MOVIMIENTOS");
    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].idUsuario == idUsuario) {
            posiciones[cantidad++] = i;
        }
    }
    if (cantidad == 0) {
        mostrarAdvertencia("El usuario no tiene movimientos registrados.");
        return;
    }
    ordenarMovimientosPorFecha(lista, posiciones, cantidad);

    mostrarEncabezadoMovimientos();
    for (i = 0; i < cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[posiciones[i]];
        mostrarMovimiento(movimiento, &sistema->categorias);
        if (movimiento->estado == MOV_CONFIRMADO) {
            saldoAcumulado += esMovimientoEntrada(movimiento->tipo) ? movimiento->importe
                                                                    : -movimiento->importe;
        }
    }
    printf("\nMovimientos: %d | Saldo resultante: $ %.2f\n", cantidad, saldoAcumulado);
}

void reporteResumenMensual(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double ingresos = 0, gastos = 0, recibidas = 0, enviadas = 0;
    double gastoPorCategoria[MAX_CATEGORIAS] = {0};
    int presupuestosExcedidos = 0;
    int mayor = -1;
    int mes;
    int anio;
    int i;

    mostrarTitulo("RESUMEN MENSUAL");
    leerPeriodo(&mes, &anio);

    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        if (movimiento->idUsuario != idUsuario || movimiento->estado != MOV_CONFIRMADO ||
            !fechaEnPeriodo(movimiento->fecha, mes, anio)) {
            continue;
        }
        switch (movimiento->tipo) {
            case MOV_INGRESO: ingresos += movimiento->importe; break;
            case MOV_TRANSFERENCIA_RECIBIDA: recibidas += movimiento->importe; break;
            case MOV_TRANSFERENCIA_ENVIADA: enviadas += movimiento->importe; break;
            case MOV_GASTO: {
                int posicion = buscarCategoriaPorCodigo(&sistema->categorias,
                                                        movimiento->codigoCategoria);
                gastos += movimiento->importe;
                if (posicion != -1) {
                    gastoPorCategoria[posicion] += movimiento->importe;
                }
                break;
            }
        }
    }

    for (i = 0; i < sistema->categorias.cantidad; i++) {
        if (gastoPorCategoria[i] > 0 && (mayor == -1 || gastoPorCategoria[i] > gastoPorCategoria[mayor])) {
            mayor = i;
        }
    }
    for (i = 0; i < sistema->presupuestos.cantidad; i++) {
        const Presupuesto *presupuesto = &sistema->presupuestos.elementos[i];
        if (presupuesto->idUsuario == idUsuario && presupuesto->estado == ESTADO_ACTIVO &&
            presupuesto->mes == mes && presupuesto->anio == anio) {
            double gastado = calcularGastoCategoriaMes(lista, idUsuario, presupuesto->codigoCategoria,
                                                       mes, anio);
            if (calcularNivelPresupuesto(gastado, presupuesto->montoLimite) == NIVEL_EXCEDIDO) {
                presupuestosExcedidos++;
            }
        }
    }

    printf("\nPeríodo: %02d/%04d\n\n", mes, anio);
    printf("Ingresos totales:          $ %12.2f\n", ingresos);
    printf("Transferencias recibidas:  $ %12.2f\n", recibidas);
    printf("Gastos totales:            $ %12.2f\n", gastos);
    printf("Transferencias enviadas:   $ %12.2f\n", enviadas);
    printf("Ahorro del período:        $ %12.2f\n", (ingresos + recibidas) - (gastos + enviadas));
    printf("Presupuestos excedidos:    %d\n\n", presupuestosExcedidos);
    if (mayor == -1) {
        printf("Categoría con mayor gasto: (sin gastos en el período)\n");
    } else {
        printf("Categoría con mayor gasto: %s ($ %.2f)\n", sistema->categorias.elementos[mayor].nombre,
               gastoPorCategoria[mayor]);
    }
}

void reporteGastosPorCategoria(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double totales[MAX_CATEGORIAS] = {0};
    int cantidades[MAX_CATEGORIAS] = {0};
    int posiciones[MAX_CATEGORIAS];
    int usadas = 0;
    double totalGeneral = 0;
    int i;

    mostrarTitulo("GASTOS POR CATEGORÍA");
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        int posicion;
        if (movimiento->idUsuario != idUsuario || movimiento->tipo != MOV_GASTO ||
            movimiento->estado != MOV_CONFIRMADO) {
            continue;
        }
        posicion = buscarCategoriaPorCodigo(&sistema->categorias, movimiento->codigoCategoria);
        if (posicion != -1) {
            totales[posicion] += movimiento->importe;
            cantidades[posicion]++;
            totalGeneral += movimiento->importe;
        }
    }
    for (i = 0; i < sistema->categorias.cantidad; i++) {
        if (cantidades[i] > 0) {
            posiciones[usadas++] = i;
        }
    }
    if (usadas == 0) {
        mostrarAdvertencia("El usuario no registra gastos.");
        return;
    }
    ordenarPorValorDescendente(posiciones, totales, usadas);

    printf("%-20s %10s %14s %8s\n", "CATEGORÍA", "CANTIDAD", "TOTAL", "%");
    mostrarLineaSimple();
    for (i = 0; i < usadas; i++) {
        int posicion = posiciones[i];
        printf("%-20s %10d %14.2f %7.1f%%\n", sistema->categorias.elementos[posicion].nombre,
               cantidades[posicion], totales[posicion], totales[posicion] * 100.0 / totalGeneral);
    }
    mostrarLineaSimple();
    printf("%-20s %10s %14.2f\n", "TOTAL", "", totalGeneral);
}

void reporteCategoriaMayorGasto(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double totales[MAX_CATEGORIAS] = {0};
    Fecha desde;
    Fecha hasta;
    char textoDesde[LARGO_TEXTO_FECHA];
    char textoHasta[LARGO_TEXTO_FECHA];
    int mayor = -1;
    int i;

    mostrarTitulo("CATEGORÍA CON MAYOR GASTO");
    leerRangoFechas(&desde, &hasta);

    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        int posicion;
        if (!perteneceAlUsuario(movimiento->idUsuario, idUsuario) ||
            movimiento->tipo != MOV_GASTO || movimiento->estado != MOV_CONFIRMADO ||
            !fechaEnRango(movimiento->fecha, desde, hasta)) {
            continue;
        }
        posicion = buscarCategoriaPorCodigo(&sistema->categorias, movimiento->codigoCategoria);
        if (posicion != -1) {
            totales[posicion] += movimiento->importe;
        }
    }
    for (i = 0; i < sistema->categorias.cantidad; i++) {
        if (totales[i] > 0 && (mayor == -1 || totales[i] > totales[mayor])) {
            mayor = i;
        }
    }

    fechaATexto(desde, textoDesde);
    fechaATexto(hasta, textoHasta);
    printf("\nPeríodo: %s al %s\n", textoDesde, textoHasta);
    if (mayor == -1) {
        mostrarAdvertencia("No hay gastos registrados en el período.");
    } else {
        printf("Categoría con mayor gasto: %s\n", sistema->categorias.elementos[mayor].nombre);
        printf("Importe gastado:           $ %.2f\n", totales[mayor]);
    }
}

void reportePresupuestosAlcanzados(const Sistema *sistema, int idUsuario)
{
    const ListaPresupuestos *lista = &sistema->presupuestos;
    int encontrados = 0;
    int i;

    mostrarTitulo("PRESUPUESTOS ALCANZADOS O EXCEDIDOS");
    printf("%-7s %-16s %-8s %12s %12s %12s  %s\n", "USUARIO", "CATEGORÍA", "PERÍODO", "LÍMITE",
           "GASTADO", "DIFERENCIA", "NIVEL");
    printf("-------------------------------------------------------------------------------------\n");
    for (i = 0; i < lista->cantidad; i++) {
        const Presupuesto *presupuesto = &lista->elementos[i];
        double gastado;
        int nivel;

        if (!perteneceAlUsuario(presupuesto->idUsuario, idUsuario) ||
            presupuesto->estado != ESTADO_ACTIVO) {
            continue;
        }
        gastado = calcularGastoCategoriaMes(&sistema->movimientos, presupuesto->idUsuario,
                                            presupuesto->codigoCategoria, presupuesto->mes,
                                            presupuesto->anio);
        nivel = calcularNivelPresupuesto(gastado, presupuesto->montoLimite);
        if (nivel == NIVEL_ALCANZADO || nivel == NIVEL_EXCEDIDO) {
            printf("%-7d %-16.16s %02d/%04d  %12.2f %12.2f %12.2f  %s\n", presupuesto->idUsuario,
                   nombreCategoria(&sistema->categorias, presupuesto->codigoCategoria),
                   presupuesto->mes, presupuesto->anio, presupuesto->montoLimite, gastado,
                   gastado - presupuesto->montoLimite, textoNivelPresupuesto(nivel));
            encontrados++;
        }
    }
    if (encontrados == 0) {
        mostrarExito("No hay presupuestos alcanzados ni excedidos.");
    }
}

void reporteRankingMovimientos(const Sistema *sistema)
{
    const ListaUsuarios *usuarios = &sistema->usuarios;
    double cantidades[MAX_USUARIOS];
    int posiciones[MAX_USUARIOS];
    int i;

    mostrarTitulo("RANKING POR CANTIDAD DE MOVIMIENTOS");
    if (usuarios->cantidad == 0) {
        mostrarAdvertencia("No hay usuarios registrados.");
        return;
    }
    for (i = 0; i < usuarios->cantidad; i++) {
        posiciones[i] = i;
        cantidades[i] = contarMovimientosUsuario(&sistema->movimientos, usuarios->elementos[i].id);
    }
    ordenarPorValorDescendente(posiciones, cantidades, usuarios->cantidad);

    printf("%-6s %-4s %-28s %-9s %12s\n", "PUESTO", "ID", "CORREO", "ESTADO", "MOVIMIENTOS");
    mostrarLineaSimple();
    for (i = 0; i < usuarios->cantidad; i++) {
        const Usuario *usuario = &usuarios->elementos[posiciones[i]];
        printf("%-6d %-4d %-28.28s %-9s %12d\n", i + 1, usuario->id, usuario->correo,
               textoEstado(usuario->estado), (int) cantidades[posiciones[i]]);
    }
}

void reporteRankingSaldo(const Sistema *sistema)
{
    const ListaUsuarios *usuarios = &sistema->usuarios;
    double saldos[MAX_USUARIOS];
    int posiciones[MAX_USUARIOS];
    int i;

    mostrarTitulo("RANKING POR SALDO DISPONIBLE");
    if (usuarios->cantidad == 0) {
        mostrarAdvertencia("No hay usuarios registrados.");
        return;
    }
    for (i = 0; i < usuarios->cantidad; i++) {
        posiciones[i] = i;
        saldos[i] = calcularSaldo(&sistema->movimientos, usuarios->elementos[i].id);
    }
    ordenarPorValorDescendente(posiciones, saldos, usuarios->cantidad);

    printf("%-6s %-4s %-28s %-9s %14s\n", "PUESTO", "ID", "CORREO", "ESTADO", "SALDO");
    mostrarLineaSimple();
    for (i = 0; i < usuarios->cantidad; i++) {
        const Usuario *usuario = &usuarios->elementos[posiciones[i]];
        printf("%-6d %-4d %-28.28s %-9s %14.2f\n", i + 1, usuario->id, usuario->correo,
               textoEstado(usuario->estado), saldos[posiciones[i]]);
    }
}

void reporteTransferencias(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double totalEnviado = 0;
    double totalRecibido = 0;
    int encontradas = 0;
    int i;

    mostrarTitulo("TRANSFERENCIAS ENVIADAS Y RECIBIDAS");
    printf("%-5s %-10s  %-9s %-28s %12s  %s\n", "ID", "FECHA", "SENTIDO", "CONTRAPARTE",
           "IMPORTE", "DESCRIPCIÓN");
    printf("-------------------------------------------------------------------------------------\n");
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        int posicionRelacionado;
        int idContraparte = 0;
        char fecha[LARGO_TEXTO_FECHA];

        if (movimiento->idUsuario != idUsuario ||
            (movimiento->tipo != MOV_TRANSFERENCIA_ENVIADA &&
             movimiento->tipo != MOV_TRANSFERENCIA_RECIBIDA)) {
            continue;
        }
        posicionRelacionado = buscarMovimientoPorId(lista, movimiento->idMovimientoRelacionado);
        if (posicionRelacionado != -1) {
            idContraparte = lista->elementos[posicionRelacionado].idUsuario;
        }
        fechaATexto(movimiento->fecha, fecha);
        printf("%-5d %-10s  %-9s %-28.28s %12.2f  %.25s\n", movimiento->id, fecha,
               movimiento->tipo == MOV_TRANSFERENCIA_ENVIADA ? "ENVIADA" : "RECIBIDA",
               correoDeUsuario(sistema, idContraparte), movimiento->importe,
               movimiento->descripcion);
        if (movimiento->tipo == MOV_TRANSFERENCIA_ENVIADA) {
            totalEnviado += movimiento->importe;
        } else {
            totalRecibido += movimiento->importe;
        }
        encontradas++;
    }
    if (encontradas == 0) {
        mostrarAdvertencia("No hay transferencias registradas.");
        return;
    }
    printf("\nTotal enviado:  $ %.2f\n", totalEnviado);
    printf("Total recibido: $ %.2f\n", totalRecibido);
}

void reporteMesMayorGasto(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    int claves[MAX_PERIODOS];      /* anio * 12 + (mes - 1) */
    double totales[MAX_PERIODOS];
    int periodos = 0;
    int mayor = -1;
    int i;
    int j;

    mostrarTitulo("MES CON MAYOR NIVEL DE GASTO");
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        int clave;
        if (movimiento->idUsuario != idUsuario || movimiento->tipo != MOV_GASTO ||
            movimiento->estado != MOV_CONFIRMADO) {
            continue;
        }
        clave = movimiento->fecha.anio * 12 + (movimiento->fecha.mes - 1);
        for (j = 0; j < periodos && claves[j] != clave; j++) {
        }
        if (j == periodos) {
            if (periodos == MAX_PERIODOS) {
                continue;
            }
            claves[periodos] = clave;
            totales[periodos] = 0;
            periodos++;
        }
        totales[j] += movimiento->importe;
    }
    if (periodos == 0) {
        mostrarAdvertencia("El usuario no registra gastos.");
        return;
    }

    printf("%-20s %14s\n", "MES", "TOTAL GASTADO");
    mostrarLineaSimple();
    for (i = 0; i < periodos; i++) {
        printf("%-10s %04d      %14.2f\n", nombresMeses[claves[i] % 12], claves[i] / 12, totales[i]);
        if (mayor == -1 || totales[i] > totales[mayor]) {
            mayor = i;
        }
    }
    mostrarLineaSimple();
    printf("Mes con mayor gasto: %s %04d ($ %.2f)\n", nombresMeses[claves[mayor] % 12],
           claves[mayor] / 12, totales[mayor]);
}

void reporteCategoriasMasUtilizadas(const Sistema *sistema)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double usos[MAX_CATEGORIAS] = {0};
    double importes[MAX_CATEGORIAS] = {0};
    int posiciones[MAX_CATEGORIAS];
    int i;

    mostrarTitulo("CATEGORÍAS MÁS UTILIZADAS");
    if (sistema->categorias.cantidad == 0) {
        mostrarAdvertencia("No hay categorías registradas.");
        return;
    }
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        int posicion;
        if (movimiento->estado != MOV_CONFIRMADO || movimiento->codigoCategoria == SIN_CATEGORIA) {
            continue;
        }
        posicion = buscarCategoriaPorCodigo(&sistema->categorias, movimiento->codigoCategoria);
        if (posicion != -1) {
            usos[posicion]++;
            importes[posicion] += movimiento->importe;
        }
    }
    for (i = 0; i < sistema->categorias.cantidad; i++) {
        posiciones[i] = i;
    }
    ordenarPorValorDescendente(posiciones, usos, sistema->categorias.cantidad);

    printf("%-6s %-20s %-8s %12s %14s\n", "PUESTO", "CATEGORÍA", "TIPO", "MOVIMIENTOS", "IMPORTE");
    mostrarLineaSimple();
    for (i = 0; i < sistema->categorias.cantidad; i++) {
        int posicion = posiciones[i];
        printf("%-6d %-20s %-8s %12d %14.2f\n", i + 1, sistema->categorias.elementos[posicion].nombre,
               textoTipoCategoria(sistema->categorias.elementos[posicion].tipoAdmitido),
               (int) usos[posicion], importes[posicion]);
    }
}
