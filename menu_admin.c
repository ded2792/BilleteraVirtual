/*
 * menu_admin.c
 * Navegación y operaciones del perfil Administrador.
 */
#include <stdio.h>
#include <string.h>
#include "menu_admin.h"
#include "menu_usuario.h"
#include "consola.h"
#include "archivos.h"
#include "reportes.h"

static int iniciarSesionAdministrador(void)
{
    char usuario[LARGO_LINEA];
    char contrasenia[LARGO_LINEA];

    do {
        limpiarPantalla();
        mostrarTitulo("INICIO DE SESIÓN - ADMINISTRADOR");
        leerTexto("Usuario: ", usuario, LARGO_LINEA, 0);
        leerContrasenia("Contraseña: ", contrasenia, LARGO_LINEA);
        printf("\nValidando credenciales...\n");

        if (strcmp(usuario, ADMIN_USUARIO) == 0 && strcmp(contrasenia, ADMIN_CONTRASENIA) == 0) {
            mostrarExito("Acceso correcto.");
            pausar();
            return 1;
        }
        mostrarError("El usuario o la contraseña no son válidos.");
        printf("\n  1. Intentar nuevamente\n");
        printf("  2. Volver al menú principal\n");
    } while (leerOpcion(2) == 1);
    return 0;
}

static void menuGestionUsuarios(Sistema *sistema)
{
    int opcion;
    int huboCambios;

    do {
        limpiarPantalla();
        mostrarTitulo("GESTIÓN DE USUARIOS");
        printf("  1. Alta de usuario\n");
        printf("  2. Baja lógica de usuario\n");
        printf("  3. Modificación de usuario\n");
        printf("  4. Consulta de usuarios\n");
        printf("  5. Reactivar usuario\n");
        printf("  6. Volver al menú del Administrador\n");
        opcion = leerOpcion(6);
        if (opcion == 6) {
            break;
        }

        limpiarPantalla();
        huboCambios = 0;
        switch (opcion) {
            case 1: huboCambios = altaUsuario(&sistema->usuarios); break;
            case 2: huboCambios = bajaUsuario(&sistema->usuarios); break;
            case 3: huboCambios = modificarUsuario(&sistema->usuarios); break;
            case 4:
                mostrarTitulo("CONSULTA DE USUARIOS");
                listarUsuarios(&sistema->usuarios);
                break;
            case 5: huboCambios = reactivarUsuario(&sistema->usuarios); break;
        }
        if (huboCambios) {
            guardarUsuarios(&sistema->usuarios);
        }
        pausar();
    } while (1);
}

static void menuGestionCategorias(Sistema *sistema)
{
    int opcion;
    int huboCambios;

    do {
        limpiarPantalla();
        mostrarTitulo("GESTIÓN DE CATEGORÍAS");
        printf("  1. Alta de categoría\n");
        printf("  2. Baja lógica de categoría\n");
        printf("  3. Modificación de categoría\n");
        printf("  4. Consulta de categorías\n");
        printf("  5. Reactivar categoría\n");
        printf("  6. Volver al menú del Administrador\n");
        opcion = leerOpcion(6);
        if (opcion == 6) {
            break;
        }

        limpiarPantalla();
        huboCambios = 0;
        switch (opcion) {
            case 1: huboCambios = altaCategoria(&sistema->categorias); break;
            case 2: huboCambios = bajaCategoria(&sistema->categorias); break;
            case 3: huboCambios = modificarCategoria(&sistema->categorias); break;
            case 4:
                mostrarTitulo("CONSULTA DE CATEGORÍAS");
                listarCategorias(&sistema->categorias);
                break;
            case 5: huboCambios = reactivarCategoria(&sistema->categorias); break;
        }
        if (huboCambios) {
            guardarCategorias(&sistema->categorias);
        }
        pausar();
    } while (1);
}

static void menuConsultasGenerales(const Sistema *sistema)
{
    int opcion;
    int posicion;

    do {
        limpiarPantalla();
        mostrarTitulo("CONSULTAR MOVIMIENTOS Y PRESUPUESTOS");
        printf("  1. Todos los movimientos\n");
        printf("  2. Movimientos de un usuario\n");
        printf("  3. Todos los presupuestos\n");
        printf("  4. Volver al menú del Administrador\n");
        opcion = leerOpcion(4);
        if (opcion == 4) {
            break;
        }

        limpiarPantalla();
        switch (opcion) {
            case 1:
                mostrarTitulo("MOVIMIENTOS DEL SISTEMA");
                listarMovimientos(sistema, TODOS_LOS_USUARIOS);
                break;
            case 2:
                mostrarTitulo("MOVIMIENTOS DE UN USUARIO");
                posicion = seleccionarUsuario(&sistema->usuarios);
                if (posicion != -1) {
                    const Usuario *usuario = &sistema->usuarios.elementos[posicion];
                    printf("\nUsuario: %s %s | Saldo: $ %.2f\n\n", usuario->nombre, usuario->apellido,
                           calcularSaldo(&sistema->movimientos, usuario->id));
                    listarMovimientos(sistema, usuario->id);
                }
                break;
            case 3:
                mostrarTitulo("PRESUPUESTOS DEL SISTEMA");
                listarPresupuestos(sistema, TODOS_LOS_USUARIOS);
                break;
        }
        pausar();
    } while (1);
}

static void menuReportesGenerales(const Sistema *sistema)
{
    int opcion;
    int posicion;

    do {
        limpiarPantalla();
        mostrarTitulo("REPORTES GENERALES");
        printf("  1. Usuarios registrados\n");
        printf("  2. Usuarios con mayor saldo\n");
        printf("  3. Usuarios con más movimientos\n");
        printf("  4. Categorías más utilizadas\n");
        printf("  5. Categoría con mayor gasto en un período\n");
        printf("  6. Presupuestos alcanzados o excedidos\n");
        printf("  7. Reportes de un usuario determinado\n");
        printf("  8. Volver al menú del Administrador\n");
        opcion = leerOpcion(8);
        if (opcion == 8) {
            break;
        }

        limpiarPantalla();
        switch (opcion) {
            case 1: reporteUsuariosRegistrados(sistema); break;
            case 2: reporteRankingSaldo(sistema); break;
            case 3: reporteRankingMovimientos(sistema); break;
            case 4: reporteCategoriasMasUtilizadas(sistema); break;
            case 5: reporteCategoriaMayorGasto(sistema, TODOS_LOS_USUARIOS); break;
            case 6: reportePresupuestosAlcanzados(sistema, TODOS_LOS_USUARIOS); break;
            case 7:
                mostrarTitulo("REPORTES DE UN USUARIO");
                posicion = seleccionarUsuario(&sistema->usuarios);
                if (posicion != -1) {
                    menuReportesDeUsuario(sistema, sistema->usuarios.elementos[posicion].id);
                    continue;   /* el submenú ya pausó antes de volver */
                }
                break;
        }
        pausar();
    } while (1);
}

void accederComoAdministrador(Sistema *sistema)
{
    int opcion;

    if (!iniciarSesionAdministrador()) {
        return;
    }

    do {
        limpiarPantalla();
        mostrarTitulo("FINANSYS - ADMINISTRADOR");
        printf("  1. Gestión de usuarios\n");
        printf("  2. Gestión de categorías\n");
        printf("  3. Consultar movimientos y presupuestos\n");
        printf("  4. Ver reportes generales\n");
        printf("  5. Cerrar sesión\n");
        opcion = leerOpcion(5);

        switch (opcion) {
            case 1: menuGestionUsuarios(sistema); break;
            case 2: menuGestionCategorias(sistema); break;
            case 3: menuConsultasGenerales(sistema); break;
            case 4: menuReportesGenerales(sistema); break;
            case 5: mostrarExito("Sesión cerrada."); pausar(); break;
        }
    } while (opcion != 5);
}
