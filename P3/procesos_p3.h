#ifndef PROCESOS_P3_H
#define PROCESOS_P3_H

#include <sys/types.h>

/* Lista de los procesos que el shell lanza en SEGUNDO PLANO (splano, splanopri).
   La prioridad no se guarda: puede cambiar, y se pide con getpriority al listar. */

typedef enum {
    ACTIVO,
    TERMINADO,   /* acabo con exit: guardamos su valor de salida */
    SENALADO,    /* lo mato una senal: guardamos la senal */
    PARADO       /* esta parado (SIGSTOP, Ctrl-Z...): guardamos la senal */
} tEstado;

/* Anade el proceso pid (estado ACTIVO). tr es su linea de comando. 1 OK, 0 error */
int  InsertarProceso(pid_t pid, char *tr[]);

void ListarProcesos(void);

/* Vacia la lista entera. Para atexit (y, mas adelante, para el hijo de fork) */
void VaciarListaProcesos(void);

/* Pregunta a waitpid (sin bloquearse) si algun proceso ha cambiado de estado */
void ActualizarProcesos(void);

/* Quita de la lista (no los mata) los procesos que esten en ese estado */
void BorrarProcesos(tEstado estado);

#endif