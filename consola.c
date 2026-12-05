/*
 * consola.c
 * Implementación de la librería de entrada/salida por consola.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "consola.h"

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#include <io.h>
#endif

void configurarConsola(void)
{
#ifdef _WIN32
    /* El código fuente está en UTF-8: se configura la consola para mostrarlo bien. */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void limpiarPantalla(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void mostrarLineaDoble(void)
{
    printf("=======================================================\n");
}

void mostrarLineaSimple(void)
{
    printf("-------------------------------------------------------\n");
}

void mostrarTitulo(const char *titulo)
{
    int largo = (int) strlen(titulo);
    int margen = (55 - largo) / 2;

    if (margen < 0) {
        margen = 0;
    }
    mostrarLineaDoble();
    printf("%*s%s\n", margen, "", titulo);
    mostrarLineaDoble();
}

void mostrarExito(const char *mensaje)
{
    printf("[OK] %s\n", mensaje);
}

void mostrarAdvertencia(const char *mensaje)
{
    printf("[ADVERTENCIA] %s\n", mensaje);
}

void mostrarError(const char *mensaje)
{
    printf("[ERROR] %s\n", mensaje);
}

void leerLinea(char *buffer, int tamanio)
{
    int largo;
    int caracter;

    if (fgets(buffer, tamanio, stdin) == NULL) {
        /* Fin de la entrada estándar: no hay más datos que leer. */
        printf("\nNo hay más datos de entrada. Fin del programa.\n");
        exit(0);
    }

    largo = (int) strlen(buffer);
    if (largo > 0 && buffer[largo - 1] == '\n') {
        buffer[largo - 1] = '\0';
        largo--;
    } else {
        /* La línea era más larga que el buffer: se descarta el resto. */
        while ((caracter = getchar()) != '\n' && caracter != EOF) {
        }
    }
    if (largo > 0 && buffer[largo - 1] == '\r') {
        buffer[largo - 1] = '\0';
    }
}

void pausar(void)
{
    char basura[LARGO_LINEA];

    printf("\nPresione ENTER para continuar.");
    leerLinea(basura, LARGO_LINEA);
}

void quitarEspaciosExtremos(char *texto)
{
    int inicio = 0;
    int fin = (int) strlen(texto) - 1;
    int i;

    while (texto[inicio] != '\0' && isspace((unsigned char) texto[inicio])) {
        inicio++;
    }
    while (fin >= inicio && isspace((unsigned char) texto[fin])) {
        fin--;
    }
    for (i = 0; i <= fin - inicio; i++) {
        texto[i] = texto[inicio + i];
    }
    texto[fin - inicio + 1] = '\0';
}

void copiarTexto(char *destino, const char *origen, int tamanio)
{
    strncpy(destino, origen, tamanio - 1);
    destino[tamanio - 1] = '\0';
}

int compararSinMayusculas(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        int diferencia = tolower((unsigned char) *a) - tolower((unsigned char) *b);
        if (diferencia != 0) {
            return diferencia;
        }
        a++;
        b++;
    }
    return tolower((unsigned char) *a) - tolower((unsigned char) *b);
}

void leerTexto(const char *mensaje, char *buffer, int tamanio, int permitirVacio)
{
    char linea[LARGO_LINEA];

    do {
        printf("%s", mensaje);
        leerLinea(linea, LARGO_LINEA);
        quitarEspaciosExtremos(linea);
        if (!permitirVacio && linea[0] == '\0') {
            mostrarError("El dato no puede quedar vacío.");
        } else if ((int) strlen(linea) >= tamanio) {
            printf("[ERROR] El texto no puede superar los %d caracteres.\n", tamanio - 1);
        } else {
            copiarTexto(buffer, linea, tamanio);
            return;
        }
    } while (1);
}

int leerEntero(const char *mensaje, int minimo, int maximo)
{
    char linea[LARGO_LINEA];
    char *fin;
    long valor;

    do {
        printf("%s", mensaje);
        leerLinea(linea, LARGO_LINEA);
        quitarEspaciosExtremos(linea);
        valor = strtol(linea, &fin, 10);
        if (linea[0] == '\0' || *fin != '\0') {
            mostrarError("Debe ingresar un número entero.");
        } else if (valor < minimo || valor > maximo) {
            printf("[ERROR] El valor debe estar entre %d y %d.\n", minimo, maximo);
        } else {
            return (int) valor;
        }
    } while (1);
}

int leerOpcion(int cantidadOpciones)
{
    mostrarLineaSimple();
    return leerEntero("Seleccione una opción: ", 1, cantidadOpciones);
}

double leerImporte(const char *mensaje)
{
    char linea[LARGO_LINEA];
    char *fin;
    double valor;
    int i;

    do {
        printf("%s", mensaje);
        leerLinea(linea, LARGO_LINEA);
        quitarEspaciosExtremos(linea);
        /* Se acepta la coma como separador decimal. */
        for (i = 0; linea[i] != '\0'; i++) {
            if (linea[i] == ',') {
                linea[i] = '.';
            }
        }
        valor = strtod(linea, &fin);
        if (linea[0] == '\0' || *fin != '\0') {
            mostrarError("Debe ingresar un importe numérico.");
        } else if (valor < 0.01) {
            mostrarError("El importe debe ser positivo.");
        } else if (valor > 999999999.99) {
            mostrarError("El importe es demasiado grande.");
        } else {
            /* Se redondea a centavos. */
            return (long long) (valor * 100 + 0.5) / 100.0;
        }
    } while (1);
}

int leerConfirmacion(const char *mensaje)
{
    char linea[LARGO_LINEA];

    do {
        printf("%s (S/N): ", mensaje);
        leerLinea(linea, LARGO_LINEA);
        quitarEspaciosExtremos(linea);
        if (compararSinMayusculas(linea, "S") == 0) {
            return 1;
        }
        if (compararSinMayusculas(linea, "N") == 0) {
            return 0;
        }
        mostrarError("Responda S o N.");
    } while (1);
}

void leerContrasenia(const char *mensaje, char *buffer, int tamanio)
{
#ifdef _WIN32
    /* Si se está escribiendo en una consola real, se ocultan los caracteres. */
    if (_isatty(_fileno(stdin))) {
        int largo = 0;
        int tecla;

        printf("%s", mensaje);
        while ((tecla = _getch()) != '\r' && tecla != '\n') {
            if (tecla == '\b') {
                if (largo > 0) {
                    largo--;
                    printf("\b \b");
                }
            } else if (tecla == 0 || tecla == 224) {
                _getch(); /* Tecla especial (flechas, F1, ...): se ignora. */
            } else if (largo < tamanio - 1 && tecla >= 32 && tecla < 127) {
                buffer[largo++] = (char) tecla;
                printf("*");
            }
        }
        buffer[largo] = '\0';
        printf("\n");
        return;
    }
#endif
    leerTexto(mensaje, buffer, tamanio, 1);
}

Fecha leerFecha(const char *mensaje, int permitirHoy)
{
    char linea[LARGO_LINEA];
    Fecha fecha;

    do {
        printf("%s", mensaje);
        leerLinea(linea, LARGO_LINEA);
        quitarEspaciosExtremos(linea);
        if (permitirHoy && linea[0] == '\0') {
            return fechaActual();
        }
        if (convertirTextoAFecha(linea, &fecha)) {
            return fecha;
        }
        mostrarError("Fecha inválida. Use el formato dd/mm/aaaa.");
    } while (1);
}

void leerPeriodo(int *mes, int *anio)
{
    *mes = leerEntero("Mes (1-12): ", 1, 12);
    *anio = leerEntero("Año: ", ANIO_MINIMO, ANIO_MAXIMO);
}
