#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/resource.h>
#include <signal.h> //para jobs
#include <sys/wait.h>

#include "procesos_p3.h"


typedef struct tProceso {
    pid_t pid;
    time_t lanzamiento;        /* fecha y hora en que se lanzo */
    uid_t uid;                 /* usuario que lo lanzo (credencial efectiva) */
    tEstado estado;
    int valor;                 /* valor de exit, o numero de senal, segun el estado */
    char *linea;               /* linea de comando (copia propia, con malloc) */
    struct tProceso *siguiente;
} tProceso;

static tProceso *lista = NULL;

/* ---- Nombre de una senal (de ayudaP3.txt) ---- */

struct SEN {
    char *nombre;
    int senal;
};

static struct SEN sigstrnum[] = {
    {"HUP", SIGHUP}, {"INT", SIGINT}, {"QUIT", SIGQUIT}, {"ILL", SIGILL},
    {"TRAP", SIGTRAP}, {"ABRT", SIGABRT}, {"BUS", SIGBUS}, {"FPE", SIGFPE},
    {"KILL", SIGKILL}, {"USR1", SIGUSR1}, {"SEGV", SIGSEGV}, {"USR2", SIGUSR2},
    {"PIPE", SIGPIPE}, {"ALRM", SIGALRM}, {"TERM", SIGTERM}, {"CHLD", SIGCHLD},
    {"CONT", SIGCONT}, {"STOP", SIGSTOP}, {"TSTP", SIGTSTP}, {"TTIN", SIGTTIN},
    {"TTOU", SIGTTOU}, {"URG", SIGURG}, {"XCPU", SIGXCPU}, {"XFSZ", SIGXFSZ},
    {"VTALRM", SIGVTALRM}, {"PROF", SIGPROF}, {"WINCH", SIGWINCH},
    {"IO", SIGIO}, {"SYS", SIGSYS},
    {NULL, -1}
};

static char *NombreSenal(int sen)
{
    int i;

    for (i = 0; sigstrnum[i].nombre != NULL; i++)
        if (sigstrnum[i].senal == sen)
            return sigstrnum[i].nombre;
    return "SIGUNKNOWN";
}

/* Junta tr[0] tr[1] ... en una sola cadena separada por espacios */
static char *UnirLinea(char *tr[])
{
    size_t tam = 1;            /* el '\0' del final */
    char *linea;
    int i;

    for (i = 0; tr[i] != NULL; i++)
        tam += strlen(tr[i]) + 1;
    if ((linea = malloc(tam)) == NULL)
        return NULL;
    linea[0] = '\0';
    for (i = 0; tr[i] != NULL; i++) {
        if (i > 0)
            strcat(linea, " ");
        strcat(linea, tr[i]);
    }
    return linea;
}

int InsertarProceso(pid_t pid, char *tr[])
{
    tProceso *nuevo, *p;

    if ((nuevo = malloc(sizeof(tProceso))) == NULL)
        return 0;
    if ((nuevo->linea = UnirLinea(tr)) == NULL) {
        free(nuevo);
        return 0;
    }
    nuevo->pid = pid;
    nuevo->lanzamiento = time(NULL);
    nuevo->uid = geteuid();
    nuevo->estado = ACTIVO;
    nuevo->valor = 0;
    nuevo->siguiente = NULL;

    if (lista == NULL)                 /* se anade al final: orden de lanzamiento */
        lista = nuevo;
    else {
        for (p = lista; p->siguiente != NULL; p = p->siguiente)
            ;
        p->siguiente = nuevo;
    }
    return 1;
}

void ActualizarProcesos(void)
{
    tProceso *p;
    int status;

    for (p = lista; p != NULL; p = p->siguiente) {
        /* Si ya termino no puede cambiar mas (y waitpid solo avisa una vez) */
        if (p->estado == TERMINADO || p->estado == SENALADO)
            continue;

        /* WNOHANG:    no bloquearse si no ha cambiado nada (devuelve 0)
           WUNTRACED:  avisar tambien si se ha PARADO
           WCONTINUED: avisar tambien si se ha REANUDADO
           status solo vale algo si waitpid devuelve el pid */
        if (waitpid(p->pid, &status, WNOHANG | WUNTRACED | WCONTINUED) != p->pid)
            continue;

        if (WIFEXITED(status)) {
            p->estado = TERMINADO;
            p->valor = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            p->estado = SENALADO;
            p->valor = WTERMSIG(status);
        } else if (WIFSTOPPED(status)) {
            p->estado = PARADO;
            p->valor = WSTOPSIG(status);
        } else if (WIFCONTINUED(status)) {
            p->estado = ACTIVO;
            p->valor = 0;
        }
    }
}

void ListarProcesos(void)
{
    static const char *nombres[] = {"ACTIVO", "TERMINADO", "SENALADO", "PARADO"};
    tProceso *p;
    struct passwd *pw;
    char fecha[32], valor[16];

    for (p = lista; p != NULL; p = p->siguiente) {
        pw = getpwuid(p->uid);
        strftime(fecha, sizeof(fecha), "%Y/%m/%d %H:%M:%S", localtime(&p->lanzamiento));

        /* terminado o activo: el valor de exit; senalado o parado: la senal */
        if (p->estado == SENALADO || p->estado == PARADO)
            snprintf(valor, sizeof(valor), "%s", NombreSenal(p->valor));
        else
            snprintf(valor, sizeof(valor), "%03d", p->valor);

        /* la prioridad se pide AHORA; si el proceso ya no existe,
           getpriority falla y devuelve -1 (igual que la referencia) */
        printf("%6d %11s p=%d %s %s (%s) %s\n", (int) p->pid,
               pw != NULL ? pw->pw_name : "???",
               getpriority(PRIO_PROCESS, p->pid), fecha,
               nombres[p->estado], valor, p->linea);
    }
}

void VaciarListaProcesos(void)
{
    tProceso *p = lista, *sig;

    while (p != NULL) {
        sig = p->siguiente;
        free(p->linea);
        free(p);
        p = sig;
    }
    lista = NULL;
}

void BorrarProcesos(tEstado estado)
{
    tProceso *p = lista, *anterior = NULL, *sig;

    while (p != NULL) {
        sig = p->siguiente;          /* guardarlo antes de liberar p */
        if (p->estado == estado) {
            if (anterior == NULL)    /* era el primero: la lista empieza en el siguiente */
                lista = sig;
            else                     /* el anterior se salta a p */
                anterior->siguiente = sig;
            free(p->linea);
            free(p);
        } else
            anterior = p;
        p = sig;
    }
}