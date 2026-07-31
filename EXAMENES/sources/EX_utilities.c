/*******************************************/
/*  EXAMINER:                              */
/*                                         */
/*    General Routines                     */
/*    The Examiner                         */
/*    Author: Francisco J. Torres-Rojas    */        
/*******************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libpq-fe.h>
#include <unistd.h>
#include <gtk/gtk.h>
#include <sys/stat.h>
#include <time.h>
#include <dirent.h>
#include <errno.h>
#include "examiner.h"

/******************/
/* Default Values */
/******************/
char * tickets_default     = "BOLETOS_BASE=1 \nBOLETOS_EJERCICIO=0 \nMIN_BOLETOS=0 \nMAX_BOLETOS=20 \nMIN_P=0.0 \nMAX_P=1.0 \nBOLETOS_P_1=0 \nBOLETOS_P_2=0 \nMIN_RPB=0.0 \nMAX_RPB=1.0 \nBOLETOS_RPB_1=0 \nBOLETOS_RPB_2=0 \nMIN_DIAS=0 \nMAX_DIAS=730 \nBOLETOS_DIAS_1=0 \nBOLETOS_DIAS_2=0 \nMIN_USOS=0 \nMAX_USOS=200 \nBOLETOS_USOS_1=0 \nBOLETOS_USOS_2=0 \nB_DIFICULTAD=0 \nB_DISCRIMINACION=0 \nB_NOVEDAD=0 \nB_USOS=0 \nM_DIFICULTAD=0.0 \nM_DISCRIMINACION=0.0 \nM_NOVEDAD=0.0 \nM_USOS=0.0";
char * interaction_default = "PROGRAMA=0 \nDECORACION=0";
char * update_default      = "REPORT_UPDATE=1 \nTIMEOUT=3";
char * Beamer_default      = "ESTILO=18 COLOR=4 FONT=1 SIZE=1 ASPECTO=0";

/* Local Prototypes */
char * extractstring(char * marker, char * string);
int  retrieves_update          (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_beamer          (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_tickets         (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_configured      (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_latex_2_pdf     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_epstopdf        (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_pdf_display     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_reports_display (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_school          (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_backup_date     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_gnuplot         (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_xterm           (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_institution     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_instructions    (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_interaction     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_oath            (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_program         (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_backup_path     (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_exams_path      (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_figures_path    (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_reports_path    (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_latex_path      (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_ruta_gnuplot    (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_figures_used    (struct PARAMETROS_EXAMINER * p, char * parameter_string);
int  retrieves_packages        (struct PARAMETROS_EXAMINER * p, char * parameter_string);
void update_config_file        (struct PARAMETROS_EXAMINER * p);
void update_progress_bar       (GtkWidget *PB, long double F);

extern PGconn * EX_connect_data_base (struct PARAMETROS_EXAMINER * p)
{
  int N_DB;
  int Current_DB;
  char dbName      [1024]  = DEFAULT_DB_NAME;
  char description [1024] = DEFAULT_DB_DESCRIPTION;
  char conninfo    [1024] = DEFAULT_DB_CONNINFO;
  PGconn *DATABASE = NULL;

  N_DB       = EX_N_data_bases(p);
  Current_DB = EX_current_data_base(p);
  EX_DB_info (Current_DB, dbName, description, conninfo);
  strcpy (p->dbName,        dbName);
  strcpy (p->dbDescription, description);
  strcpy (p->dbconninfo,    conninfo);
  
  if (Current_DB >= 0)
     DATABASE = PQconnectdb(conninfo);
  else
     DATABASE = PQsetdb(NULL, NULL, NULL, NULL, DEFAULT_DB_NAME);
  
  return (DATABASE);
}

extern PGconn * EX_connect_TMP_data_base (int k)
{
  PGconn *DATABASE = NULL;
  char dbName      [300]  = DEFAULT_DB_NAME;
  char description [4000] = DEFAULT_DB_DESCRIPTION;
  char conninfo    [1024] = DEFAULT_DB_CONNINFO;

  EX_DB_info (k, dbName, description, conninfo);
  DATABASE = PQconnectdb(conninfo);
  
  return (DATABASE);
}

extern int EX_N_data_bases (struct PARAMETROS_EXAMINER * p)
{
  char * home_directory;
  char database_file[1024];
  char * database_string;
  char * database_substring;
  int N_DB;
   
  home_directory = getenv ("HOME");
  sprintf (database_file, "%s/%s/%s", home_directory, EXAMINER_CONFIG_PATH, DATABASE_FILE);
  database_string = load_file (database_file);

  N_DB = 0;
  if (database_string)
     {
      database_substring = extractstring("N", database_string);
      N_DB = atoi(database_substring);
      free(database_substring);
      free(database_string);
     }

  p->N_databases = N_DB;
  return (N_DB);
}

extern int EX_current_data_base (struct PARAMETROS_EXAMINER * p)
{
  char * home_directory;
  char database_file[1024];
  char * database_string;
  char * database_substring;
  int current;
 
  home_directory = getenv ("HOME");
  sprintf (database_file, "%s/%s/%s", home_directory, EXAMINER_CONFIG_PATH, DATABASE_FILE);
  database_string = load_file (database_file);
  
  current = -1;
  if (database_string)
     {
      database_substring = extractstring("CURRENT", database_string);
      current = atoi(database_substring);
      free(database_substring);
      free(database_string);
     }

  p->Current_DB = current;
  return (current);
}

extern void EX_DB_info (int k, char * dbName, char * description, char * conninfo)
{
  char * home_directory;
  char database_file[1024];
  char * database_string;
  char * database_substring;
  char string_key [100];
  int local;
  
  home_directory = getenv ("HOME");
  sprintf (database_file, "%s/%s/%s", home_directory, EXAMINER_CONFIG_PATH, DATABASE_FILE);
  database_string = load_file (database_file);
  
  if (database_string && k>= 0)
     {
      sprintf (string_key, "DESC%03d", k);
      database_substring = extractstring(string_key, database_string);
      strcpy (description, database_substring);
      free(database_substring);

      sprintf (string_key, "LOCAL%03d", k);
      database_substring = extractstring(string_key, database_string);
      local = atoi(database_substring);
      free(database_substring);

      if (local)
	 {
	  sprintf (string_key, "DBNAME%03d", k);
          database_substring = extractstring(string_key, database_string);
          strcpy (dbName, database_substring);
	  sprintf(conninfo,"dbname = '%s'",dbName);
          free(database_substring);
	 }
      else
	 {
	  sprintf (string_key, "DBEXT%03d", k);
          database_substring = extractstring(string_key, database_string);
          strcpy (dbName, "**EXTERNAL**");
	  strcpy (conninfo, database_substring);
          free(database_substring);
	 }

      free(database_string);
     }
  else
     {
      strcpy(dbName,      DEFAULT_DB_NAME); 
      strcpy(description, DEFAULT_DB_DESCRIPTION); 
      strcpy(conninfo,    DEFAULT_DB_CONNINFO); 
     }
}

/****************************************/
/* Loads parameters from config file.   */
/* If it doesn't exist, default values  */
/* are used and the config file is      */
/* created.                             */
/****************************************/
extern void load_parameters_EXAMINER (struct PARAMETROS_EXAMINER * p)
{
  int changes;
  char * parameter_string;

  char * home_directory;
  char parameter_file[1024];
   
  home_directory = getenv ("HOME");
  sprintf (parameter_file, "%s/%s/%s", home_directory, EXAMINER_CONFIG_PATH, PARAMETER_FILE);
  parameter_string = load_file (parameter_file);
  
  changes = 0;
  
  changes += retrieves_configured      (p, parameter_string); /*  indicador de configuración */
  changes += retrieves_interaction     (p, parameter_string); /*  forma de interaccion y decoración */
  changes += retrieves_reports_display (p, parameter_string); /*  indicador de desplegar rutas de reportes */
  changes += retrieves_update          (p, parameter_string); /*  indicador de reportar actualizaciones */
  changes += retrieves_tickets         (p, parameter_string); /*  parámetros de asignación de boletos */
  changes += retrieves_latex_2_pdf     (p, parameter_string); /*  comando para convertir LATEX en PDF */
  changes += retrieves_pdf_display     (p, parameter_string); /*  comando para desplegar PDF */
  changes += retrieves_epstopdf        (p, parameter_string); /*  comando para convertir EPS a PDF */
  changes += retrieves_gnuplot         (p, parameter_string); /*  comando asociado a gnuplot */
  changes += retrieves_xterm           (p, parameter_string); /*  comando asociado a xterm */
  changes += retrieves_exams_path      (p, parameter_string); /*  ruta de exámenes */
  changes += retrieves_figures_used    (p, parameter_string); /*  indicador de uso de figuras */
  changes += retrieves_figures_path    (p, parameter_string); /*  ruta de figuras */
  changes += retrieves_reports_path    (p, parameter_string); /*  ruta de reportes */
  changes += retrieves_latex_path      (p, parameter_string); /*  ruta de fuentes de latex */
  changes += retrieves_ruta_gnuplot    (p, parameter_string); /*  ruta de fuentes de gnuplot */
  changes += retrieves_backup_path     (p, parameter_string); /*  ruta de respaldos */
  changes += retrieves_institution     (p, parameter_string); /*  nombre de institucion */
  changes += retrieves_school          (p, parameter_string); /*  nombre de escuela */
  changes += retrieves_program         (p, parameter_string); /*  nombre de programa */
  changes += retrieves_instructions    (p, parameter_string); /*  instrucciones */
  changes += retrieves_oath            (p, parameter_string); /*  juramento */
  changes += retrieves_packages        (p, parameter_string); /*  paquetes de Latex */
  changes += retrieves_beamer          (p, parameter_string); /*  parámetros de Beamer */
  changes += retrieves_backup_date     (p, parameter_string); /*  fecha último respaldo */

  if (changes) update_config_file(p);

  if (parameter_string) free(parameter_string);
}

int retrieves_tickets (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;
    
  parameter_substring = extractstring("BOLETOS", string);
  if (!parameter_substring)
     {
      change = 1;
      parameter_substring = tickets_default;
     }

  sscanf (parameter_substring, "BOLETOS_BASE=%d BOLETOS_EJERCICIO=%d MIN_BOLETOS=%d MAX_BOLETOS=%d MIN_P=%Lf MAX_P=%Lf BOLETOS_P_1=%d BOLETOS_P_2=%d MIN_RPB=%Lf MAX_RPB=%Lf BOLETOS_RPB_1=%d BOLETOS_RPB_2=%d MIN_DIAS=%d MAX_DIAS=%d NO_USADA_PROP=%Lf BOLETOS_DIAS_1=%d BOLETOS_DIAS_2=%d MIN_USOS=%d MAX_USOS=%d BOLETOS_USOS_1=%d BOLETOS_USOS_2=%d B_DIFICULTAD=%d B_DISCRIMINACION=%d B_NOVEDAD=%d B_USOS=%d M_DIFICULTAD=%Lf M_DISCRIMINACION=%Lf M_NOVEDAD=%Lf M_USOS=%Lf",
	  &p->boletos_base,
	  &p->boletos_ejercicio,
	  &p->min_boletos, &p->max_boletos,
	  &p->min_p,    &p->max_p,    &p->boletos_p_1,    &p->boletos_p_2,
	  &p->min_Rpb,  &p->max_Rpb,  &p->boletos_Rpb_1,  &p->boletos_Rpb_2,
	  &p->min_dias, &p->max_dias, &p->no_usada_prop, &p->boletos_dias_1, &p->boletos_dias_2,
	  &p->min_usos, &p->max_usos, &p->boletos_usos_1, &p->boletos_usos_2,
	  &p->b_dificultad, &p->b_discriminacion, &p->b_novedad, &p->b_usos,
	  &p->m_dificultad, &p->m_discriminacion, &p->m_novedad, &p->m_usos);

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_interaction (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;
  
  parameter_substring = extractstring("INTER", string);
  if (!parameter_substring)
     {
      change = 1;
      parameter_substring = interaction_default;
     }
  
  sscanf (parameter_substring, "PROGRAMA=%d DECORACION=%d",
	  &p->programa,
	  &p->decoracion);

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_reports_display (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("DISREP", string);
  if (parameter_substring)
     p->despliega_reportes = atoi(parameter_substring);
  else
     {
      change = 1;
      p->despliega_reportes = 1;
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_update (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("UPDATE", string);
  if (!parameter_substring)
     {
      change = 1;
      parameter_substring = update_default;
     }

  sscanf (parameter_substring, "REPORT_UPDATE=%d TIMEOUT=%d",
	  &p->report_update,
	  &p->timeout);

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_configured (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("CONFIG", string);
  if (parameter_substring)
     p->configurado = atoi(parameter_substring);
  else
     {
      change = 1;
      p->configurado = 0;
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_latex_2_pdf (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("LATEXPDF", string);
  if (parameter_substring)
     strcpy (p->latex_2_pdf, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->latex_2_pdf, "pdflatex");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_pdf_display (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("DISPPDF", string);
  if (parameter_substring)
     strcpy (p->despliega_pdf, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->despliega_pdf, "evince");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_epstopdf (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("EPSTOPDF", string);
  if (parameter_substring)
     strcpy (p->epstopdf, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->epstopdf, "epstopdf");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_gnuplot (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("GNUPLOT", string);
  if (parameter_substring)
     strcpy (p->gnuplot, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->gnuplot, "gnuplot");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_xterm (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("XTERM", string);
  if (parameter_substring)
     strcpy (p->xterm, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->xterm, "xterm");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_exams_path (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("EXAMEN", string);
  if (parameter_substring)
     strcpy (p->ruta_examenes, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_examenes, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_figures_used (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("USAFIG", string);
  if (parameter_substring)
     p->usa_figuras = atoi(parameter_substring);
  else
     {
      change = 1;
      p->usa_figuras = 0;
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_figures_path (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("FIGURES", string);
  if (parameter_substring)
     strcpy (p->ruta_figuras, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_figuras, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_reports_path (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("REPORTES", string);
  if (parameter_substring)
     strcpy (p->ruta_reportes, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_reportes, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_latex_path (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("LATEX", string);
  if (parameter_substring)
     strcpy (p->ruta_latex, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_latex, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_ruta_gnuplot (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("PATHGNUP", string);
  if (parameter_substring)
     strcpy (p->ruta_gnuplot, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_gnuplot, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_backup_path (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * path;
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("BACKUP", string);
  if (parameter_substring)
     strcpy (p->ruta_backup, parameter_substring);
  else
     {
      change = 1;
      path = getcwd (NULL, 0);
      strcpy (p->ruta_backup, path);
      free(path);
     }

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_institution (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("INSTITU", string);
  if (parameter_substring)
     strcpy (p->Institucion, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Institucion, "Institución");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_school (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("ESCUELA", string);
  if (parameter_substring)
     strcpy (p->Escuela, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Escuela, "Escuela");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_program (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("PROGRAM", string);
  if (parameter_substring)
     strcpy (p->Programa, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Programa, "Programa");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_instructions (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * Default_Instructions = "En cada pregunta se debe escoger la \\textbf{mejor} respuesta posible. Sólo se tomará en cuenta lo que aparezca en la caja de respuestas arriba, independientemente de cualquier anotación hecha en el enunciado interno del examen. Use letras mayúsculas (\\textbf{A}, \\textbf{B}, \\textbf{C}, \\textbf{D}, \\textbf{E}) para contestar. Se considera como incorrecta cualquier casilla vacía, ilegible, ambigua o con una letra diferente a las permitidas. No hay penalidad adicional por dar una respuesta equivocada. Si desea cambiar respuestas ya escritas, táchelas y escriba las respuestas que desee a un lado de la caja, junto a una nota explicativa y su firma.";
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("INSTRUC", string);
  if (parameter_substring)
     strcpy (p->Instrucciones, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Instrucciones, Default_Instructions);
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_oath (struct PARAMETROS_EXAMINER * p, char * string)
{
  char * Default_Oath = "Las respuestas de este examen serán resultado de mis decisiones individuales. No usaré, recibiré, ni ofreceré ayuda no autorizada. No copiaré de otros exámenes, ni permitiré que nadie copie parte alguna de este examen. No realizaré ninguna trampa ni procedimiento deshonesto. \\textbf{Juro por mi honor que todo lo anterior es cierto}. ";
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("JURAM", string);
  if (parameter_substring)
     strcpy (p->Juramento, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Juramento, Default_Oath);
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_packages (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change=0;
  char * parameter_substring;

  parameter_substring = extractstring("PACKA", string);
  if (parameter_substring)
     strcpy (p->Paquetes, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->Paquetes, " ");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_beamer (struct PARAMETROS_EXAMINER * p, char * string)
{
  int change = 0;
  char * parameter_substring;

  parameter_substring = extractstring("BEAMER", string);
  if (!parameter_substring)
     {
      change = 1;
      parameter_substring = Beamer_default;
     }
    
  sscanf (parameter_substring, "ESTILO=%d COLOR=%d FONT=%d SIZE=%d ASPECTO=%d",
          &p->Beamer_Estilo,
          &p->Beamer_Color,
          &p->Beamer_Font,
          &p->Beamer_Size,
          &p->Beamer_Aspecto);

  if (!change) free(parameter_substring);
  return(change);
}

int retrieves_backup_date (struct PARAMETROS_EXAMINER * p, char * string)
{
  PGresult *res, *res_aux;
  int change = 0;
  char * parameter_substring;

  parameter_substring = extractstring("DATEBUP", string);
  if (parameter_substring)
    strcpy (p->fecha_respaldo, parameter_substring);
  else
     {
      change = 1;
      strcpy (p->fecha_respaldo, " NUNCA ");
     }
  
  if (!change) free(parameter_substring);
  return(change);
}

extern void EX_latex_packages (FILE * Archivo_Latex)
{
   fprintf (Archivo_Latex, "\\usepackage{framed}\n");
   fprintf (Archivo_Latex, "\\usepackage{longtable}\n");
   fprintf (Archivo_Latex, "\\usepackage{graphics}\n");
   fprintf (Archivo_Latex, "\\usepackage{graphicx}\n");
   fprintf (Archivo_Latex, "\\usepackage{epsfig}\n");
   fprintf (Archivo_Latex, "\\usepackage{wrapfig}\n");
   fprintf (Archivo_Latex, "\\usepackage{caption}\n");
   fprintf (Archivo_Latex, "\\usepackage{amsfonts}\n");
   fprintf (Archivo_Latex, "\\usepackage{enumerate}\n");
   fprintf (Archivo_Latex, "\\usepackage{multicol}\n");
   fprintf (Archivo_Latex, "\\usepackage{hhline}\n");
   fprintf (Archivo_Latex, "\\usepackage{float}\n");
   fprintf (Archivo_Latex, "\\usepackage[spanish,es-tabla]{babel}\n");
   fprintf (Archivo_Latex, "\\usepackage{amsmath, amsthm, amssymb}\n");
   fprintf (Archivo_Latex, "\\usepackage{multirow}\n");
   fprintf (Archivo_Latex, "\\usepackage{tabularx}\n");
   fprintf (Archivo_Latex, "\\ifx \\BEAMER \\undefined\n");
   fprintf (Archivo_Latex, "\\usepackage[table]{xcolor}\n");
   fprintf (Archivo_Latex, "\\fi\n");
   fprintf (Archivo_Latex, "\\usepackage{fancyhdr}\n");
   fprintf (Archivo_Latex, "\\usepackage{sidecap}\n");
   fprintf (Archivo_Latex, "\\usepackage{venndiagram}\n");
   fprintf (Archivo_Latex, "\\usepackage{tikz}\n");
   fprintf (Archivo_Latex, "\\usepackage{pgf-pie}\n");
   fprintf (Archivo_Latex, "\\usepackage{circuitikz}\n");
   fprintf (Archivo_Latex, "\\usepackage{listings}\n");
   fprintf (Archivo_Latex, "\\usepackage{mdframed}\n");
   fprintf (Archivo_Latex, "\\usepackage{datapie}\n");
   fprintf (Archivo_Latex, "\\usepackage{draftwatermark}\n");
   fprintf (Archivo_Latex, "\\usepackage{pifont}\n");
   fprintf (Archivo_Latex, "\\renewcommand{\\thetable}{\\arabic{table}}\n");
}

extern void hilera_LATEX (unsigned char * antes, unsigned char * despues)
{
  while (*antes)
        {
	 if (*antes == 194)
	    {
	     antes++;
	     if (*antes == 191)
	       {
	        *despues++ = '?';
	        *despues++ = '`';
                antes++;
	       }
	    }
         else
            if (*antes == 195)
	       {
                antes++;
                switch (*antes)
	            {
		     case 129: /* Á */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'A';
                     break;

		     case 137: /* É */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'E';
                     break;

		     case 141: /* Í */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'I';
                     break;

		     case 145: /* Ñ */
                     *despues++ = '\\';
                     *despues++ = '~';
                     *despues++ = 'N';
                     break;

		     case 147: /* Ó */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'O';
                     break;

		     case 154: /* Ú */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'U';
                     break;

		     case 161: /* á */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'a';
                     break;

		     case 164: /* ä */
                     *despues++ = '\\';
                     *despues++ = '\"';
                     *despues++ = 'a';
                     break;

		     case 169: /* é */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'e';
                     break;

		     case 173: /* í */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'i';
                     break;

		     case 177: /* ñ */
                     *despues++ = '\\';
                     *despues++ = '~';
                     *despues++ = 'n';
                     break;

		     case 179: /* ó */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'o';
                     break;

		     case 186: /* ú */
                     *despues++ = '\\';
                     *despues++ = '\'';
                     *despues++ = 'u';
                     break;

		     case 188: /* ü */
                     *despues++ = '\\';
                     *despues++ = '\"';
                     *despues++ = 'u';
                     break;

	            }
                antes++;
	       }
            else
               *despues++ = *(antes++); 
        }
  *despues = '\0';
}

extern void hilera_GNUPLOT (unsigned char * antes, unsigned char * despues)
{

  while (*antes)
        {
         if (*antes == ' ')
	    {
             if ((*(antes+1)==' ') || (*(antes+1)==',') || (*(antes+1)=='.') || (*(antes+1)=='}'))
                antes++;
             else
	        {
                 *despues++ = *(antes++);
	        }
	    }
         else
            if (*antes == 195)
	       {
                antes++;
                switch (*antes)
	            {
		     case 129: /* Á */
                     *despues++ = 0xC1;
                     break;

		     case 137: /* É */
                     *despues++ = 0xC9;
                     break;

		     case 141: /* Í */
                     *despues++ = 0xCD;
                     break;

		     case 145: /* Ñ */
                     *despues++ = 0xD1;
                     break;

		     case 147: /* Ó */
                     *despues++ = 0xD3;
                     break;

		     case 154: /* Ú */
                     *despues++ = 0xDA;
                     break;

		     case 161: /* á */
                     *despues++ = 0xE1;
                     break;

		     case 164: /* ä */
                     *despues++ = 0xE4;
                     break;

		     case 169: /* é */
                     *despues++ = 0xE9;
                     break;

		     case 173: /* í */
                     *despues++ = 0xED;
                     break;

		     case 177: /* ñ */
                     *despues++ = 0xF1;
                     break;

		     case 179: /* ó */
                     *despues++ = 0xF3;
                     break;

		     case 186: /* ú */
                     *despues++ = 0xFa;
                     break;

		     case 188: /* ü */
                     *despues++ = 0xFc;
                     break;

	            }
                antes++;
	       }
            else
               if (*antes == '&')
	          {
                   *despues++ = '\\';
                   *despues++ = *(antes++);
	          }
               else
                  *despues++ = *(antes++);
        }
  *despues = '\0';
}

extern void hilera_POSTGRES (unsigned char * antes, unsigned char * despues)
{
  while (*antes)
        {
         if (*antes == '\\')
	    {
             *despues++ = '\\';
             *despues++ = *(antes++); 
	    }
         else
            if (*antes == '\'')
	       {
                *despues++ = '\'';
                *despues++ = *(antes++); 
	       }
            else
               *despues++ = *(antes++); 
        }
  *despues = '\0';
}

extern int exists_file(const char *fname)
{
  int result;
  FILE *file;

  result = 0;
  if (file = fopen(fname, "r"))
     {
      fclose(file);
      result = 1;
     }

  return (result);
}

extern int latex_2_pdf (struct PARAMETROS_EXAMINER * p, char * directorio_PDF, char * directorio_LATEX, char * reporte, int desplegar, GtkWidget *PB, long double base, long double max, char * return_ruta_reporte, char * return_latex_path)
{
  char ruta_reporte[3000];
  char ruta_latex  [3000];
  char command[4000];
  int resultado;

  resultado = 1;

  sprintf (ruta_reporte,"\"%s/%s.pdf\"", directorio_PDF, reporte);
  if (return_ruta_reporte) strcpy(return_ruta_reporte, ruta_reporte);
  sprintf (ruta_latex,  "\"%s/%s.tex\"", directorio_LATEX, reporte);
  if (return_latex_path) strcpy(return_latex_path, ruta_latex);

  sprintf (command,"rm %s", ruta_reporte);

  if (exists_file(ruta_reporte)) system (command);
  if (PB)
     {
      update_progress_bar (PB, base + 0.05*max);
      //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.05*max);
      while (gtk_events_pending ()) gtk_main_iteration ();
     }

  sprintf (command, "%s %s.tex > /dev/null < /dev/null", p->latex_2_pdf, reporte);
  system  (command);
  if (PB)
     {
      update_progress_bar (PB, base + 0.45*max);
      //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.45*max);
      while (gtk_events_pending ()) gtk_main_iteration ();
     }

  sprintf (ruta_reporte, "%s.pdf", reporte);

  if (desplegar)
     {
      if (exists_file(ruta_reporte))
         {
	  system  (command); /* Se ejecuta pdflatex 2 veces para que las tablas salgan perfectas */
          if (PB)
             {
              update_progress_bar (PB, base + 0.85*max);
	      //              gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.85*max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }

          sprintf (command, "rm %s.aux", reporte);
	  system  (command);
          if (PB)
             {
              update_progress_bar (PB, base + 0.88*max);
              //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.88*max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }

          sprintf (command, "rm %s.log", reporte);
	  system  (command);
          if (PB)
             {
              update_progress_bar (PB, base + 0.91*max);
              //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.91*max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }

          sprintf (command, "mv %s.tex \"%s\"", reporte, directorio_LATEX);
	  system  (command);
          if (PB)
             {
              update_progress_bar (PB, base + 0.94*max);
              //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.94*max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }

          sprintf (command, "mv %s.pdf \"%s\"", reporte, directorio_PDF);
	  system  (command);
          if (PB)
             {
              update_progress_bar (PB, base + 0.97*max);
              gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + 0.97*max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }

          sprintf (command, "%s \"%s/%s.pdf\" &", p->despliega_pdf, directorio_PDF, reporte);
	  system  (command);
          if (PB)
             {
              update_progress_bar (PB, base + max);
              //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }
         }
      else
	 { /* No se generó PDF - error de sintaxis en LATEX o problemas con el comando usado para compilar LATEX */
	  resultado = 0;

          if (PB)
             {
              update_progress_bar (PB, base + max);
              //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + max);
              while (gtk_events_pending ()) gtk_main_iteration ();
             }
	  sprintf (command, "%s -geometry -0+0 -T \"Error de Ejecución o Error de Sintaxis en LATEX\" -e \"%s %s.tex\"", 
		             p->xterm, p->latex_2_pdf, reporte);
	  system  (command);

          //sprintf (command, "mv %s.tex \"%s\"", reporte, directorio_LATEX);
	  //system  (command);

          sprintf (command, "rm %s.aux", reporte);
	  system  (command);

          sprintf (command, "rm %s.log", reporte);
	  system  (command);

          sprintf (command, "rm %s.pdf", reporte);
	  system  (command);
         }
     }
  else
     { /* Solo revisar sintaxis */
      if (PB)
         {
          update_progress_bar (PB, base + max);
          //gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), base + max);
          while (gtk_events_pending ()) gtk_main_iteration ();
         }

      if (exists_file(ruta_reporte))
	 {
          sprintf (command, "rm %s.tex", reporte);
	  system  (command);

          sprintf (command, "rm %s.aux", reporte);
	  system  (command);

          sprintf (command, "rm %s.log", reporte);
	  system  (command);

          sprintf (command, "rm %s.pdf", reporte);
	  system  (command);
 	 }
      else
	 { /* No se generó PDF - error de sintaxis en LATEX o problemas con el comando usado para compilar LATEX */
	  resultado = 0;

          sprintf (command, "mv %s.tex \"%s\"", reporte, directorio_LATEX);
	  system  (command);

          sprintf (command, "rm %s.aux", reporte);
	  system  (command);

          sprintf (command, "rm %s.log", reporte);
	  system  (command);
	 }
     }

  return (resultado);
}

void update_progress_bar(GtkWidget *PB, long double F)
{
  if (F < 0.0) F = 0.0;
  if (F > 1.0) F = 1.0;
  
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(PB), F);
}

extern PGresult *PQEXEC(PGconn *DATABASE, const char *command)
{
  PGresult       * resultado;
  ExecStatusType   status;
  char           * status_string;
  char           * error_message;

  resultado = PQexec(DATABASE, command);
  status    = PQresultStatus(resultado);
  if ((status != PGRES_COMMAND_OK) && (status != PGRES_TUPLES_OK))
     {
      status_string = PQresStatus(status);
      printf("\n*=*=*=*=*=*=*=*=* %s *=*=*=*=*=*=*=*=*\n", status_string);
      printf("%s\n", command);
      error_message = PQresultErrorMessage(resultado);
      printf ("%s\n", error_message);
     }

  return(resultado);
}

extern void Main_decoration(GtkImage *IM_bg, char * color, int decoracion)
{
#define N_BACKGROUNDS 20
  struct {char * file; char * color;} Background [N_BACKGROUNDS]=
{{".imagenes/EX-BG-01.jpg","dark goldenrod"},
 {".imagenes/EX-BG-02.jpg","goldenrod"},
 {".imagenes/EX-BG-03.jpg","red"},
 {".imagenes/EX-BG-04.jpg","red"},
 {".imagenes/EX-BG-05.jpg","red"},
 {".imagenes/EX-BG-06.jpg","light blue"},
 {".imagenes/EX-BG-07.jpg","yellow"},
 {".imagenes/EX-BG-08.jpg","light blue"},
 {".imagenes/EX-BG-09.jpg","yellow"},
 {".imagenes/EX-BG-10.jpg","red"},
 {".imagenes/EX-BG-11.jpg","red"},
 {".imagenes/EX-BG-12.jpg","chartreuse"},
 {".imagenes/EX-BG-13.jpg","navy blue"},
 {".imagenes/EX-BG-14.jpg","dark goldenrod"},
 {".imagenes/EX-BG-15.jpg","light slate gray"},
 {".imagenes/EX-BG-16.jpg","red"},
 {".imagenes/EX-BG-17.jpg","red"},
 {".imagenes/EX-BG-18.jpg","light blue"},
 {".imagenes/EX-BG-19.jpg","white"},
 {".imagenes/EX-BG-20.jpg","light goldenrod"}};
  int k;

  if (decoracion == 0)
     k = (int) (N_BACKGROUNDS * (rand() / (RAND_MAX + 1.0))) % N_BACKGROUNDS;
  else
     k = decoracion - 1;

  gtk_image_set_from_file (IM_bg, Background[k].file);
  strcpy (color, Background[k].color);
}

extern void catNap(clock_t sec) // clock_t is a like typedef unsigned int clock_t. Use clock_t instead of integer in this context
{
  int i;

  clock_t start_time = clock();
  clock_t end_time = sec * 1000 * 1000 + start_time;
  while ((clock() < end_time))
        while (gtk_events_pending ()) gtk_main_iteration ();
} 

extern int days_between(int day1, int month1, int year1, int day2, int month2, int year2)
{
  int days;
  int Previous_days [12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334}; 
  int temp;

  if ((year1 > year2) || ((year1 == year2) && (month1 > month2)) || ((year1 == year2) && (month1 == month2) && (day1 > day2)))
     {
      temp   = year2;
      year2  = year1;
      year1  = temp;
      temp   = month2;
      month2 = month1;
      month1 = temp;
      temp   = day2;
      day2   = day1;
      day1   = temp;
     }

  days = ((year2 - year1) * 365 +
          (Previous_days[month2-1] - Previous_days[month1-1]) +
	  (day2 - day1));

  return(days);
}

extern void Extrae_codigo (char * hilera, char * codigo)
{
  int i;
  
  i = 0;
  while ((hilera[i] != ' ') && (hilera[i] != '\0'))
        {
         codigo [i] = hilera[i];
	 i++;
        }

  codigo[i] = '\0';
}

void Extrae_codigo_N (char * hilera, char * codigo, int N)
{
  int i;

  i = 0;

  while (hilera[i] != ' ')
        {
         codigo [i] = hilera[i];
	 i++;
        }

  while (i < (N-1))
        {
         codigo[i] = ' ';
	 i++;
        }

  codigo[i] = '\0';
}

extern char * load_file (char * filename)
{
  FILE * input_file;
  char * buffer = NULL;
  long int size;
  struct stat st;
 
  if (exists_file (filename))
     {
      stat(filename, &st);
      size = st.st_size;

      buffer = (char *) malloc (size * sizeof(char) + 1);

      input_file = fopen (filename,"r");
      fread (buffer, size * sizeof(char) + 1,1, input_file);
      fclose(input_file);
     }
  else
     {
      buffer = NULL;
     }

 return (buffer);
}

char * extractstring(char * marker, char * string)
{
  int k;
  char * anchor1   = NULL;
  char * anchor2   = NULL;
  char * substring = NULL;
  char beginning [1000], ending[1000];

  sprintf (beginning, "<%s>", marker);
  sprintf (ending,    "</%s>", marker);

  if (string)
     {
      anchor1 = strstr(string, beginning);
      anchor2 = strstr(string, ending);
      if (anchor1 && anchor2)
         {
          anchor1 += strlen(beginning);
	  while ((*anchor1 == ' ') ||  (*anchor1 == '\n') ||  (*anchor1 == '\r')) anchor1++;
	  anchor2--;
	  while ((*anchor2 == ' ') ||  (*anchor2 == '\n') ||  (*anchor2 == '\r')) anchor2--;
	  
          k = (anchor2 - anchor1 + 1)/(sizeof (char));
	  if (k > 0)
	     {
              substring = (char *) malloc((k * (sizeof(char))) + 1);
              strncpy (substring, anchor1, k);
              substring[k]='\0';
	     }
         }
     }
  return (substring);
}

void update_config_file(struct PARAMETROS_EXAMINER * p)
{
   DIR * pdir;
   FILE * config_file;
   char command[4000];
   char * home_directory;
   char config_path[1024];
   char examiner_config_path[1024];
   
   home_directory = getenv ("HOME");

   sprintf (config_path, "%s/%s", home_directory, CONFIG_PATH);
   pdir = opendir(config_path);
   if (!pdir)
      {
       mkdir(config_path,S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
      }
   else
      closedir(pdir);

   sprintf (examiner_config_path, "%s/%s", home_directory, EXAMINER_CONFIG_PATH);
   pdir = opendir(examiner_config_path);
   if (!pdir)
      {
       mkdir(examiner_config_path,S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
      }
   else
      closedir(pdir);

   config_file = fopen (PARAMETER_FILE,"w");
   fprintf (config_file, "<!-- ********************************* -->\n");
   fprintf (config_file, "<!--  The Examiner Configuration File  -->\n");
   fprintf (config_file, "<!--  ===============================  -->\n");
   fprintf (config_file, "<!--       Do not edit by hand!!!      -->\n");
   fprintf (config_file, "<!-- ********************************* -->\n");

   fprintf (config_file, "<THE_EXAMINER_CONFIGURATION>\n");
   
   fprintf (config_file, "<DBASE>\n");
   fprintf (config_file, "NAME=%s\n", p->dbName);
   fprintf (config_file, "</DBASE>\n");

   fprintf (config_file, "<CONFIG>\n");
   fprintf (config_file, "%d\n", p->configurado);
   fprintf (config_file, "</CONFIG>\n");
   
   fprintf (config_file, "<INTER>\n");
   fprintf (config_file, "PROGRAMA=%d DECORACION=%d\n",
	    p->programa,
	    p->decoracion);
   fprintf (config_file, "</INTER>\n");
   
   fprintf (config_file, "<DISREP>\n");
   fprintf (config_file, "%d\n", p->despliega_reportes);
   fprintf (config_file, "</DISREP>\n");
   
   fprintf (config_file, "<UPDATE>\n");
   fprintf (config_file, "REPORT_UPDATE=%d TIMEOUT=%d\n",
	    p->report_update,
	    p->timeout);
   fprintf (config_file, "</UPDATE>\n");
   
   fprintf (config_file, "<BOLETOS>\n");
   fprintf (config_file, "BOLETOS_BASE=%d BOLETOS_EJERCICIO=%d MIN_BOLETOS=%d MAX_BOLETOS=%d MIN_P=%Lf MAX_P=%Lf BOLETOS_P_1=%d BOLETOS_P_2=%d MIN_RPB=%Lf MAX_RPB=%Lf BOLETOS_RPB_1=%d BOLETOS_RPB_2=%d MIN_DIAS=%d MAX_DIAS=%d NO_USADA_PROP=%Lf BOLETOS_DIAS_1=%d BOLETOS_DIAS_2=%d MIN_USOS=%d MAX_USOS=%d BOLETOS_USOS_1=%d BOLETOS_USOS_2=%d B_DIFICULTAD=%d B_DISCRIMINACION=%d B_NOVEDAD=%d B_USOS=%d M_DIFICULTAD=%Lf M_DISCRIMINACION=%Lf M_NOVEDAD=%Lf M_USOS=%Lf\n",
	  p->boletos_base,
	  p->boletos_ejercicio,
	  p->min_boletos, p->max_boletos,
	  p->min_p,    p->max_p,    p->boletos_p_1,    p->boletos_p_2,
	  p->min_Rpb,  p->max_Rpb,  p->boletos_Rpb_1,  p->boletos_Rpb_2,
	  p->min_dias, p->max_dias, p->no_usada_prop, p->boletos_dias_1, p->boletos_dias_2,
	  p->min_usos, p->max_usos, p->boletos_usos_1, p->boletos_usos_2,
	  p->b_dificultad, p->b_discriminacion, p->b_novedad, p->b_usos,
	  p->m_dificultad, p->m_discriminacion, p->m_novedad, p->m_usos);
   fprintf (config_file, "</BOLETOS>\n");
   
   fprintf (config_file, "<LATEXPDF>\n");
   fprintf (config_file, "%s\n", p->latex_2_pdf);
   fprintf (config_file, "</LATEXPDF>\n");
   
   fprintf (config_file, "<DISPPDF>\n");
   fprintf (config_file, "%s\n", p->despliega_pdf);
   fprintf (config_file, "</DISPPDF>\n");
   
   fprintf (config_file, "<EPSTOPDF>\n");
   fprintf (config_file, "%s\n", p->epstopdf);
   fprintf (config_file, "</EPSTOPDF>\n");
   
   fprintf (config_file, "<GNUPLOT>\n");
   fprintf (config_file, "%s\n", p->gnuplot);
   fprintf (config_file, "</GNUPLOT>\n");
   
   fprintf (config_file, "<XTERM>\n");
   fprintf (config_file, "%s\n", p->xterm);
   fprintf (config_file, "</XTERM>\n");
   
   fprintf (config_file, "<EXAMEN>\n");
   fprintf (config_file, "%s\n", p->ruta_examenes);
   fprintf (config_file, "</EXAMEN>\n");
   
   fprintf (config_file, "<USAFIG>\n");
   fprintf (config_file, "%d\n", p->usa_figuras);
   fprintf (config_file, "</USAFIG>\n");
   
   fprintf (config_file, "<FIGURES>\n");
   fprintf (config_file, "%s\n", p->ruta_figuras);
   fprintf (config_file, "</FIGURES>\n");
   
   fprintf (config_file, "<REPORTES>\n");
   fprintf (config_file, "%s\n", p->ruta_reportes);
   fprintf (config_file, "</REPORTES>\n");
   
   fprintf (config_file, "<LATEX>\n");
   fprintf (config_file, "%s\n", p->ruta_latex);
   fprintf (config_file, "</LATEX>\n");
   
   fprintf (config_file, "<PATHGNUP>\n");
   fprintf (config_file, "%s\n", p->ruta_gnuplot);
   fprintf (config_file, "</PATHGNUP>\n");
   
   fprintf (config_file, "<BACKUP>\n");
   fprintf (config_file, "%s\n", p->ruta_backup);
   fprintf (config_file, "</BACKUP>\n");
   
   fprintf (config_file, "<INSTITU>\n");
   fprintf (config_file, "%s\n", p->Institucion);
   fprintf (config_file, "</INSTITU>\n");
   
   fprintf (config_file, "<ESCUELA>\n");
   fprintf (config_file, "%s\n", p->Escuela);
   fprintf (config_file, "</ESCUELA>\n");
   
   fprintf (config_file, "<PROGRAM>\n");
   fprintf (config_file, "%s\n", p->Programa);
   fprintf (config_file, "</PROGRAM>\n");
   
   fprintf (config_file, "<INSTRUC>\n");
   fprintf (config_file, "%s\n", p->Instrucciones);
   fprintf (config_file, "</INSTRUC>\n");
   
   fprintf (config_file, "<JURAM>\n");
   fprintf (config_file, "%s\n", p->Juramento);
   fprintf (config_file, "</JURAM>\n");
   
   fprintf (config_file, "<PACKA>\n");
   fprintf (config_file, "%s\n", p->Paquetes);
   fprintf (config_file, "</PACKA>\n");
   
   fprintf (config_file, "<BEAMER>\n");
   fprintf (config_file, "ESTILO=%d COLOR=%d FONT=%d SIZE=%d ASPECTO=%d\n",
            p->Beamer_Estilo,
            p->Beamer_Color,
            p->Beamer_Font,
            p->Beamer_Size,
            p->Beamer_Aspecto);
   fprintf (config_file, "</BEAMER>\n");
   
   fprintf (config_file, "<DATEBUP>\n");
   fprintf (config_file, "%s\n", p->fecha_respaldo);
   fprintf (config_file, "</DATEBUP>\n");
   
   fprintf (config_file, "</THE_EXAMINER_CONFIGURATION>\n");

   fclose (config_file);

   sprintf (command, "mv %s \"%s\"", PARAMETER_FILE, examiner_config_path);
   system  (command);
}
