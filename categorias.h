/*
 * categorias.h
 * Interfaz de la librería de categorías de movimientos.
 */
#ifndef CATEGORIAS_H
#define CATEGORIAS_H

#define MAX_CATEGORIAS 50
#define LARGO_NOMBRE_CATEGORIA 31

/* Tipo de movimiento que admite una categoría. */
#define CATEGORIA_INGRESO 1
#define CATEGORIA_GASTO 2
#define CATEGORIA_AMBOS 3

/* Código usado por los movimientos que no tienen categoría (transferencias). */
#define SIN_CATEGORIA 0

typedef struct {
    int codigo;
    char nombre[LARGO_NOMBRE_CATEGORIA];
    int tipoAdmitido;
    int estado;
} Categoria;

typedef struct {
    Categoria elementos[MAX_CATEGORIAS];
    int cantidad;
} ListaCategorias;

const char *textoTipoCategoria(int tipoAdmitido);

/* Devuelve 1 si la categoría acepta movimientos del tipo pedido (CATEGORIA_INGRESO o CATEGORIA_GASTO). */
int categoriaAdmite(const Categoria *categoria, int tipoPedido);

int buscarCategoriaPorCodigo(const ListaCategorias *lista, int codigo);
int buscarCategoriaPorNombre(const ListaCategorias *lista, const char *nombre);
int generarCodigoCategoria(const ListaCategorias *lista);
int agregarCategoria(ListaCategorias *lista, Categoria nueva);

/* Devuelve el nombre de la categoría o "SIN CATEGORÍA". */
const char *nombreCategoria(const ListaCategorias *lista, int codigo);

void listarCategorias(const ListaCategorias *lista);

/*
 * Muestra las categorías activas que admiten el tipo pedido y pide una.
 * Devuelve el código elegido, o SIN_CATEGORIA si se canceló o la categoría
 * no existe / está inactiva / no admite el tipo (la operación se rechaza).
 */
int seleccionarCategoria(const ListaCategorias *lista, int tipoPedido);

/* Operaciones del administrador. Devuelven 1 si hubo cambios que guardar. */
int altaCategoria(ListaCategorias *lista);
int bajaCategoria(ListaCategorias *lista);
int modificarCategoria(ListaCategorias *lista);
int reactivarCategoria(ListaCategorias *lista);

#endif
