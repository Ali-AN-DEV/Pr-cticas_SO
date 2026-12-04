/* Comandos de procesos (P3): getuid, setuid, prio, path, showenv, showvar,
   changevar, fork, ejec, ejecpri, pplano, pplanopri, splano, splanopri,
   jobs, deljobs. */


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
#include "procesos_p3.h"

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

    if (setuid(uid) == -1)
        perror("Imposible cambiar credencial");
}


void Cmd_prio(char *tr[])
{
    pid_t pid;
    int prio;

    /* sin pid: el del propio shell (como el shell de referencia) */
    pid = tr[0] == NULL ? getpid() : (pid_t) atoi(tr[0]);

    if (tr[0] == NULL || tr[1] == NULL) {       /* prio [pid]: mostrar */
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
            printf("Imposible realizar operacion -add: %s\n", strerror(EFAULT));
        else if (!AnadirDirRuta(tr[1]))
            perror("Imposible realizar operacion -add");
    } else if (!strcmp(tr[0], "-del")) {
        /* como la referencia: si dir no esta en la ruta, no dice nada */
        if (tr[1] == NULL)
            printf("Imposible realizar operacion -del: %s\n", strerror(ENOENT));
        else
            EliminarDirRuta(tr[1]);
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


/* ---------------- fork ---------------- */

void Cmd_fork(char *tr[])
{
    pid_t pid;

    (void) tr;   /* no usa argumentos */
    /* Vaciamos el buffer de stdout ANTES del fork: si no, lo que quedase
       pendiente estaria copiado en el hijo y se imprimiria dos veces */
    fflush(stdout);
    if ((pid = fork()) == -1)
        perror("Imposible hacer fork");
    else if (pid == 0) {
        /* los procesos de la lista son hijos del PADRE, no de este
           nuevo shell: no puede esperarlos, asi que vacia su copia */
        VaciarListaProcesos();
        printf("ejecutando proceso %d\n", (int) getpid());
    } else
        waitpid(pid, NULL, 0);
}

/* ---------------- progspec: ejec, ejecpri ---------------- */

/* Ejecuta, SIN crear proceso, el progspec  [VAR1 VAR2 ...] prog [args...]
   - VAR1, VAR2...: mientras las palabras sean variables que existen en
     environ, se meten (con su valor) en un entorno nuevo, y solo con ellas
     se ejecuta prog. Si no hay ninguna, prog hereda environ completo.
   - prog se busca en la ruta del shell (comando path), salvo que tenga '/'.
   - si cambiarPrio, antes se pone la prioridad del proceso a prio.
   - msg es el texto de los errores: la referencia usa "Imposible ejecutar"
     en ejec y "No ejecutado" en el hijo de pplano/splano.
   Si todo va bien NO vuelve (execve sustituye el programa). Si vuelve,
   ya ha mostrado el error.                                               */
static void EjecutarProgspec(char *tr[], int cambiarPrio, int prio, const char *msg)
{
    char *entorno[MAXENTRADA / 2];   /* como mucho tantas como palabras */
    const char *ruta;
    int i, nvars = 0, pos;

    for (i = 0; tr[i] != NULL && (pos = BuscarVariable(tr[i], environ)) != -1; i++)
        entorno[nvars++] = environ[pos];   /* "VAR=valor" tal cual esta en environ */
    entorno[nvars] = NULL;

    if (tr[i] == NULL) {                   /* no hay programa */
        printf("%s: %s\n", msg, strerror(EFAULT));
        return;
    }
    if ((ruta = BuscarEjecutable(tr[i])) == NULL) {
        printf("%s: %s\n", msg, strerror(ENOENT));
        return;
    }
    if (cambiarPrio && setpriority(PRIO_PROCESS, 0, prio) == -1) {   /* 0 = este proceso */
        int err = errno;                    /* perror puede cambiar errno */
        perror("Imposible cambiar prioridad");
        errno = err;
        perror(msg);                        /* la referencia muestra los dos */
        return;
    }

    /* execve tira el buffer de stdout sin escribirlo: lo vaciamos antes */
    fflush(stdout);
    execve(ruta, &tr[i], nvars > 0 ? entorno : environ);
    perror(msg);
}

void Cmd_ejec(char *tr[])
{
    EjecutarProgspec(tr, 0, 0, "Imposible ejecutar");
}

void Cmd_ejecpri(char *tr[])
{
    if (tr[0] == NULL)   /* como la referencia: sin argumentos no hace nada */
        return;
    EjecutarProgspec(tr + 1, 1, atoi(tr[0]), "Imposible ejecutar");
}

/* ---------------- pplano, pplanopri (y splano provisional) ---------------- */

/* Crea un proceso hijo que ejecuta el progspec tr. Si esperar, el shell
   espera a que termine (primer plano); si no, sigue (segundo plano). */
static void CrearProceso(char *tr[], int cambiarPrio, int prio, int esperar)
{
    pid_t pid;

    fflush(stdout);              /* que el hijo no herede salida pendiente */
    if ((pid = fork()) == -1) {
        perror("Imposible crear proceso");
        return;
    }
    if (pid == 0) {              /* hijo: si execve va bien, no vuelve */
        EjecutarProgspec(tr, cambiarPrio, prio, "No ejecutado");
        exit(255);               /* exec fallo: el hijo NO puede seguir como shell */
    }
    if (esperar)
        waitpid(pid, NULL, 0);
    /* Para splano: en segundo plano hay que anadir pid a la lista de jobs */
    else if (!InsertarProceso(pid, tr)) /* segundo plano: apuntarlo y seguir */
        perror("Imposible anadir el proceso a la lista");
}

void Cmd_pplano(char *tr[])
{
    CrearProceso(tr, 0, 0, 1);
}

void Cmd_pplanopri(char *tr[])
{
    if (tr[0] == NULL)           /* como la referencia: sin argumentos no hace nada */
        return;
    CrearProceso(tr + 1, 1, atoi(tr[0]), 1);
}

void Cmd_splano(char *tr[])
{
    CrearProceso(tr, 0, 0, 0);   /* esperar = 0: segundo plano */
}


void Cmd_splanopri(char *tr[])
{
    if (tr[0] == NULL)           /* como la referencia: sin argumentos no hace nada */
        return;
    CrearProceso(tr + 1, 1, atoi(tr[0]), 0);   /* cambiar prio en el hijo, sin esperar */
}

/* ---------------- jobs ---------------- */

void Cmd_jobs(char *tr[])
{
    (void) tr;
    ActualizarProcesos();        /* primero actualizar los estados, luego mostrar */
    ListarProcesos();
}

void Cmd_deljobs(char *tr[])
{
    int i;

    ActualizarProcesos();
    for (i = 0; tr[i] != NULL; i++) {   /* como la referencia: otras opciones se ignoran */
        if (!strcmp(tr[i], "-term"))
            BorrarProcesos(TERMINADO);
        else if (!strcmp(tr[i], "-sig"))
            BorrarProcesos(SENALADO);
    }
    ListarProcesos();                     /* y muestra lo que queda */
}
