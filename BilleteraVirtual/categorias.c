/*
 * categorias.c
 * Implementación de la librería de categorías.
 */
#include <stdio.h>
#include "categorias.h"
#include "usuarios.h"   /* ESTADO_ACTIVO / ESTADO_INACTIVO / textoEstado */
#include "consola.h"

const char *textoTipoCategoria(int tipoAdmitido)
{
    switch (tipoAdmitido) {
        case CATEGORIA_INGRESO: return "INGRESO";
        case CATEGORIA_GASTO: return "GASTO";
        default: return "AMBOS";
    }
}

int categoriaAdmite(const Categoria *categoria, int tipoPedido)
{
    return categoria->tipoAdmitido == CATEGORIA_AMBOS || categoria->tipoAdmitido == tipoPedido;
}

int buscarCategoriaPorCodigo(const ListaCategorias *lista, int codigo)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].codigo == codigo) {
            return i;
        }
    }
    return -1;
}

int buscarCategoriaPorNombre(const ListaCategorias *lista, const char *nombre)
{
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (compararSinMayusculas(lista->elementos[i].nombre, nombre) == 0) {
            return i;
        }
    }
    return -1;
}

int generarCodigoCategoria(const ListaCategorias *lista)
{
    int mayor = 0;
    int i;

    for (i = 0; i < lista->cantidad; i++) {
        if (lista->elementos[i].codigo > mayor) {
            mayor = lista->elementos[i].codigo;
        }
    }
    return mayor + 1;
}

int agregarCategoria(ListaCategorias *lista, Categoria nueva)
{
    if (lista->cantidad >= MAX_CATEGORIAS) {
        return 0;
    }
    lista->elementos[lista->cantidad] = nueva;
    lista->cantidad++;
    return 1;
}

const char *nombreCategoria(const ListaCategorias *lista, int codigo)
{
    int posicion = buscarCategoriaPorCodigo(lista, codigo);

    if (codigo == SIN_CATEGORIA || posicion == -1) {
        return "SIN CATEGORÍA";
    }
    return lista->elementos[posicion].nombre;
}

void listarCategorias(const ListaCategorias *lista)
{
    int i;

    if (lista->cantidad == 0) {
        mostrarAdvertencia("No hay categorías registradas.");
        return;
    }
    printf("%-6s %-25s %-10s %-8s\n", "CÓDIGO", "NOMBRE", "TIPO", "ESTADO");
    mostrarLineaSimple();
    for (i = 0; i < lista->cantidad; i++) {
        const Categoria *categoria = &lista->elementos[i];
        printf("%-6d %-25s %-10s %-8s\n", categoria->codigo, categoria->nombre,
               textoTipoCategoria(categoria->tipoAdmitido), textoEstado(categoria->estado));
    }
}

int seleccionarCategoria(const ListaCategorias *lista, int tipoPedido)
{
    int i;
    int codigo;
    int posicion;
    int mostradas = 0;

    printf("Categorías disponibles\n");
    for (i = 0; i < lista->cantidad; i++) {
        const Categoria *categoria = &lista->elementos[i];
        if (categoria->estado == ESTADO_ACTIVO && categoriaAdmite(categoria, tipoPedido)) {
            printf("  %d. %s\n", categoria->codigo, categoria->nombre);
            mostradas++;
        }
    }
    printf("  0. Cancelar y volver\n\n");

    if (mostradas == 0) {
        mostrarError("No hay categorías activas disponibles para esta operación.");
        return SIN_CATEGORIA;
    }

    codigo = leerEntero("Seleccione una categoría: ", 0, 1000000);
    if (codigo == 0) {
        mostrarAdvertencia("Operación cancelada.");
        return SIN_CATEGORIA;
    }
    posicion = buscarCategoriaPorCodigo(lista, codigo);
    if (posicion == -1) {
        mostrarError("La categoría no existe. Operación rechazada.");
        return SIN_CATEGORIA;
    }
    if (lista->elementos[posicion].estado != ESTADO_ACTIVO) {
        mostrarError("La categoría está inactiva. Operación rechazada.");
        return SIN_CATEGORIA;
    }
    if (!categoriaAdmite(&lista->elementos[posicion], tipoPedido)) {
        mostrarError("La categoría no admite este tipo de movimiento. Operación rechazada.");
        return SIN_CATEGORIA;
    }
    return codigo;
}

/* ---------------------------------------------------------------------------
 * ABM
 * ------------------------------------------------------------------------- */

static int leerTipoCategoria(void)
{
    printf("Tipo admitido:\n");
    printf("  1. Ingreso\n");
    printf("  2. Gasto\n");
    printf("  3. Ambos\n");
    return leerEntero("Seleccione el tipo: ", 1, 3);
}

/* Lee un nombre que no esté usado por otra categoría (codigoPropio = 0 en un alta). */
static void leerNombreCategoriaUnico(const ListaCategorias *lista, char *nombre, int codigoPropio)
{
    int posicion;

    do {
        leerTexto("Nombre de la categoría: ", nombre, LARGO_NOMBRE_CATEGORIA, 0);
        posicion = buscarCategoriaPorNombre(lista, nombre);
        if (posicion != -1 && lista->elementos[posicion].codigo != codigoPropio) {
            mostrarError("Ya existe una categoría con ese nombre.");
            continue;
        }
        return;
    } while (1);
}

/* Lista las categorías y pide un código. Devuelve la posición o -1. */
static int pedirCategoriaExistente(const ListaCategorias *lista)
{
    int codigo;
    int posicion;

    listarCategorias(lista);
    if (lista->cantidad == 0) {
        return -1;
    }
    codigo = leerEntero("\nIngrese el código de la categoría (0 para volver): ", 0, 1000000);
    if (codigo == 0) {
        return -1;
    }
    posicion = buscarCategoriaPorCodigo(lista, codigo);
    if (posicion == -1) {
        mostrarError("No existe una categoría con ese código.");
    }
    return posicion;
}

int altaCategoria(ListaCategorias *lista)
{
    Categoria nueva;

    mostrarTitulo("ALTA DE CATEGORÍA");
    if (lista->cantidad >= MAX_CATEGORIAS) {
        mostrarError("Se alcanzó la cantidad máxima de categorías.");
        return 0;
    }
    leerNombreCategoriaUnico(lista, nueva.nombre, 0);
    nueva.tipoAdmitido = leerTipoCategoria();
    nueva.estado = ESTADO_ACTIVO;
    nueva.codigo = generarCodigoCategoria(lista);

    if (!leerConfirmacion("¿Confirma el alta de la categoría?")) {
        mostrarAdvertencia("Alta cancelada.");
        return 0;
    }
    agregarCategoria(lista, nueva);
    printf("[OK] Categoría registrada con código %d.\n", nueva.codigo);
    return 1;
}

int bajaCategoria(ListaCategorias *lista)
{
    int posicion;

    mostrarTitulo("BAJA LÓGICA DE CATEGORÍA");
    posicion = pedirCategoriaExistente(lista);
    if (posicion == -1) {
        return 0;
    }
    if (lista->elementos[posicion].estado == ESTADO_INACTIVO) {
        mostrarAdvertencia("La categoría ya se encuentra inactiva.");
        return 0;
    }
    printf("Los movimientos ya registrados con esta categoría se conservarán.\n");
    if (!leerConfirmacion("¿Confirma la baja de la categoría?")) {
        mostrarAdvertencia("Operación cancelada.");
        return 0;
    }
    lista->elementos[posicion].estado = ESTADO_INACTIVO;
    mostrarExito("Categoría dada de baja.");
    return 1;
}

int reactivarCategoria(ListaCategorias *lista)
{
    int posicion;

    mostrarTitulo("REACTIVAR CATEGORÍA");
    posicion = pedirCategoriaExistente(lista);
    if (posicion == -1) {
        return 0;
    }
    if (lista->elementos[posicion].estado == ESTADO_ACTIVO) {
        mostrarAdvertencia("La categoría ya se encuentra activa.");
        return 0;
    }
    lista->elementos[posicion].estado = ESTADO_ACTIVO;
    mostrarExito("Categoría reactivada.");
    return 1;
}

int modificarCategoria(ListaCategorias *lista)
{
    int posicion;
    Categoria copia;

    mostrarTitulo("MODIFICACIÓN DE CATEGORÍA");
    posicion = pedirCategoriaExistente(lista);
    if (posicion == -1) {
        return 0;
    }
    copia = lista->elementos[posicion];
    printf("\nNombre actual: %s\n", copia.nombre);
    leerNombreCategoriaUnico(lista, copia.nombre, copia.codigo);
    printf("Tipo actual: %s\n", textoTipoCategoria(copia.tipoAdmitido));
    copia.tipoAdmitido = leerTipoCategoria();

    if (!leerConfirmacion("¿Confirma la modificación?")) {
        mostrarAdvertencia("No se guardaron cambios.");
        return 0;
    }
    lista->elementos[posicion] = copia;
    mostrarExito("Categoría modificada correctamente.");
    return 1;
}
