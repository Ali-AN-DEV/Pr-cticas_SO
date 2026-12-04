/*
 * Sistemas Operativos - P3
 * Autores:
 *   Ruben Varela Tarrio - ruben.varela.tarrio@udc.es
 *   Ali Abu-afash Nayef - ali.nayef@udc.es
 */

#include <stdio.h>
#include <stdlib.h>
#include "comun.h"
#include "memoria_p2.h"
#include "tabla_p1.h"
#include "ruta_p3.h"
#include "shell.h"
#include "entorno_p3.h"
#include "procesos_p3.h"


int main(int argc, char *argv[], char *envp[])
{
    char entrada[MAXENTRADA];

    (void) argc;   /* de momento no usamos argc ni argv */
    (void) argv;
    GuardarArg3Main(&envp);

    InicializarTabla();
    atexit(LiberarTabla);
    inicializarLista();
    atexit(liberarLista);
    atexit(LiberarRuta);
    atexit(LiberarEntorno);
    atexit(VaciarListaProcesos);

    while (1) {
        printf("-> ");
        /* Con ctrl+D fgets devuelve NULL: si no lo comprobamos, el bucle
           reprocesaria el buffer anterior infinitamente. */
        if (fgets(entrada, MAXENTRADA, stdin) == NULL) {
            printf("\n");
            break;
        }
        ProcesarEntrada(entrada);
    }
    return 0;
}
