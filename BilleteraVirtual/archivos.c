/*
 * archivos.c
 * Implementación de la persistencia en archivos binarios.
 * Formato de cada archivo: cantidad de registros (int) seguida de los registros.
 */
#include <stdio.h>
#include "archivos.h"
#include "consola.h"

static int guardarArreglo(const char *nombreArchivo, const void *elementos,
                          size_t tamanioElemento, int cantidad)
{
    FILE *archivo = fopen(nombreArchivo, "wb");
    int correcto;

    if (archivo == NULL) {
        printf("[ERROR] No se pudo abrir %s para guardar los datos.\n", nombreArchivo);
        return 0;
    }
    correcto = fwrite(&cantidad, sizeof(int), 1, archivo) == 1 &&
               fwrite(elementos, tamanioElemento, (size_t) cantidad, archivo) == (size_t) cantidad;
    fclose(archivo);
    if (!correcto) {
        printf("[ERROR] No se pudieron guardar los datos en %s.\n", nombreArchivo);
    }
    return correcto;
}

/* Devuelve la cantidad leída, o -1 si el archivo no existe o está dañado. */
static int cargarArreglo(const char *nombreArchivo, void *elementos,
                         size_t tamanioElemento, int maximo)
{
    FILE *archivo = fopen(nombreArchivo, "rb");
    int cantidad;

    if (archivo == NULL) {
        return -1;
    }
    if (fread(&cantidad, sizeof(int), 1, archivo) != 1 || cantidad < 0 || cantidad > maximo ||
        fread(elementos, tamanioElemento, (size_t) cantidad, archivo) != (size_t) cantidad) {
        printf("[ERROR] El archivo %s está dañado y no se pudo cargar.\n", nombreArchivo);
        fclose(archivo);
        return -1;
    }
    fclose(archivo);
    return cantidad;
}

int guardarUsuarios(const ListaUsuarios *lista)
{
    return guardarArreglo(ARCHIVO_USUARIOS, lista->elementos, sizeof(Usuario), lista->cantidad);
}

int guardarCategorias(const ListaCategorias *lista)
{
    return guardarArreglo(ARCHIVO_CATEGORIAS, lista->elementos, sizeof(Categoria), lista->cantidad);
}

int guardarMovimientos(const ListaMovimientos *lista)
{
    return guardarArreglo(ARCHIVO_MOVIMIENTOS, lista->elementos, sizeof(Movimiento), lista->cantidad);
}

int guardarPresupuestos(const ListaPresupuestos *lista)
{
    return guardarArreglo(ARCHIVO_PRESUPUESTOS, lista->elementos, sizeof(Presupuesto),
                          lista->cantidad);
}

int guardarTodo(const Sistema *sistema)
{
    int correcto = 1;

    correcto = guardarUsuarios(&sistema->usuarios) && correcto;
    correcto = guardarCategorias(&sistema->categorias) && correcto;
    correcto = guardarMovimientos(&sistema->movimientos) && correcto;
    correcto = guardarPresupuestos(&sistema->presupuestos) && correcto;
    return correcto;
}

int cargarTodo(Sistema *sistema)
{
    int usuarios = cargarArreglo(ARCHIVO_USUARIOS, sistema->usuarios.elementos,
                                 sizeof(Usuario), MAX_USUARIOS);
    int categorias = cargarArreglo(ARCHIVO_CATEGORIAS, sistema->categorias.elementos,
                                   sizeof(Categoria), MAX_CATEGORIAS);
    int movimientos = cargarArreglo(ARCHIVO_MOVIMIENTOS, sistema->movimientos.elementos,
                                    sizeof(Movimiento), MAX_MOVIMIENTOS);
    int presupuestos = cargarArreglo(ARCHIVO_PRESUPUESTOS, sistema->presupuestos.elementos,
                                     sizeof(Presupuesto), MAX_PRESUPUESTOS);

    sistema->usuarios.cantidad = usuarios < 0 ? 0 : usuarios;
    sistema->categorias.cantidad = categorias < 0 ? 0 : categorias;
    sistema->movimientos.cantidad = movimientos < 0 ? 0 : movimientos;
    sistema->presupuestos.cantidad = presupuestos < 0 ? 0 : presupuestos;

    /* Se considera que hay datos guardados si existe al menos el archivo de usuarios. */
    return usuarios >= 0;
}
