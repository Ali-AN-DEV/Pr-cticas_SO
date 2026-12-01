#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "comun.h"
#include "ruta_p3.h"

/* Array dinamico de cadenas (copias propias con strdup) */
static char **dirs = NULL;
static int   ndirs = 0;
static int   capacidad = 0;

int AnadirDirRuta(const char *dir)
{
    char **nuevo;
    char  *copia;

    if (ndirs == capacidad) {
        int nuevaCap = capacidad == 0 ? 8 : capacidad * 2;
        if ((nuevo = realloc(dirs, nuevaCap * sizeof(char *))) == NULL)
            return 0;
        dirs = nuevo;
        capacidad = nuevaCap;
    }
    if ((copia = strdup(dir)) == NULL)
        return 0;
    dirs[ndirs++] = copia;
    return 1;
}

int EliminarDirRuta(const char *dir)
{
    int i;

    for (i = 0; i < ndirs; i++)
        if (!strcmp(dirs[i], dir)) {
            free(dirs[i]);
            /* desplazamos el resto una posicion para no dejar huecos */
            memmove(&dirs[i], &dirs[i + 1], (ndirs - i - 1) * sizeof(char *));
            ndirs--;
            return 1;
        }
    return 0;
}

void VaciarRuta(void)
{
    int i;

    for (i = 0; i < ndirs; i++)
        free(dirs[i]);
    ndirs = 0;
}

int ImportarPATH(void)
{
    char *path = getenv("PATH"), *copia, *dir;
    int n = 0;

    if (path == NULL)
        return 0;
    /* strtok modifica la cadena: NUNCA sobre lo que devuelve getenv */
    if ((copia = strdup(path)) == NULL)
        return 0;
    for (dir = strtok(copia, ":"); dir != NULL; dir = strtok(NULL, ":"))
        n += AnadirDirRuta(dir);
    free(copia);
    return n;
}

void ListarRuta(void)
{
    int i;

    for (i = 0; i < ndirs; i++)
        printf("%s\n", dirs[i]);
}

void LiberarRuta(void)
{
    VaciarRuta();
    free(dirs);
    dirs = NULL;
    capacidad = 0;
}

const char *BuscarEjecutable(const char *nombre)
{
    static char ruta[MAXNOMBRE];
    int i;

    if (nombre == NULL)
        return NULL;
    if (strchr(nombre, '/') != NULL)    /* ruta absoluta o relativa: no se busca */
        return nombre;

    for (i = 0; i < ndirs; i++) {
        snprintf(ruta, sizeof(ruta), "%s/%s", dirs[i], nombre);
        if (access(ruta, X_OK) == 0)
            return ruta;
    }
    return NULL;
}
