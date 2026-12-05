/*
 * fecha.c
 * Implementación de la librería de fechas.
 */
#include <stdio.h>
#include <time.h>
#include "fecha.h"

Fecha fechaActual(void)
{
    Fecha hoy;
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);

    hoy.dia = local->tm_mday;
    hoy.mes = local->tm_mon + 1;
    hoy.anio = local->tm_year + 1900;
    return hoy;
}

int esBisiesto(int anio)
{
    return (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
}

int diasDelMes(int mes, int anio)
{
    int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (mes < 1 || mes > 12) {
        return 0;
    }
    if (mes == 2 && esBisiesto(anio)) {
        return 29;
    }
    return dias[mes - 1];
}

int esFechaValida(Fecha fecha)
{
    if (fecha.anio < ANIO_MINIMO || fecha.anio > ANIO_MAXIMO) {
        return 0;
    }
    if (fecha.mes < 1 || fecha.mes > 12) {
        return 0;
    }
    return fecha.dia >= 1 && fecha.dia <= diasDelMes(fecha.mes, fecha.anio);
}

int compararFechas(Fecha a, Fecha b)
{
    if (a.anio != b.anio) {
        return a.anio - b.anio;
    }
    if (a.mes != b.mes) {
        return a.mes - b.mes;
    }
    return a.dia - b.dia;
}

int esFechaFutura(Fecha fecha)
{
    return compararFechas(fecha, fechaActual()) > 0;
}

int convertirTextoAFecha(const char *texto, Fecha *fecha)
{
    Fecha leida;
    char sobrante;

    if (sscanf(texto, "%d/%d/%d%c", &leida.dia, &leida.mes, &leida.anio, &sobrante) != 3) {
        return 0;
    }
    if (!esFechaValida(leida)) {
        return 0;
    }
    *fecha = leida;
    return 1;
}

void fechaATexto(Fecha fecha, char *buffer)
{
    sprintf(buffer, "%02d/%02d/%04d", fecha.dia, fecha.mes, fecha.anio);
}

int esPeriodoValido(int mes, int anio)
{
    return mes >= 1 && mes <= 12 && anio >= ANIO_MINIMO && anio <= ANIO_MAXIMO;
}

int esPeriodoPasado(int mes, int anio)
{
    Fecha hoy = fechaActual();

    if (anio != hoy.anio) {
        return anio < hoy.anio;
    }
    return mes < hoy.mes;
}

int fechaEnPeriodo(Fecha fecha, int mes, int anio)
{
    return fecha.mes == mes && fecha.anio == anio;
}

int fechaEnRango(Fecha fecha, Fecha desde, Fecha hasta)
{
    return compararFechas(fecha, desde) >= 0 && compararFechas(fecha, hasta) <= 0;
}
