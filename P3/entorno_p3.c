#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "entorno_p3.h"


/* Direccion del tercer argumento de main. Ese argumento vive en la pila
   de main, y main no termina mientras el shell funciona: sigue siendo valida. */
static char ***arg3 = NULL;
/* Cadenas "var=valor" que crea changevar. putenv NO copia la cadena:
   el entorno se queda con nuestro puntero, asi que no se pueden liberar
   mientras se usan. Las apuntamos aqui y se liberan al salir del shell. */
static char **creadas = NULL;
static int ncreadas = 0;

void GuardarArg3Main(char ***dir)
{
    arg3 = dir;
}

char **Arg3Main(void)
{
    return *arg3;
}

char ***DirArg3Main(void)
{
    return arg3;
}

int BuscarVariable(const char *var, char *e[])
{
    size_t len = strlen(var);
    int pos;

    /* Tiene que empezar por el nombre y justo despues un '='
       (asi "HOM" no encuentra "HOME=...") */
    for (pos = 0; e[pos] != NULL; pos++)
        if (strncmp(e[pos], var, len) == 0 && e[pos][len] == '=')
            return pos;
    return -1;
}
/* Crea "var=valor" con malloc y la apunta en creadas */
static char *NuevaCadena(const char *var, const char *valor)
{
    char *cad, **aux;

    if ((aux = realloc(creadas, (ncreadas + 1) * sizeof(char *))) == NULL)
        return NULL;
    creadas = aux;
    if ((cad = malloc(strlen(var) + strlen(valor) + 2)) == NULL)   /* +2: '=' y '\0' */
        return NULL;
    sprintf(cad, "%s=%s", var, valor);
    creadas[ncreadas++] = cad;
    return cad;
}

int CambiarVariable(const char *var, const char *valor, char *e[])
{
    int pos;
    char *cad;

    if ((pos = BuscarVariable(var, e)) == -1) {
        errno = ENOENT;           /* "No such file or directory", como la referencia */
        return -1;
    }
    if ((cad = NuevaCadena(var, valor)) == NULL)
        return -1;
    e[pos] = cad;                 /* solo cambia el PUNTERO de esa casilla */
    return pos;
}

int CambiarVariablePutenv(const char *var, const char *valor)
{
    char *cad;

    if ((cad = NuevaCadena(var, valor)) == NULL)
        return -1;
    return putenv(cad) == 0 ? 0 : -1;
}

void LiberarEntorno(void)
{
    int i;

    for (i = 0; i < ncreadas; i++)
        free(creadas[i]);
    free(creadas);
}