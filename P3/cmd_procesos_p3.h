#ifndef CMD_PROCESOS_P3_H
#define CMD_PROCESOS_P3_H

void Cmd_getuid(char *tr[]);
void Cmd_setuid(char *tr[]);
void Cmd_prio(char *tr[]);
void Cmd_path(char *tr[]);
void Cmd_showenv(char *tr[]);
void Cmd_showvar(char *tr[]);
void Cmd_changevar(char *tr[]);
void Cmd_fork(char *tr[]);
void Cmd_ejec(char *tr[]);
void Cmd_ejecpri(char *tr[]);
void Cmd_pplano(char *tr[]);
void Cmd_pplanopri(char *tr[]);
void Cmd_splano(char *tr[]);
void Cmd_jobs(char *tr[]);
void Cmd_splanopri(char *tr[]);
void Cmd_deljobs(char *tr[]);

#endif
