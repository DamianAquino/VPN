#define _GNU_SOURCE
#include "utils.h"
#include "net.h"
#include "vpn.h"

int main()
{
    vpn_config_t vpn_config;
    load_config(&vpn_config);

    UdpListener udpListener = { "127.0.0.1", 10001, 0 };
    listenUdp(&udpListener);

    queue_t queue;
    queue_init(&queue);

    int tun_fd = set_tun("tun0", "127.0.0.1", "255.255.255.0", 1400);

    /// Setear workers.
    int  worker_count = 1; //sysconf(_SC_NPROCESSORS_ONLN);
    int *workers_fd = calloc(worker_count, sizeof(int));
    Worker workers[worker_count];
    workers_init(workers, worker_count, tun_fd, udpListener, &queue, &vpn_config);

    int epfd;
    if((epfd = epoll_init1(1, queue.fd)) == -1)
    {
        log_message(LOG_DEBUG, "epoll_init1");
        close(queue.fd);
        close(udpListener.fd);
        exit(EXIT_FAILUER);
    }
    struct epoll_event events[MAX_EVENTS_EPOLL];

    while (1)
    {
        /// epoll_wait devuelve la cantidad de fd listos para lectura/escritura.
        int n_fd = epoll_wait(epfd, events, MAX_EVENTS_EPOLL, -1);
        if (n_fd < 0)
        {
            /// Interrupcion de SO. EINTR = Interrupted system call.
            if (errno == EINTR) { continue; }
            log_message(LOG_DEBUG, "epoll_wait");
            break;
        }
        read_requests(epfd, &events, &queue);
    }

    return 0;
}


