/*
 * fecha.h
 * Interfaz de la librería de fechas: representación, validación y comparación.
 */
#ifndef FECHA_H
#define FECHA_H

#define LARGO_TEXTO_FECHA 11   /* "dd/mm/aaaa" + '\0' */
#define ANIO_MINIMO 1900
#define ANIO_MAXIMO 2100

typedef struct {
    int dia;
    int mes;
    int anio;
} Fecha;

/* Devuelve la fecha del sistema operativo. */
Fecha fechaActual(void);

int esBisiesto(int anio);
int diasDelMes(int mes, int anio);

/* Devuelve 1 si la fecha existe en el calendario. */
int esFechaValida(Fecha fecha);

/* Devuelve un valor negativo si a < b, 0 si son iguales y positivo si a > b. */
int compararFechas(Fecha a, Fecha b);

/* Devuelve 1 si la fecha es posterior a la fecha actual. */
int esFechaFutura(Fecha fecha);

/* Convierte un texto "dd/mm/aaaa" en Fecha. Devuelve 1 si pudo convertirlo y es válida. */
int convertirTextoAFecha(const char *texto, Fecha *fecha);

/* Escribe la fecha como "dd/mm/aaaa". El buffer debe tener LARGO_TEXTO_FECHA. */
void fechaATexto(Fecha fecha, char *buffer);

/* Devuelve 1 si el mes está entre 1 y 12 y el año en el rango admitido. */
int esPeriodoValido(int mes, int anio);

/* Devuelve 1 si el período mes/año es anterior al mes actual. */
int esPeriodoPasado(int mes, int anio);

int fechaEnPeriodo(Fecha fecha, int mes, int anio);
int fechaEnRango(Fecha fecha, Fecha desde, Fecha hasta);

#endif
