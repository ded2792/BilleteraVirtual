/*
 * menu_usuario.h
 * Interfaz de la navegación y operaciones del perfil Usuario.
 */
#ifndef MENU_USUARIO_H
#define MENU_USUARIO_H

#include "sistema.h"

/* Solicita correo y contraseña y, si son correctos, abre el menú del usuario. */
void accederComoUsuario(Sistema *sistema);

/* Menú de reportes de un usuario. También lo usa el administrador. */
void menuReportesDeUsuario(const Sistema *sistema, int idUsuario);

#endif
