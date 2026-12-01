#ifndef RUTA_P3_H
#define RUTA_P3_H

/* Ruta de busqueda del shell (comando path): lista de directorios donde
   se buscan los ejecutables. Empieza vacia, como en el shell de referencia. */

int  AnadirDirRuta(const char *dir);   /* al final; admite repetidos. 1 OK, 0 error */
int  EliminarDirRuta(const char *dir); /* quita la 1a aparicion. 1 si estaba, 0 si no */
void VaciarRuta(void);
int  ImportarPATH(void);               /* anade los dirs de $PATH; devuelve cuantos */
void ListarRuta(void);
void LiberarRuta(void);                /* pensada para atexit */

/* Para la ejecucion de programas (ejec, pplano, splano...):
   si nombre tiene '/', se devuelve tal cual; si no, se busca en la ruta
   un fichero ejecutable con ese nombre. Devuelve un puntero a un buffer
   estatico (se machaca en la siguiente llamada) o NULL si no lo encuentra. */
const char *BuscarEjecutable(const char *nombre);

#endif
