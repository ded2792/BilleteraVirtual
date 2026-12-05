/*
 * sistema.c
 * Inicialización del sistema y datos de prueba.
 */
#include "sistema.h"
#include "consola.h"

void inicializarSistema(Sistema *sistema)
{
    sistema->usuarios.cantidad = 0;
    sistema->categorias.cantidad = 0;
    sistema->movimientos.cantidad = 0;
    sistema->presupuestos.cantidad = 0;
}

static Fecha crearFecha(int dia, int mes, int anio)
{
    Fecha fecha;

    fecha.dia = dia;
    fecha.mes = mes;
    fecha.anio = anio;
    return fecha;
}

static void agregarCategoriaPrueba(Sistema *sistema, const char *nombre, int tipo)
{
    Categoria categoria;

    categoria.codigo = generarCodigoCategoria(&sistema->categorias);
    copiarTexto(categoria.nombre, nombre, LARGO_NOMBRE_CATEGORIA);
    categoria.tipoAdmitido = tipo;
    categoria.estado = ESTADO_ACTIVO;
    agregarCategoria(&sistema->categorias, categoria);
}

static void agregarUsuarioPrueba(Sistema *sistema, const char *nombre, const char *apellido,
                                 const char *dni, const char *correo, Fecha nacimiento,
                                 Fecha alta, int estado)
{
    Usuario usuario;

    usuario.id = generarIdUsuario(&sistema->usuarios);
    copiarTexto(usuario.nombre, nombre, LARGO_NOMBRE);
    copiarTexto(usuario.apellido, apellido, LARGO_NOMBRE);
    copiarTexto(usuario.dni, dni, LARGO_DNI);
    copiarTexto(usuario.correo, correo, LARGO_CORREO);
    copiarTexto(usuario.contrasenia, "clave123", LARGO_CONTRASENIA);
    usuario.fechaNacimiento = nacimiento;
    usuario.fechaAlta = alta;
    usuario.estado = estado;
    agregarUsuario(&sistema->usuarios, usuario);
}

static void agregarPresupuestoPrueba(Sistema *sistema, int idUsuario, int codigoCategoria,
                                     int mes, int anio, double limite)
{
    Presupuesto presupuesto;

    presupuesto.id = generarIdPresupuesto(&sistema->presupuestos);
    presupuesto.idUsuario = idUsuario;
    presupuesto.codigoCategoria = codigoCategoria;
    presupuesto.mes = mes;
    presupuesto.anio = anio;
    presupuesto.montoLimite = limite;
    presupuesto.estado = ESTADO_ACTIVO;
    agregarPresupuesto(&sistema->presupuestos, presupuesto);
}

void cargarDatosDePrueba(Sistema *sistema)
{
    ListaMovimientos *movimientos = &sistema->movimientos;

    /* Categorías (códigos 1 a 9) */
    agregarCategoriaPrueba(sistema, "Sueldo", CATEGORIA_INGRESO);          /* 1 */
    agregarCategoriaPrueba(sistema, "Alimentos", CATEGORIA_GASTO);         /* 2 */
    agregarCategoriaPrueba(sistema, "Transporte", CATEGORIA_GASTO);        /* 3 */
    agregarCategoriaPrueba(sistema, "Vivienda", CATEGORIA_GASTO);          /* 4 */
    agregarCategoriaPrueba(sistema, "Salud", CATEGORIA_GASTO);             /* 5 */
    agregarCategoriaPrueba(sistema, "Educación", CATEGORIA_GASTO);         /* 6 */
    agregarCategoriaPrueba(sistema, "Servicios", CATEGORIA_GASTO);         /* 7 */
    agregarCategoriaPrueba(sistema, "Entretenimiento", CATEGORIA_GASTO);   /* 8 */
    agregarCategoriaPrueba(sistema, "Otros", CATEGORIA_AMBOS);             /* 9 */

    /* Usuarios (todos con contraseña "clave123") */
    agregarUsuarioPrueba(sistema, "Facundo", "Cusato", "30111222", "facundo@correo.com",
                         crearFecha(10, 3, 1990), crearFecha(1, 9, 2026), ESTADO_ACTIVO);   /* 1 */
    agregarUsuarioPrueba(sistema, "Leandro", "Ríos", "28999888", "leandro@correo.com",
                         crearFecha(22, 7, 1985), crearFecha(1, 9, 2026), ESTADO_ACTIVO);   /* 2 */
    agregarUsuarioPrueba(sistema, "María", "Gómez", "35444555", "maria@correo.com",
                         crearFecha(5, 12, 1995), crearFecha(15, 9, 2026), ESTADO_ACTIVO);  /* 3 */
    agregarUsuarioPrueba(sistema, "Juan", "Pérez", "40123456", "juan@correo.com",
                         crearFecha(18, 1, 2000), crearFecha(20, 9, 2026), ESTADO_INACTIVO);/* 4 */

    /* Movimientos de Facundo (usuario 1) */
    registrarMovimiento(movimientos, 1, crearFecha(5, 10, 2026), MOV_INGRESO, 150000, 1, "Sueldo octubre");
    registrarMovimiento(movimientos, 1, crearFecha(6, 10, 2026), MOV_GASTO, 25000, 2, "Supermercado");
    registrarMovimiento(movimientos, 1, crearFecha(7, 10, 2026), MOV_GASTO, 3500, 3, "Carga de transporte");
    registrarTransferencia(movimientos, 1, 2, crearFecha(8, 10, 2026), 15000, "Gastos compartidos");
    registrarMovimiento(movimientos, 1, crearFecha(5, 11, 2026), MOV_INGRESO, 150000, 1, "Sueldo noviembre");
    registrarMovimiento(movimientos, 1, crearFecha(10, 11, 2026), MOV_GASTO, 60000, 7, "Luz, gas e internet");
    registrarMovimiento(movimientos, 1, crearFecha(12, 11, 2026), MOV_GASTO, 85000, 2, "Compras del mes");
    registrarMovimiento(movimientos, 1, crearFecha(15, 11, 2026), MOV_GASTO, 12000, 5, "Farmacia");

    /* Movimientos de Leandro (usuario 2) */
    registrarMovimiento(movimientos, 2, crearFecha(5, 10, 2026), MOV_INGRESO, 200000, 1, "Sueldo octubre");
    registrarMovimiento(movimientos, 2, crearFecha(20, 10, 2026), MOV_GASTO, 18000, 8, "Cine y cena");
    registrarMovimiento(movimientos, 2, crearFecha(5, 11, 2026), MOV_INGRESO, 200000, 1, "Sueldo noviembre");
    registrarMovimiento(movimientos, 2, crearFecha(9, 11, 2026), MOV_GASTO, 90000, 4, "Alquiler");
    registrarTransferencia(movimientos, 2, 3, crearFecha(14, 11, 2026), 20000, "Devolución préstamo");

    /* Movimientos de María (usuario 3) */
    registrarMovimiento(movimientos, 3, crearFecha(1, 11, 2026), MOV_INGRESO, 50000, 9, "Trabajo freelance");
    registrarMovimiento(movimientos, 3, crearFecha(18, 11, 2026), MOV_GASTO, 30000, 6, "Curso de inglés");

    /* Movimiento de Juan (usuario 4, inactivo: se conserva su historial) */
    registrarMovimiento(movimientos, 4, crearFecha(25, 9, 2026), MOV_INGRESO, 10000, 9, "Saldo inicial");

    /* Presupuestos de noviembre 2026 */
    agregarPresupuestoPrueba(sistema, 1, 2, 11, 2026, 100000);  /* Alimentos: próximo al límite */
    agregarPresupuestoPrueba(sistema, 1, 7, 11, 2026, 50000);   /* Servicios: excedido */
    agregarPresupuestoPrueba(sistema, 1, 5, 11, 2026, 30000);   /* Salud: disponible */
    agregarPresupuestoPrueba(sistema, 2, 4, 11, 2026, 90000);   /* Vivienda: alcanzado */
}
