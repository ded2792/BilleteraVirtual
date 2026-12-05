/*
 * consola.h
 * Interfaz de la librería de entrada/salida por consola.
 * Todas las lecturas validan el dato y lo vuelven a pedir si es inválido,
 * de modo que el programa nunca finaliza de forma inesperada.
 */
#ifndef CONSOLA_H
#define CONSOLA_H

#include "fecha.h"

#define LARGO_LINEA 256

/* Prepara la consola (por ejemplo, para mostrar acentos en Windows). */
void configurarConsola(void);

void limpiarPantalla(void);
void pausar(void);
void mostrarTitulo(const char *titulo);
void mostrarLineaDoble(void);
void mostrarLineaSimple(void);

/* Mensajes diferenciados de éxito, advertencia y error. */
void mostrarExito(const char *mensaje);
void mostrarAdvertencia(const char *mensaje);
void mostrarError(const char *mensaje);

/* Lee una línea completa del teclado sin el salto de línea final. */
void leerLinea(char *buffer, int tamanio);

/* Lee un texto. Si permitirVacio es 0, lo vuelve a pedir mientras esté vacío. */
void leerTexto(const char *mensaje, char *buffer, int tamanio, int permitirVacio);

/* Lee un entero comprendido entre minimo y maximo (inclusive). */
int leerEntero(const char *mensaje, int minimo, int maximo);

/* Lee una opción de menú entre 1 y cantidadOpciones. */
int leerOpcion(int cantidadOpciones);

/* Lee un importe estrictamente positivo. */
double leerImporte(const char *mensaje);

/* Pregunta S/N. Devuelve 1 si la respuesta es S. */
int leerConfirmacion(const char *mensaje);

/* Lee una contraseña ocultándola con asteriscos cuando es posible. */
void leerContrasenia(const char *mensaje, char *buffer, int tamanio);

/* Lee una fecha dd/mm/aaaa válida. Si permitirHoy es 1, ENTER vacío devuelve la fecha actual. */
Fecha leerFecha(const char *mensaje, int permitirHoy);

/* Lee un período mes/año válido. */
void leerPeriodo(int *mes, int *anio);

/* Utilidades de texto. */
void copiarTexto(char *destino, const char *origen, int tamanio);
int compararSinMayusculas(const char *a, const char *b);
void quitarEspaciosExtremos(char *texto);

#endif
