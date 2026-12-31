#include "queue.h"

void queue_init(queue_t* q)
{
    q -> ini = NULL;
    q -> fin = NULL;
    pthread_mutex_init(&q -> lock, NULL);

    q -> notify_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (q -> notify_fd < 0)
    {
        log_message(LOG_DEBUG, "eventfd");
        exit(EXIT_FAILURE);
    }
}

void queue_push(queue_t *q, queue_request_t *req)
{
    if (!req) { return; }
    /// La nueva request siempre queda ultima, así que apunta a NULL.
    req -> next = NULL;

    pthread_mutex_lock(&q -> lock);
    /// Si ya había elementos, el que era último ahora apunta al nuevo.
    if (q -> fin != NULL)
    {
        q -> fin -> next = req;
        q -> fin = req;
    }
    /// Si la cola estaba vacia, tanto el inicio como el fin son este nodo.
    else
    {
        q -> ini = req;
        q -> fin = req;
    }
    pthread_mutex_unlock(&q -> lock);

    /// Llamar a epoll del hilo controlador.
    uint64_t one = 1;
    write(q -> notify_fd, &one, sizeof(one));
}

void queue_destroy(queue_t* q)
{
    queue_request_t* curr = queue_pop_all(q);
    while (curr != NULL)
    {
        queue_request_t* siguiente = curr -> next;
        free(curr);
        curr = siguiente;
    }
    close(q -> notify_fd);
    pthread_mutex_destroy(&q -> lock);
}

queue_request_t* queue_pop(queue_t* q)
{
    uint64_t one;
    ssize_t n = read(q->notify_fd, &one, sizeof(one));
    if (n != sizeof(one))
    {
        // EAGAIN: contador en 0 (no hay notificaciones pendientes)
        return NULL;
    }

    pthread_mutex_lock(&q->lock);
    queue_request_t *req = q->ini;
    if (req != NULL) {
        q->ini = req->next;
        /// Era el último nodo, la cola quedó vacía
        if (q->ini == NULL)
        {
            q->fin = NULL;
        }
        req->next = NULL;
    }
    pthread_mutex_unlock(&q->lock);

    return req;
}

queue_request_t* queue_pop_all(queue_t* q)
{
    /// Limpiar el contador de eventfd
    uint64_t count;
    read(q -> notify_fd, &count, sizeof(count));

    pthread_mutex_lock(&q -> lock);
    queue_request_t* lista = q -> ini;
    q -> ini = NULL;
    q -> fin = NULL;
    pthread_mutex_unlock(&q -> lock);

    return lista;
}


