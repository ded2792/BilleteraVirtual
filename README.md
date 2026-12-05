# FINANSYS – Billetera virtual y gestión de gastos personales

Trabajo Práctico Integrador – Programación de Computadoras (Lenguaje C) – UNLa, 2.º cuatrimestre 2026.

## Cómo compilar y ejecutar

Con GCC (MinGW / Code::Blocks / Linux):

```
gcc -Wall -Wextra main.c fecha.c consola.c usuarios.c categorias.c movimientos.c presupuestos.c sistema.c archivos.c reportes.c menu_usuario.c menu_admin.c -o billetera
./billetera
```

O con `make`. En Code::Blocks: abrir `BilleteraVirtual.cbp` y usar *Build and run* (F9).
Los archivos `.dat` se crean en la carpeta desde donde se ejecuta el programa (en Code::Blocks, la carpeta del proyecto).

La primera vez que se ejecuta, el programa no encuentra archivos de datos y carga los **datos de prueba**
(ver más abajo). Desde ese momento, todo se guarda en `usuarios.dat`, `categorias.dat`, `movimientos.dat`
y `presupuestos.dat`. Para volver a los datos de prueba, borrar esos cuatro archivos.

## Credenciales

| Perfil | Acceso |
|---|---|
| Administrador | usuario `admin`, contraseña `admin123` |
| Usuarios de prueba | `facundo@correo.com`, `leandro@correo.com`, `maria@correo.com` (contraseña `clave123`) |
| Usuario inactivo | `juan@correo.com` (no puede ingresar) |

## Organización del proyecto (librerías propias)

Cada librería tiene su interfaz (`.h`) y su implementación (`.c`).

| Librería | Responsabilidad |
|---|---|
| `fecha` | Estructura `Fecha`, validación, comparación, fecha actual, períodos. |
| `consola` | Lectura validada de datos (enteros, importes, fechas, S/N, contraseñas), títulos y mensajes `[OK]` / `[ADVERTENCIA]` / `[ERROR]`. |
| `usuarios` | Estructura `Usuario`, validaciones (DNI, correo, contraseña), búsquedas, autenticación y ABM. |
| `categorias` | Estructura `Categoria`, búsquedas, selección de categoría válida y ABM. |
| `movimientos` | Estructura `Movimiento`, cálculo de saldo, registro, transferencia atómica y cancelación. |
| `presupuestos` | Estructura `Presupuesto`, búsquedas y cálculo del nivel de consumo. |
| `sistema` | Estructura `Sistema` que agrupa todas las colecciones; credenciales del administrador; datos de prueba. |
| `archivos` | Persistencia en archivos binarios (guardar / cargar). |
| `reportes` | Los 10 reportes pedidos + listados generales. |
| `menu_usuario` | Navegación y operaciones del perfil Usuario. |
| `menu_admin` | Navegación y operaciones del perfil Administrador. |
| `main.c` | Carga de datos y menú principal (sin lógica de negocio). |

## Entidades y relaciones

- **Usuario** (id, nombre, apellido, DNI, correo, contraseña, fecha de nacimiento, fecha de alta, estado).
- **Categoría** (código, nombre, tipo admitido: ingreso / gasto / ambos, estado).
- **Movimiento** (id, idUsuario, fecha, tipo, importe, códigoCategoría, descripción, estado,
  idMovimientoRelacionado, fechaCancelación). Tipos: ingreso, gasto, transferencia enviada, transferencia recibida.
- **Presupuesto** (id, idUsuario, códigoCategoría, mes, año, monto límite, estado).

Relaciones: un usuario tiene muchos movimientos y muchos presupuestos; una categoría clasifica muchos
movimientos y presupuestos; cada transferencia son dos movimientos que se referencian mutuamente
(`idMovimientoRelacionado`).

Cada colección se administra con un arreglo de estructuras y un contador
(`ListaUsuarios`, `ListaCategorias`, `ListaMovimientos`, `ListaPresupuestos`).
Los identificadores se generan como "mayor ID existente + 1"; como nunca se borra nada físicamente, son únicos.

## Menús

```
Menú principal: 1. Usuario | 2. Administrador | 3. Salir (pide confirmación)

Usuario: 1. Registrar ingreso   2. Registrar gasto   3. Transferir saldo
         4. Consultar movimientos (todos / por fecha / por categoría / por tipo / cancelar)
         5. Presupuestos (crear / modificar / consultar)
         6. Reportes personales   7. Consultar saldo   8. Cerrar sesión

Administrador: 1. Gestión de usuarios (alta, baja lógica, modificación, consulta, reactivar)
               2. Gestión de categorías (alta, baja lógica, modificación, consulta, reactivar)
               3. Consultar movimientos y presupuestos
               4. Reportes generales   5. Cerrar sesión
```

Toda la navegación se hace con ciclos `do { } while`; ningún menú se llama a sí mismo ni a su menú padre.
Todos los menús tienen opción Volver / Cerrar sesión y pausan antes de regresar.

## Reportes

| N.º | Reporte | Dónde |
|---|---|---|
| 1 | Usuarios registrados con estado y fecha de alta | Admin → Reportes → 1 |
| 2 | Historial cronológico de un usuario | Usuario → Reportes → 1 (Admin → Reportes → 7) |
| 3 | Resumen mensual (ingresos, gastos, ahorro) | Usuario → Reportes → 2 |
| 4 | Gastos agrupados por categoría | Usuario → Reportes → 3 |
| 5 | Categoría con mayor gasto en un período | Usuario → Reportes → 4 / Admin → Reportes → 5 (global) |
| 6 | Presupuestos alcanzados o excedidos | Usuario → Reportes → 5 / Admin → Reportes → 6 (global) |
| 7 | Ranking por cantidad de movimientos | Admin → Reportes → 3 |
| 8 | Ranking por saldo disponible | Admin → Reportes → 2 |
| 9 | Transferencias enviadas y recibidas | Usuario → Reportes → 6 |
| 10 | Mes con mayor gasto | Usuario → Reportes → 7 |

## Validaciones y reglas de negocio

- DNI numérico de 7 u 8 dígitos y único; correo con formato válido y no repetido; contraseña de al menos 6 caracteres.
- Importes positivos (se redondean a centavos); fechas válidas (incluye años bisiestos).
- Movimientos sin fechas futuras; fecha de nacimiento no futura.
- Saldo = ingresos + transferencias recibidas − gastos − transferencias enviadas (solo movimientos confirmados). No se guarda: se calcula siempre.
- Gastos y transferencias rechazados si el saldo es insuficiente.
- Al registrar un gasto se advierte si el presupuesto del mes queda próximo al límite (≥ 80 %), alcanzado o excedido.
- Transferencia: destinatario existente y activo, no la misma cuenta, importe ≤ saldo. Es **atómica**: antes de
  registrar se comprueba que haya lugar para los dos movimientos; si no, no se registra ninguno.
- Un solo presupuesto por usuario + categoría + mes + año; período válido y no anterior al mes actual.
- Usuarios inactivos no pueden ingresar ni operar, ni recibir transferencias.
- Bajas lógicas: usuarios, categorías y presupuestos cambian de estado; los movimientos se conservan.
- Privacidad: el usuario solo ve y opera sobre sus propios movimientos y presupuestos.
- Las categorías inactivas o que no admiten el tipo de movimiento rechazan la operación.

### Supuestos a validar con los docentes

El enunciado pide confirmar con la cátedra los comportamientos no especificados. Estas son las decisiones tomadas:

1. **Cancelación de movimientos**: solo ingresos o gastos (no transferencias), confirmados, del mes en curso.
   No se puede cancelar un ingreso si el saldo quedaría negativo. La cancelación guarda estado y fecha, sin borrar.
2. **Niveles de presupuesto**: DISPONIBLE (< 80 %), PRÓXIMO AL LÍMITE (≥ 80 %), ALCANZADO (= 100 %), EXCEDIDO (> 100 %).
3. **Gastos**: para presupuestos y reportes por categoría solo cuentan los movimientos de tipo gasto;
   las transferencias se muestran aparte en el resumen mensual.
4. **Baja lógica y bloqueo** de usuario son la misma operación (estado inactivo).
5. El alta de usuarios la hace el administrador (no hay autorregistro).
6. Las transferencias se registran con la fecha del día.

## Datos de prueba y casos para probar

| Usuario | Saldo inicial | Situación |
|---|---|---|
| Facundo (id 1) | $ 99.500 | Presupuestos 11/2026: Alimentos próximo al límite, Servicios excedido, Salud disponible |
| Leandro (id 2) | $ 287.000 | Presupuesto Vivienda 11/2026 alcanzado |
| María (id 3) | $ 40.000 | Recibió una transferencia de Leandro |
| Juan (id 4) | $ 10.000 | Inactivo: no puede ingresar, su historial se conserva |

Situaciones que el sistema resuelve:

- Ingresar con contraseña incorrecta → error y opción de reintentar o volver.
- Ingresar como `juan@correo.com` → rechazado por usuario inactivo.
- Facundo registra un gasto de $ 200.000 → rechazado por saldo insuficiente.
- Facundo transfiere a su propio correo → rechazado. A `juan@correo.com` → rechazado (inactivo).
- Facundo crea un presupuesto de Alimentos para el mes actual y luego intenta crear otro igual → rechazado por duplicado.
- Registrar un gasto con fecha futura, o un importe negativo, o letras en lugar de números → se vuelve a pedir el dato.
- Admin da de alta un usuario con un DNI o correo ya existente → rechazado.
- Admin da de baja la categoría "Transporte" → deja de aparecer al registrar gastos, pero los movimientos anteriores la siguen mostrando.
- Cerrar el programa y volver a abrirlo → los datos se recuperan desde los archivos.
