CC = gcc
CFLAGS = -Wall -Wextra
FUENTES = main.c fecha.c consola.c usuarios.c categorias.c movimientos.c \
          presupuestos.c sistema.c archivos.c reportes.c menu_usuario.c menu_admin.c
PROGRAMA = billetera

$(PROGRAMA): $(FUENTES) *.h
	$(CC) $(CFLAGS) $(FUENTES) -o $(PROGRAMA)

limpiar:
	rm -f $(PROGRAMA) $(PROGRAMA).exe *.o
