/*
 * main.c
 * FINANSYS - Billetera virtual y gestión de gastos personales.
 * Trabajo Práctico Integrador - Programación de Computadoras (Lenguaje C).
 *
 * El main solo carga los datos y controla el menú principal; la lógica está
 * distribuida en las librerías del proyecto.
 */
#include <stdio.h>
#include "sistema.h"
#include "archivos.h"
#include "consola.h"
#include "menu_usuario.h"
#include "menu_admin.h"

/* Se declara static para que el arreglo grande no ocupe la pila. */
static Sistema sistema;

static void prepararDatos(void)
{
    inicializarSistema(&sistema);
    if (!cargarTodo(&sistema)) {
        /* Primera ejecución: no hay archivos guardados. */
        cargarDatosDePrueba(&sistema);
        if (guardarTodo(&sistema)) {
            mostrarAdvertencia("Primera ejecución: se cargaron datos de prueba.");
        }
        pausar();
    }
}

int main(void)
{
    int opcion;
    int salir = 0;

    configurarConsola();
    prepararDatos();

    do {
        limpiarPantalla();
        mostrarTitulo("FINANSYS - BILLETERA VIRTUAL");
        printf("  1. Ingresar como Usuario\n");
        printf("  2. Ingresar como Administrador\n");
        printf("  3. Salir del sistema\n");
        opcion = leerOpcion(3);

        switch (opcion) {
            case 1:
                accederComoUsuario(&sistema);
                break;
            case 2:
                accederComoAdministrador(&sistema);
                break;
            case 3:
                salir = leerConfirmacion("¿Está seguro de que desea salir?");
                break;
        }
    } while (!salir);

    guardarTodo(&sistema);
    printf("\nDatos guardados. ¡Hasta luego!\n");
    return 0;
}
