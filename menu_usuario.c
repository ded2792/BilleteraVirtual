/*
 * menu_usuario.c
 * Navegación y operaciones del perfil Usuario. Toda la navegación se controla
 * con ciclos (sin llamadas recursivas entre menús).
 */
#include <stdio.h>
#include "menu_usuario.h"
#include "consola.h"
#include "archivos.h"
#include "reportes.h"

/* Filtros posibles para la consulta de movimientos. */
typedef struct {
    int tipo;               /* 0 = todos */
    int codigoCategoria;    /* -1 = todas */
    int usarRango;
    Fecha desde;
    Fecha hasta;
} FiltroMovimientos;

/* ---------------------------------------------------------------------------
 * Auxiliares
 * ------------------------------------------------------------------------- */

static Usuario *obtenerUsuario(Sistema *sistema, int idUsuario)
{
    int posicion = buscarUsuarioPorId(&sistema->usuarios, idUsuario);

    return posicion == -1 ? NULL : &sistema->usuarios.elementos[posicion];
}

/* Regla: un usuario inactivo no puede operar. */
static int verificarUsuarioActivo(Sistema *sistema, int idUsuario)
{
    Usuario *usuario = obtenerUsuario(sistema, idUsuario);

    if (usuario == NULL || usuario->estado != ESTADO_ACTIVO) {
        mostrarError("El usuario está inactivo y no puede realizar operaciones.");
        return 0;
    }
    return 1;
}

/* Lee la fecha de un movimiento: válida y no futura. */
static Fecha leerFechaMovimiento(void)
{
    Fecha fecha;

    do {
        fecha = leerFecha("Fecha (dd/mm/aaaa, ENTER = hoy): ", 1);
        if (!esFechaFutura(fecha)) {
            return fecha;
        }
        mostrarError("No se permiten fechas futuras en los movimientos.");
    } while (1);
}

static void guardarMovimientosConAviso(const Sistema *sistema)
{
    if (!guardarMovimientos(&sistema->movimientos)) {
        mostrarAdvertencia("La operación quedó registrada en memoria, pero no se pudo guardar en disco.");
    }
}

/*
 * Si existe un presupuesto activo para la categoría y el mes del gasto, informa
 * cómo quedaría luego de registrar el importe indicado.
 */
static void advertirPresupuesto(const Sistema *sistema, int idUsuario, int codigoCategoria,
                                Fecha fecha, double importe)
{
    int posicion = buscarPresupuesto(&sistema->presupuestos, idUsuario, codigoCategoria,
                                     fecha.mes, fecha.anio);
    const Presupuesto *presupuesto;
    double gastado;
    int nivel;
    char mensaje[200];

    if (posicion == -1 || sistema->presupuestos.elementos[posicion].estado != ESTADO_ACTIVO) {
        return;
    }
    presupuesto = &sistema->presupuestos.elementos[posicion];
    gastado = calcularGastoCategoriaMes(&sistema->movimientos, idUsuario, codigoCategoria,
                                        fecha.mes, fecha.anio) + importe;
    nivel = calcularNivelPresupuesto(gastado, presupuesto->montoLimite);

    printf("Presupuesto %02d/%04d: límite $ %.2f | gastado con este movimiento $ %.2f\n",
           presupuesto->mes, presupuesto->anio, presupuesto->montoLimite, gastado);
    if (nivel == NIVEL_EXCEDIDO) {
        sprintf(mensaje, "Con este gasto se SUPERA el presupuesto en $ %.2f.",
                gastado - presupuesto->montoLimite);
        mostrarAdvertencia(mensaje);
    } else if (nivel == NIVEL_ALCANZADO) {
        mostrarAdvertencia("Con este gasto se ALCANZA el límite del presupuesto.");
    } else if (nivel == NIVEL_PROXIMO_LIMITE) {
        mostrarAdvertencia("Con este gasto el presupuesto queda próximo al límite.");
    }
}

/* ---------------------------------------------------------------------------
 * Registro de ingresos y gastos
 * ------------------------------------------------------------------------- */

static void registrarIngreso(Sistema *sistema, int idUsuario)
{
    double saldo = calcularSaldo(&sistema->movimientos, idUsuario);
    int codigoCategoria;
    double importe;
    Fecha fecha;
    char descripcion[LARGO_DESCRIPCION];

    mostrarTitulo("REGISTRAR INGRESO");
    if (!verificarUsuarioActivo(sistema, idUsuario)) {
        return;
    }
    codigoCategoria = seleccionarCategoria(&sistema->categorias, CATEGORIA_INGRESO);
    if (codigoCategoria == SIN_CATEGORIA) {
        return;
    }
    importe = leerImporte("Importe: $ ");
    fecha = leerFechaMovimiento();
    leerTexto("Descripción: ", descripcion, LARGO_DESCRIPCION, 0);

    printf("\nSaldo anterior:  $ %.2f\n", saldo);
    printf("Saldo posterior: $ %.2f\n\n", saldo + importe);
    if (!leerConfirmacion("¿Confirma el ingreso?")) {
        mostrarAdvertencia("Operación cancelada. No se registró el ingreso.");
        return;
    }
    if (registrarMovimiento(&sistema->movimientos, idUsuario, fecha, MOV_INGRESO, importe,
                            codigoCategoria, descripcion) == 0) {
        mostrarError("Se alcanzó la capacidad máxima de movimientos.");
        return;
    }
    guardarMovimientosConAviso(sistema);
    mostrarExito("Movimiento registrado correctamente.");
}

static void registrarGasto(Sistema *sistema, int idUsuario)
{
    double saldo = calcularSaldo(&sistema->movimientos, idUsuario);
    int codigoCategoria;
    double importe;
    Fecha fecha;
    char descripcion[LARGO_DESCRIPCION];

    mostrarTitulo("REGISTRAR GASTO");
    if (!verificarUsuarioActivo(sistema, idUsuario)) {
        return;
    }
    codigoCategoria = seleccionarCategoria(&sistema->categorias, CATEGORIA_GASTO);
    if (codigoCategoria == SIN_CATEGORIA) {
        return;
    }
    importe = leerImporte("Importe: $ ");
    if (importe > saldo + TOLERANCIA_IMPORTE) {
        printf("[ERROR] Saldo insuficiente. Saldo disponible: $ %.2f. No se registró el gasto.\n", saldo);
        return;
    }
    fecha = leerFechaMovimiento();
    leerTexto("Descripción: ", descripcion, LARGO_DESCRIPCION, 0);

    printf("\nSaldo anterior:  $ %.2f\n", saldo);
    printf("Saldo posterior: $ %.2f\n\n", saldo - importe);
    advertirPresupuesto(sistema, idUsuario, codigoCategoria, fecha, importe);

    if (!leerConfirmacion("¿Confirma el gasto?")) {
        mostrarAdvertencia("Operación cancelada. No se registró el gasto.");
        return;
    }
    if (registrarMovimiento(&sistema->movimientos, idUsuario, fecha, MOV_GASTO, importe,
                            codigoCategoria, descripcion) == 0) {
        mostrarError("Se alcanzó la capacidad máxima de movimientos.");
        return;
    }
    guardarMovimientosConAviso(sistema);
    mostrarExito("Movimiento registrado correctamente.");
}

/* ---------------------------------------------------------------------------
 * Transferencias
 * ------------------------------------------------------------------------- */

static void transferirSaldo(Sistema *sistema, int idUsuario)
{
    double saldo = calcularSaldo(&sistema->movimientos, idUsuario);
    char correo[LARGO_LINEA];
    char descripcion[LARGO_DESCRIPCION];
    int posicionDestino;
    const Usuario *destinatario;
    double importe;

    mostrarTitulo("TRANSFERIR SALDO");
    if (!verificarUsuarioActivo(sistema, idUsuario)) {
        return;
    }
    printf("Saldo disponible: $ %.2f\n\n", saldo);
    if (saldo < 0.01) {
        mostrarError("No tiene saldo disponible para transferir.");
        return;
    }

    leerTexto("Correo del destinatario: ", correo, LARGO_LINEA, 0);
    posicionDestino = buscarUsuarioPorCorreo(&sistema->usuarios, correo);
    if (posicionDestino == -1) {
        mostrarError("No existe un usuario con ese correo electrónico.");
        return;
    }
    destinatario = &sistema->usuarios.elementos[posicionDestino];
    if (destinatario->id == idUsuario) {
        mostrarError("No se permiten transferencias a la misma cuenta.");
        return;
    }
    if (destinatario->estado != ESTADO_ACTIVO) {
        mostrarError("El destinatario no se encuentra activo.");
        return;
    }

    importe = leerImporte("Importe a transferir: $ ");
    if (importe > saldo + TOLERANCIA_IMPORTE) {
        mostrarError("El importe supera el saldo disponible. No se realizó la transferencia.");
        return;
    }
    leerTexto("Descripción: ", descripcion, LARGO_DESCRIPCION, 0);

    printf("\nDestinatario: %s %s (%s)\n", destinatario->nombre, destinatario->apellido,
           destinatario->correo);
    printf("Importe:      $ %.2f\n\n", importe);
    if (!leerConfirmacion("¿Confirma la transferencia?")) {
        mostrarAdvertencia("Operación cancelada. No se realizó la transferencia.");
        return;
    }
    if (!registrarTransferencia(&sistema->movimientos, idUsuario, destinatario->id, fechaActual(),
                                importe, descripcion)) {
        mostrarError("No se pudo completar la transferencia. No se registró ningún movimiento.");
        return;
    }
    guardarMovimientosConAviso(sistema);
    mostrarExito("Transferencia realizada correctamente.");
    printf("Nuevo saldo: $ %.2f\n", calcularSaldo(&sistema->movimientos, idUsuario));
}

/* ---------------------------------------------------------------------------
 * Consulta de movimientos
 * ------------------------------------------------------------------------- */

static int cumpleFiltro(const Movimiento *movimiento, const FiltroMovimientos *filtro)
{
    if (filtro->tipo != 0 && movimiento->tipo != filtro->tipo) {
        return 0;
    }
    if (filtro->codigoCategoria != -1 && movimiento->codigoCategoria != filtro->codigoCategoria) {
        return 0;
    }
    if (filtro->usarRango && !fechaEnRango(movimiento->fecha, filtro->desde, filtro->hasta)) {
        return 0;
    }
    return 1;
}

static void mostrarMovimientosFiltrados(const Sistema *sistema, int idUsuario,
                                        const FiltroMovimientos *filtro)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    int encontrados = 0;
    int i;

    printf("\n");
    mostrarEncabezadoMovimientos();
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        /* Privacidad: solo se muestran los movimientos del propio usuario. */
        if (movimiento->idUsuario == idUsuario && cumpleFiltro(movimiento, filtro)) {
            mostrarMovimiento(movimiento, &sistema->categorias);
            encontrados++;
        }
    }
    printf("---------------------------------------------------------------------------------------------------\n");
    if (encontrados == 0) {
        mostrarAdvertencia("No se encontraron movimientos con ese criterio.");
    } else {
        printf("Movimientos encontrados: %d\n", encontrados);
    }
}

static FiltroMovimientos filtroVacio(void)
{
    FiltroMovimientos filtro;

    filtro.tipo = 0;
    filtro.codigoCategoria = -1;
    filtro.usarRango = 0;
    filtro.desde = fechaActual();
    filtro.hasta = fechaActual();
    return filtro;
}

static void cancelarMovimientoUsuario(Sistema *sistema, int idUsuario)
{
    FiltroMovimientos filtro = filtroVacio();
    int id;
    int posicion;
    Movimiento *movimiento;
    char motivo[150];

    mostrarTitulo("CANCELAR MOVIMIENTO");
    printf("Reglas: solo ingresos o gastos confirmados del mes en curso.\n");
    printf("La cancelación queda registrada y el movimiento no se borra.\n");
    mostrarMovimientosFiltrados(sistema, idUsuario, &filtro);

    id = leerEntero("\nID del movimiento a cancelar (0 para volver): ", 0, 1000000);
    if (id == 0) {
        return;
    }
    posicion = buscarMovimientoPorId(&sistema->movimientos, id);
    /* Privacidad: un usuario no puede operar sobre movimientos ajenos. */
    if (posicion == -1 || sistema->movimientos.elementos[posicion].idUsuario != idUsuario) {
        mostrarError("No existe un movimiento con ese ID en su billetera.");
        return;
    }
    movimiento = &sistema->movimientos.elementos[posicion];
    if (!puedeCancelarMovimiento(&sistema->movimientos, movimiento, motivo, sizeof(motivo))) {
        mostrarError(motivo);
        return;
    }
    if (!leerConfirmacion("¿Confirma la cancelación del movimiento?")) {
        mostrarAdvertencia("Operación cancelada.");
        return;
    }
    cancelarMovimiento(movimiento);
    guardarMovimientosConAviso(sistema);
    mostrarExito("Movimiento cancelado. El saldo fue recalculado.");
    printf("Saldo actual: $ %.2f\n", calcularSaldo(&sistema->movimientos, idUsuario));
}

static void menuConsultaMovimientos(Sistema *sistema, int idUsuario)
{
    int opcion;

    do {
        FiltroMovimientos filtro = filtroVacio();

        limpiarPantalla();
        mostrarTitulo("CONSULTA DE MOVIMIENTOS");
        printf("  1. Ver todos los movimientos\n");
        printf("  2. Filtrar por fecha\n");
        printf("  3. Filtrar por categoría\n");
        printf("  4. Filtrar por tipo\n");
        printf("  5. Cancelar un movimiento\n");
        printf("  6. Volver al menú del Usuario\n");
        opcion = leerOpcion(6);

        switch (opcion) {
            case 1:
                mostrarMovimientosFiltrados(sistema, idUsuario, &filtro);
                break;
            case 2:
                do {
                    filtro.desde = leerFecha("Fecha desde (dd/mm/aaaa): ", 0);
                    filtro.hasta = leerFecha("Fecha hasta (dd/mm/aaaa, ENTER = hoy): ", 1);
                    if (compararFechas(filtro.desde, filtro.hasta) > 0) {
                        mostrarError("La fecha desde no puede ser posterior a la fecha hasta.");
                    }
                } while (compararFechas(filtro.desde, filtro.hasta) > 0);
                filtro.usarRango = 1;
                mostrarMovimientosFiltrados(sistema, idUsuario, &filtro);
                break;
            case 3:
                listarCategorias(&sistema->categorias);
                printf("  0. Sin categoría (transferencias)\n");
                filtro.codigoCategoria = leerEntero("Código de categoría: ", 0, 1000000);
                mostrarMovimientosFiltrados(sistema, idUsuario, &filtro);
                break;
            case 4:
                printf("  1. Ingreso\n  2. Gasto\n  3. Transferencia enviada\n  4. Transferencia recibida\n");
                filtro.tipo = leerEntero("Tipo: ", 1, 4);
                mostrarMovimientosFiltrados(sistema, idUsuario, &filtro);
                break;
            case 5:
                cancelarMovimientoUsuario(sistema, idUsuario);
                break;
        }
        if (opcion != 6) {
            pausar();
        }
    } while (opcion != 6);
}

/* ---------------------------------------------------------------------------
 * Presupuestos
 * ------------------------------------------------------------------------- */

static void crearPresupuesto(Sistema *sistema, int idUsuario)
{
    Presupuesto nuevo;

    mostrarTitulo("CREAR PRESUPUESTO");
    if (!verificarUsuarioActivo(sistema, idUsuario)) {
        return;
    }
    if (sistema->presupuestos.cantidad >= MAX_PRESUPUESTOS) {
        mostrarError("Se alcanzó la cantidad máxima de presupuestos.");
        return;
    }
    nuevo.codigoCategoria = seleccionarCategoria(&sistema->categorias, CATEGORIA_GASTO);
    if (nuevo.codigoCategoria == SIN_CATEGORIA) {
        return;
    }
    printf("Período del presupuesto\n");
    leerPeriodo(&nuevo.mes, &nuevo.anio);
    if (!esPeriodoValido(nuevo.mes, nuevo.anio) || esPeriodoPasado(nuevo.mes, nuevo.anio)) {
        mostrarError("Período inválido: no se pueden definir presupuestos para meses anteriores al actual.");
        return;
    }
    if (buscarPresupuesto(&sistema->presupuestos, idUsuario, nuevo.codigoCategoria,
                          nuevo.mes, nuevo.anio) != -1) {
        mostrarError("Ya existe un presupuesto para esa categoría y período. Use la opción Modificar.");
        return;
    }
    nuevo.montoLimite = leerImporte("Monto límite: $ ");
    nuevo.id = generarIdPresupuesto(&sistema->presupuestos);
    nuevo.idUsuario = idUsuario;
    nuevo.estado = ESTADO_ACTIVO;

    if (!leerConfirmacion("¿Confirma el presupuesto?")) {
        mostrarAdvertencia("Operación cancelada.");
        return;
    }
    agregarPresupuesto(&sistema->presupuestos, nuevo);
    guardarPresupuestos(&sistema->presupuestos);
    mostrarExito("Presupuesto creado correctamente.");
}

static void modificarPresupuesto(Sistema *sistema, int idUsuario)
{
    int id;
    int posicion;
    int opcion;
    Presupuesto *presupuesto;

    mostrarTitulo("MODIFICAR PRESUPUESTO");
    if (!verificarUsuarioActivo(sistema, idUsuario)) {
        return;
    }
    listarPresupuestos(sistema, idUsuario);
    id = leerEntero("\nID del presupuesto a modificar (0 para volver): ", 0, 1000000);
    if (id == 0) {
        return;
    }
    posicion = buscarPresupuestoPorId(&sistema->presupuestos, id);
    if (posicion == -1 || sistema->presupuestos.elementos[posicion].idUsuario != idUsuario) {
        mostrarError("No existe un presupuesto con ese ID en su billetera.");
        return;
    }
    presupuesto = &sistema->presupuestos.elementos[posicion];

    printf("\n  1. Modificar monto límite (actual: $ %.2f)\n", presupuesto->montoLimite);
    printf("  2. %s presupuesto\n", presupuesto->estado == ESTADO_ACTIVO ? "Desactivar" : "Reactivar");
    printf("  3. Volver\n");
    opcion = leerOpcion(3);
    if (opcion == 3) {
        return;
    }
    if (opcion == 1) {
        double nuevoLimite = leerImporte("Nuevo monto límite: $ ");
        if (!leerConfirmacion("¿Confirma el cambio?")) {
            mostrarAdvertencia("Operación cancelada.");
            return;
        }
        presupuesto->montoLimite = nuevoLimite;
    } else {
        if (!leerConfirmacion("¿Confirma el cambio de estado?")) {
            mostrarAdvertencia("Operación cancelada.");
            return;
        }
        presupuesto->estado = presupuesto->estado == ESTADO_ACTIVO ? ESTADO_INACTIVO : ESTADO_ACTIVO;
    }
    guardarPresupuestos(&sistema->presupuestos);
    mostrarExito("Presupuesto modificado correctamente.");
}

static void menuPresupuestos(Sistema *sistema, int idUsuario)
{
    int opcion;

    do {
        limpiarPantalla();
        mostrarTitulo("PRESUPUESTOS MENSUALES");
        printf("  1. Crear presupuesto\n");
        printf("  2. Modificar presupuesto\n");
        printf("  3. Consultar presupuestos\n");
        printf("  4. Volver al menú del Usuario\n");
        opcion = leerOpcion(4);

        switch (opcion) {
            case 1: crearPresupuesto(sistema, idUsuario); break;
            case 2: modificarPresupuesto(sistema, idUsuario); break;
            case 3:
                mostrarTitulo("CONSULTA DE PRESUPUESTOS");
                listarPresupuestos(sistema, idUsuario);
                printf("\nNiveles: DISPONIBLE (< %.0f%%), PRÓXIMO AL LÍMITE (>= %.0f%%), "
                       "ALCANZADO (100%%), EXCEDIDO (> 100%%)\n",
                       PORCENTAJE_PROXIMO_LIMITE, PORCENTAJE_PROXIMO_LIMITE);
                break;
        }
        if (opcion != 4) {
            pausar();
        }
    } while (opcion != 4);
}

/* ---------------------------------------------------------------------------
 * Reportes y saldo
 * ------------------------------------------------------------------------- */

void menuReportesDeUsuario(const Sistema *sistema, int idUsuario)
{
    int opcion;

    do {
        limpiarPantalla();
        mostrarTitulo("REPORTES PERSONALES");
        printf("  1. Historial de movimientos (cronológico)\n");
        printf("  2. Resumen mensual\n");
        printf("  3. Gastos agrupados por categoría\n");
        printf("  4. Categoría con mayor gasto en un período\n");
        printf("  5. Presupuestos alcanzados o excedidos\n");
        printf("  6. Transferencias enviadas y recibidas\n");
        printf("  7. Mes con mayor nivel de gasto\n");
        printf("  8. Volver\n");
        opcion = leerOpcion(8);

        switch (opcion) {
            case 1: reporteHistorialUsuario(sistema, idUsuario); break;
            case 2: reporteResumenMensual(sistema, idUsuario); break;
            case 3: reporteGastosPorCategoria(sistema, idUsuario); break;
            case 4: reporteCategoriaMayorGasto(sistema, idUsuario); break;
            case 5: reportePresupuestosAlcanzados(sistema, idUsuario); break;
            case 6: reporteTransferencias(sistema, idUsuario); break;
            case 7: reporteMesMayorGasto(sistema, idUsuario); break;
        }
        if (opcion != 8) {
            pausar();
        }
    } while (opcion != 8);
}

static void consultarSaldo(const Sistema *sistema, int idUsuario)
{
    const ListaMovimientos *lista = &sistema->movimientos;
    double entradas = 0;
    double salidas = 0;
    int i;

    mostrarTitulo("CONSULTA DE SALDO");
    for (i = 0; i < lista->cantidad; i++) {
        const Movimiento *movimiento = &lista->elementos[i];
        if (movimiento->idUsuario != idUsuario || movimiento->estado != MOV_CONFIRMADO) {
            continue;
        }
        if (esMovimientoEntrada(movimiento->tipo)) {
            entradas += movimiento->importe;
        } else {
            salidas += movimiento->importe;
        }
    }
    printf("Total de entradas (ingresos y transferencias recibidas): $ %12.2f\n", entradas);
    printf("Total de salidas (gastos y transferencias enviadas):     $ %12.2f\n", salidas);
    mostrarLineaSimple();
    printf("Saldo disponible:                                        $ %12.2f\n", entradas - salidas);
    printf("(Calculado a partir de %d movimientos confirmados)\n",
           contarMovimientosUsuario(lista, idUsuario));
}

/* ---------------------------------------------------------------------------
 * Acceso y menú principal del usuario
 * ------------------------------------------------------------------------- */

/* Devuelve el ID del usuario autenticado o 0 si la persona vuelve al menú principal. */
static int iniciarSesionUsuario(const Sistema *sistema)
{
    char correo[LARGO_LINEA];
    char contrasenia[LARGO_LINEA];
    int resultado;

    do {
        limpiarPantalla();
        mostrarTitulo("INICIO DE SESIÓN");
        leerTexto("Correo electrónico: ", correo, LARGO_LINEA, 0);
        leerContrasenia("Contraseña: ", contrasenia, LARGO_LINEA);
        printf("\nValidando credenciales...\n");

        resultado = autenticarUsuario(&sistema->usuarios, correo, contrasenia);
        if (resultado >= 0) {
            mostrarExito("Acceso correcto.");
            pausar();
            return sistema->usuarios.elementos[resultado].id;
        }
        if (resultado == LOGIN_INACTIVO) {
            mostrarError("El usuario se encuentra inactivo. Comuníquese con el administrador.");
        } else {
            mostrarError("El correo electrónico o la contraseña no son válidos.");
        }
        printf("\n  1. Intentar nuevamente\n");
        printf("  2. Volver al menú principal\n");
    } while (leerOpcion(2) == 1);
    return 0;
}

void accederComoUsuario(Sistema *sistema)
{
    int idUsuario = iniciarSesionUsuario(sistema);
    int opcion;

    if (idUsuario == 0) {
        return;
    }

    do {
        const Usuario *usuario = obtenerUsuario(sistema, idUsuario);

        limpiarPantalla();
        mostrarTitulo("FINANSYS - MENÚ DE USUARIO");
        printf("Usuario: %s %s\n", usuario->nombre, usuario->apellido);
        printf("Saldo disponible: $ %.2f\n", calcularSaldo(&sistema->movimientos, idUsuario));
        mostrarLineaSimple();
        printf("  1. Registrar ingreso\n");
        printf("  2. Registrar gasto\n");
        printf("  3. Transferir saldo\n");
        printf("  4. Consultar movimientos\n");
        printf("  5. Gestionar presupuestos\n");
        printf("  6. Ver reportes personales\n");
        printf("  7. Consultar saldo\n");
        printf("  8. Cerrar sesión\n");
        opcion = leerOpcion(8);

        switch (opcion) {
            case 1: limpiarPantalla(); registrarIngreso(sistema, idUsuario); pausar(); break;
            case 2: limpiarPantalla(); registrarGasto(sistema, idUsuario); pausar(); break;
            case 3: limpiarPantalla(); transferirSaldo(sistema, idUsuario); pausar(); break;
            case 4: menuConsultaMovimientos(sistema, idUsuario); break;
            case 5: menuPresupuestos(sistema, idUsuario); break;
            case 6: menuReportesDeUsuario(sistema, idUsuario); break;
            case 7: limpiarPantalla(); consultarSaldo(sistema, idUsuario); pausar(); break;
            case 8: mostrarExito("Sesión cerrada."); pausar(); break;
        }
    } while (opcion != 8);
}
