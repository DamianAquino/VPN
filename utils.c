#include "utils.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void log_message(log_t level, const char *mensaje)
{
    const char *niveles[] = { "LOG_NFO", "LOG_WARNING", "LOG_ERROR", "LOG_DEBUG" };

    if (level < LOG_INFO || level > LOG_DEBUG || mensaje == NULL) { return; }

    pthread_mutex_lock(&log_mutex);

    FILE *log_file = fopen("../server.log", "a");
    if (log_file == NULL)
    {
        perror("Error al abrir server.log");
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    time_t ahora = time(NULL);
    struct tm tiempo;
    localtime_r(&ahora, &tiempo);

    char fecha[20];
    strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", &tiempo);
    fprintf(log_file, "[%s] [%s] %s\n", fecha, niveles[level], mensaje);

    fclose(log_file);
    pthread_mutex_unlock(&log_mutex);
}


