#ifndef VPN_H
#define VPN_H

#include "utils.h"
#include "net.h"

#define MAX_EVENTS_EPOLL = 16;

typedef enum {
    PKT_HANDSHAKE_INIT = 1, // Cliente envía solicitud de login
    PKT_HANDSHAKE_RESP = 2, // Servidor responde con IP virtual y session_id
    PKT_DATA           = 3, // Paquete IP cifrado del túnel (tun0)
    PKT_KEEPALIVE      = 4  // Latido para mantener abierto el NAT
} vpn_pkt_type_t;

// Cabecera fija de 16 bytes (empaquetada para viajar por red)
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t payload_len;   // Longitud del payload cifrado que sigue (usar htons / ntohs)
    uint8_t  type;          // Tipo de paquete (vpn_pkt_type_t)
    uint8_t  flags;         // Reservado (versión, compresión, etc. - poner en 0)
    uint32_t session_id;    // Identificador de sesión (usar htonl / ntohl)
    uint64_t nonce;         // Contador secuencial único por paquete (usar htobe64 / be64toh)
} vpn_header_t;

typedef struct __attribute__((packed)) {
    uint8_t  version;
    uint8_t  reserved[3]; // Alineación limpia
    uint64_t timestamp;   // Hora Unix actual (evita replay attacks, tolerancia ±30s)
    uint8_t  token[32];   // Identidad del cliente (Clave Pública X25519)
    uint8_t  mac_tag[16]; // Verificador de integridad (Message Authentication Code).
} handshake_init_t;

typedef struct __attribute__((packed)) {
    uint8_t  status;             // 0 = OK, 1 = Rechazado, 2 = Sin IPs disponibles
    uint8_t  prefix_len;         // Máscara CIDR (ej. 24 para /24)
    uint16_t mtu;                // MTU sugerido (ej. htons(1400))
    uint32_t assigned_ip;        // IP virtual asignada en network byte order (ej. 10.8.0.5)
    uint32_t server_vpn_ip;      // IP interna del servidor (ej. 10.8.0.1)
    uint32_t session_id;         // ID de sesión asignado para futuros paquetes UDP/TCP
} handshake_resp_t;

typedef struct {
    char     listen_ip[INET_ADDRSTRLEN];
    uint16_t listen_port;
    char     vpn_network[INET_ADDRSTRLEN];
    char     vpn_netmask[INET_ADDRSTRLEN];
    bool     es_nodo;
} vpn_host_t;

typedef struct {
    /// vpn_host_t
    void*  vec;
    int    ce;
    int    capacidad;
    size_t tamElem;
    char   tun_device[16];
} vpn_config_t;

typedef struct
{
    void  *pri;
    void  *act;
    void  *ult;
    bool   finIt;
    size_t tamElem;
}Iterador;

typedef struct {
    int           id;
    int           pipe[2]; ///[0] lectura (worker), [1]: escritura (acceptor)
    int           tun_fd;
    queue_t*      queue;
    pthread_t     thread;
    UdpListener   udpListener;
    vpn_config_t* config;
} Worker;

void  read_requests (int, struct epoll_event*, queue_t*);
void* worker_loop   (void*);
void  workers_init  (Worker[], int, int, UdpListener, queue_t*, vpn_config_t*);
int   epoll_init1(int cantidad, ...);

#endif // VPN_H
