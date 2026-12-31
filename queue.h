#ifndef QUEUE_H
#define QUEUE_H

typedef enum {
    MSG_LOGIN_REQ  = 1,  /// Un worker recibió un PKT_HANDSHAKE_INIT
    MSG_DISCONNECT = 2   /// Un worker detectó cierre/error en una sesión
} queue_msg_type_t;

/// Nodo de la cola de peticiones (reservado en el heap)
typedef struct queue_request {
    struct sockaddr_storage client_addr; // Dirección origen (para UDP)
    queue_msg_type_t type;
    int reply_fd;                        // Socket por donde responder (udp_fd o client_fd)
    socklen_t addr_len;
    uint32_t session_id;                 // Usado en _MSG_DISCONNECT
    uint8_t payload[256];                // Copia del handshake_init_t recibido
    size_t payload_len;
    struct queue_request *next;          // Enlazado automáticamente por queue_push()
} queue_request_t;

typedef struct {
    queue_request_t *ini;  // Frente de la cola (de donde saca el controlador)
    queue_request_t *fin;  // Final de la cola (donde agregan los workers)
    pthread_mutex_t lock;  // Protege punteros head y tail
    int fd;                // eventfd() para despertar el epoll del controlador
} queue_t;

void queue_init    (queue_t*);
void queue_push    (queue_t*, queue_request_t*);
void queue_destroy (queue_t*);

queue_request_t *queue_pop_all(queue_t*);

#endif // QUEUE_H
