/* Comandos de procesos (P3): getuid, setuid, prio, path, showenv, showvar,
   changevar, fork, ejec, ejecpri, pplano, pplanopri, splano, splanopri,
   jobs, deljobs.
   De momento estan las versiones de exec/pplano/splano de la P1:
   hay que rehacerlas segun el enunciado de la P3 (progspec + execve). */


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <pwd.h>
#include <errno.h>

#include "comun.h"
#include "ruta_p3.h"
#include "cmd_procesos_p3.h"
#include "entorno_p3.h"

static int ComprobarSegundoPlano(char *tr[])
{
    int i;
    for (i = 0; tr[i] != NULL; i++)
        if (!strcmp(tr[i], "&")) {  /* & indica segundo plano */
            tr[i] = NULL;           /* es el ultimo argumento */
            return i;               /* si solo hay un & no se ejecuta nada en pplano */
        }
    return 0;
}

void Cmd_exec(char *tr[])
{
    if (execvp(tr[0], tr) == -1)
        perror("Imposible ejecutar");
}

static void Proceso(char *tr[], int splano)
{
    pid_t pid;
    int background = splano || ComprobarSegundoPlano(tr);

    if ((pid = fork()) == -1) {
        perror("Imposible crear proceso");
        return;
    }
    if (pid == 0) {  /* proceso hijo */
        Cmd_exec(tr);
        exit(255);   /* por si falla exec */
    }
    if (!background)
        waitpid(pid, NULL, 0);
}

void Cmd_splano(char *arg[])
{
    Proceso(arg, 1);
}

void Cmd_pplano(char *arg[])
{
    Proceso(arg, 0);
}


static const char *NombreUsuario(uid_t uid)
{
    struct passwd *p = getpwuid(uid);
    return p != NULL ? p->pw_name : "???";
}

static void MostrarCredenciales(void)
{
    uid_t real = getuid(), efectiva = geteuid();

    printf("Credencial real: %d, (%s)\n", (int) real, NombreUsuario(real));
    printf("Credencial efectiva: %d, (%s)\n", (int) efectiva, NombreUsuario(efectiva));
}

void Cmd_getuid(char *tr[])
{
    (void) tr;   /* no usa argumentos */
    MostrarCredenciales();
}

void Cmd_setuid(char *tr[])
{
    uid_t uid;
    struct passwd *p;

    if (tr[0] == NULL || (!strcmp(tr[0], "-l") && tr[1] == NULL)) {
        MostrarCredenciales();
        return;
    }

    if (!strcmp(tr[0], "-l")) {                 /* setuid -l login */
        if ((p = getpwnam(tr[1])) == NULL) {
            printf("Usuario no existente %s\n", tr[1]);
            return;
        }
        uid = p->pw_uid;
    } else                                      /* setuid id */
        uid = (uid_t) atoi(tr[0]);

    if (seteuid(uid) == -1)
        perror("Imposible cambiar credencial");
}


void Cmd_prio(char *tr[])
{
    pid_t pid;
    int prio;

    if (tr[0] == NULL)   /* igual que el shell de referencia: no hace nada */
        return;
    pid = (pid_t) atoi(tr[0]);

    if (tr[1] == NULL) {                        /* prio pid: mostrar */
        /* getpriority puede devolver -1 como prioridad valida:
           la unica forma de distinguir el error es mirar errno */
        errno = 0;
        prio = getpriority(PRIO_PROCESS, pid);
        if (prio == -1 && errno != 0)
            printf("Imposible obtener prioridad de proceso %d: %s\n", (int) pid, strerror(errno));
        else
            printf("Prioridad del proceso %d es %d\n", (int) pid, prio);
        return;
    }

    /* prio pid valor: cambiar */
    if (setpriority(PRIO_PROCESS, pid, atoi(tr[1])) == -1)
        printf("Imposible cambiar la prioridad del proceso %d: %s\n", (int) pid, strerror(errno));
}


void Cmd_path(char *tr[])
{
    if (tr[0] == NULL) {                        /* sin argumentos: mostrar */
        ListarRuta();
        return;
    }

    if (!strcmp(tr[0], "-add")) {
        if (tr[1] == NULL)
            printf("uso: path -add dir\n");
        else if (!AnadirDirRuta(tr[1]))
            perror("Imposible realizar operacion -add");
    } else if (!strcmp(tr[0], "-del")) {
        if (tr[1] == NULL)
            printf("uso: path -del dir\n");
        else if (!EliminarDirRuta(tr[1]))
            printf("Imposible realizar operacion -del: %s no esta en la ruta\n", tr[1]);
    } else if (!strcmp(tr[0], "-clear"))
        VaciarRuta();
    else if (!strcmp(tr[0], "-path"))
        printf("Importados %d directorios en la ruta de busqueda\n", ImportarPATH());
    else
        printf("Argumento incorrecto %s\n", tr[0]);
}


/* Imprime un entorno: direccion_del_puntero->nombre[i]=(direccion_de_la_cadena) cadena */
static void MostrarEntorno(char **entorno, const char *nombre)
{
    int i;

    for (i = 0; entorno[i] != NULL; i++)
        printf("%p->%s[%d]=(%p) %s\n",
               (void *) &entorno[i], nombre, i, (void *) entorno[i], entorno[i]);
}

void Cmd_showenv(char *tr[])
{
    if (tr[0] == NULL)
        MostrarEntorno(Arg3Main(), "main arg3");
    else if (!strcmp(tr[0], "-environ"))
        MostrarEntorno(environ, "environ");
    else if (!strcmp(tr[0], "-addr")) {
        /* valor (a donde apuntan) y direccion (donde estan guardados) */
        printf("environ:   %p (almacenado en %p)\n", (void *) environ, (void *) &environ);
        printf("main arg3: %p (almacenado en %p)\n", (void *) Arg3Main(), (void *) DirArg3Main());
    } else
        printf("Uso: showenv [-environ|-addr]\n");
}

void Cmd_showvar(char *tr[])
{
    char **e;
    char *valor;
    int pos;

    if (tr[0] == NULL) {          /* sin variable: igual que showenv */
        Cmd_showenv(tr);
        return;
    }

    /* La misma variable buscada de tres formas. Solo se imprime donde se encuentra */
    e = Arg3Main();
    if ((pos = BuscarVariable(tr[0], e)) != -1)
        printf("Con arg3 main %s(%p) @%p\n", e[pos], (void *) e[pos], (void *) &e[pos]);

    e = environ;
    if ((pos = BuscarVariable(tr[0], e)) != -1)
        printf("  Con environ %s(%p) @%p\n", e[pos], (void *) e[pos], (void *) &e[pos]);

    /* getenv devuelve un puntero al VALOR, justo despues del '=' */
    if ((valor = getenv(tr[0])) != NULL)
        printf("   Con getenv %s(%p)\n", valor, (void *) valor);
}

void Cmd_changevar(char *tr[])
{
    int r;

    if (tr[0] == NULL || tr[1] == NULL || tr[2] == NULL) {
        printf("Uso: changevar [-a|-e|-p] var valor\n");
        return;
    }

    if (!strcmp(tr[0], "-a"))
        r = CambiarVariable(tr[1], tr[2], Arg3Main());
    else if (!strcmp(tr[0], "-e"))
        r = CambiarVariable(tr[1], tr[2], environ);
    else if (!strcmp(tr[0], "-p"))
        r = CambiarVariablePutenv(tr[1], tr[2]);
    else {
        printf("Uso: changevar [-a|-e|-p] var valor\n");
        return;
    }

    if (r == -1)
        perror("Imposible cambiar variable");
}