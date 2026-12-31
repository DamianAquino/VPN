#define _GNU_SOURCE
#include "vpn.h"
#include "utils.h"

static next_session_id = 1;

int epoll_init1(int cantidad, ...)
{
    int epfd = epoll_create1(0);
    if (epfd < 0)
    {
        log_message(LOG_DEBUG, "epoll_create1");
        return -1;
    }

    va_list args;
    va_start(args, cantidad);
    for(int i = 0; i < cantidad; i++)
    {
        int fd = va_arg(args, int);
        struct epoll_event ev = { .events = EPOLLIN, .data.fd = fd };
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev) < 0)
        {
            log_message(LOG_DEBUG, "epoll_ctl");
            close(epfd);
            va_end(args);
            return -1;
        }
    }
    va_end(args);
    return epfd;
}

void workers_init(Worker workers[], int cores, int udpListener, int tun_fd, queue_t* queue, vpn_config_t* vpn_config)
{
    memset(workers, 0, sizeof(Worker) * cores);
    for (int i = 0; i < cores; i++)
    {
        workers[i].id          = i + 1;
        workers[i].config      = vpn_config;
        workers[i].queue       = queue;
        workers[i].tun_fd      = tun_fd;
        workers[i].udpListener = udpListener;

        if (pipe2(workers[i].pipe, O_NONBLOCK | O_CLOEXEC) == -1)
        {
            log_message(LOG_ERROR, "pipe2");
            exit(EXIT_FAILURE);
        }
        if (pthread_create(&workers[i].thread, NULL, worker_loop, &workers[i]) != 0)
        {
            log_message(LOG_ERROR, "pthread_create");
            exit(EXIT_FAILURE);
        }
    }
}

void read_requests(int epfd, struct epoll_event* events, queue_t* q)
{
    queue_request_t* requests = queue_pop_all(q);

    while(requests != NULL)
    {
        queue_request_t *request = request -> next;

        switch(request.type)
        {
            case MSG_LOGIN_REQ:
                default;
            case MSG_DISCONNECT:
                break;
            default:
                break;
        }
        free(curr);
        curr = next;
    }
}

void* worker_loop(void* args)
{
    Worker worker = *(Worker*)args;

    UdpListener udpListener = worker.udpListener;
    queue_t queue = worker.queue;
    int tun_fd = worker.tun_fd;

    int epfd;
    if((epfd = epoll_init1(3, queue.fd, udpListener.fd, tun_fd)) == -1)
    {
        log_message(LOG_DEBUG, "epoll_init1");
        close(queue.fd);
        close(udpListener.fd);
        exit(EXIT_FAILUER);
    }

    struct sockaddr_storage conn_addr;
    unsigned char buffer[MAX_UDP_PACKET_SIZE];

    while (1)
    {
        int fd = epoll_wait(epfd, events, MAX_EVENTS_EPOLL, -1);
        if (fd < 0)
        {
            /// Interrupcion de SO. EINTR = Interrupted system call.
            if (errno == EINTR) { continue; }
            log_message(LOG_DEBUG, "epoll_wait");
            break;
        }

        socklen_t addr_len = sizeof(conn_addr);
        ssize_t len_paquete = recvfrom(udpListener.fd, buffer, MAX_UDP_PACKET_SIZE, 0, (struct sockaddr *)&conn_addr, &addr_len);
        if (len_paquete < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK) { break; }
            log_message(LOG_DEBUG, "recvfrom");
            continue;
        }

        /// Lectura de header.
        const vpn_header_t* header = (const vpn_header_t*)buffer;
        uint32_t magic       = ntohl(header -> magic)
        uint16_t payload_len = ntohs(header -> payload_len);
        uint8_t  type        = header -> type;
        uint32_t session_id  = ntohl(hedaer -> session_id);
        uint64_t nonce       = be64toh(header -> nonce);

        /// Validar tamaño del paquete.
        if ((size_t)len_paquete != sizeof(vpn_header_t) + payload_len) { continue; }

        /// Validar magic number para descargar trafico basura.
        if (magic != VPN_MAGIC) { continue; }

        switch(type)
        {
            case PKT_HANDSHAKE_INIT:
                const handshake_init_t* handshake = (const handshake_init_t*)(buffer + sizeof(header));
                if(validar_token(handshake -> token) != 0) { continue; }
                vpn_host_t host;

                break;
            case PKT_DATA:

                break;
            case PKT_KEEPALIVE:

                break;
            default:
                break;
        }


        const uint8_t *payload = buffer + sizeof(vpn_header_t);

    }
}


