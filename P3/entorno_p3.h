#ifndef ENTORNO_P3_H
#define ENTORNO_P3_H

/* environ la define la libreria de C; aqui solo decimos que existe */
extern char **environ;

/* main nos da &envp (la direccion de su tercer argumento) */
void   GuardarArg3Main(char ***dir);
char **Arg3Main(void);      /* el valor de envp: a donde apunta */
char ***DirArg3Main(void);  /* donde esta guardado envp */

/* Posicion de "var=..." en el entorno e, o -1 si no esta */
int BuscarVariable(const char *var, char *e[]);

/* Cambia var en el array e, sin putenv. Si no existe no la crea: -1 */
int CambiarVariable(const char *var, const char *valor, char *e[]);

/* Cambia var con putenv (si no existe, la crea). -1 si hay error */
int CambiarVariablePutenv(const char *var, const char *valor);

/* Libera las cadenas creadas por changevar. Para atexit */
void LiberarEntorno(void);

#endif