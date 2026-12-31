#include "net.h"
#include "utils.h"

int listenTcp(TcpListener* tcpListener)
{
    int opt = 1;
    struct sockaddr_in address = {0};
    /// SOCK_NONBLOCK : Evita bloquear el programa en llamadas bloqueantes si el fd no tiene datos.
    /// SOCK_CLOEXEC  : Bloquea los fd para subrpocesos cuando se llama a exec().
    tcpListener -> fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);;
    if(tcpListener -> fd < 0) { exit(EXIT_FAILURE); }
    address.sin_family = AF_INET;
    if(inet_pton(AF_INET, tcpListener->ip, &address.sin_addr) != 1) { exit(EXIT_FAILURE); }
    address.sin_port = htons(tcpListener -> port);
    setsockopt(tcpListener -> fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if(bind(tcpListener -> fd, (struct sockaddr*)&address, sizeof(address)) < 0) { exit(EXIT_FAILURE); }
    if(listen(tcpListener -> fd, SOMAXCONN)) { exit(EXIT_FAILURE); }

    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "Server start port: %d", tcpListener -> port);
    log_message(LOG_INFO, message);

    return 0;
}

int listenUdp(UdpListener* udpListener)
{
    int opt = 1;
    struct sockaddr_in address = {0};

    /// SOCK_NONBLOCK : Evita bloquear el programa en llamadas bloqueantes si el fd no tiene datos.
    /// SOCK_CLOEXEC  : Bloquea los fd para subprocesos cuando se llama a exec().
    udpListener->fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (udpListener->fd < 0) { exit(EXIT_FAILURE); }

    address.sin_family = AF_INET;
    if (inet_pton(AF_INET, udpListener->ip, &address.sin_addr) != 1) { exit(EXIT_FAILURE); }
    address.sin_port = htons(udpListener->port);

    setsockopt(udpListener->fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(udpListener->fd, (struct sockaddr*)&address, sizeof(address)) < 0) { exit(EXIT_FAILURE); }

    // Nota: En UDP NO se llama a listen() porque no existen conexiones ni cola de handshake.

    char message[LEN_MAX_LOG + 1];
    snprintf(message, LEN_MAX_LOG, "UDP Server start port: %d", udpListener->port);
    log_message(LOG_INFO, message);

    return 0;
}

int set_tun(const char* tun_name, const char* ip_str, const char* netmask_str, int mtu)
{
    int tun_fd = open("/dev/net/tun", O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if(tun_fd < 0)
    {
        log_message(LOG_DEBUG, "network tunnel error.");
        exit(EXIT_FAILURE);
    }

    /// ifreq = Interface request. Definida en <linux/if.h>. Necesaria para crear interfaces
    ///    de red en linux a traves de ioctl().
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    ifr.ifr_flags = IFF_TUN | IFF_NO_PI | IFF_MULTI_QUEUE;

    /// Asignar el nombre de la interfaz a ifreq.
    if(tun_name && *tun_name) { snprintf(ifr.ifr_name, IFNAMSIZ, "%s", tun_name); }

    /// Vincular interfaz de red(ifr) con el fd. Retorna -1 si el nombre esta ocupado.
    if(ioctl(tun_fd, TUNSETIFF, (void *)&ifr) < 0)
    {
        log_message(LOG_DEBUG, "TUNSETIFF ioctl - Set tunnel interface.");
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    /// fd/socket creado unicamente para enviar comandos a la interfaz de red mediante ioctl().
    int ctl_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (ctl_sock < 0)
    {
        log_message(LOG_DEBUG, "socket tunnel interface.");
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in *addr = (struct sockaddr_in *)&ifr.ifr_addr;
    addr->sin_family = AF_INET;

    /// inet_pton  -> Si la ip es valida la convierte a orden de bytes de red.
    /// ioctl      -> Si la ip es valida asignarla a la interfaz mediante el fd de control.
    if (inet_pton(AF_INET, ip_str, &addr->sin_addr) <= 0 || ioctl(ctl_sock, SIOCSIFADDR, &ifr) < 0)
    {
        log_message(LOG_DEBUG, "SIOCSIFADDR - Set addr interface.");
        close(ctl_sock);
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    /// Si la mascara de subred es valida la asigna a la interfaz.
    if (inet_pton(AF_INET, netmask_str, &addr->sin_addr) <= 0 || ioctl(ctl_sock, SIOCSIFNETMASK, &ifr) < 0)
    {
        log_message(LOG_DEBUG, "SIOCSIFNETMASK - Set netmask interface.");
        close(ctl_sock);
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    /// mtu = Maximum Transmission Unit. Indica el tamaño maximo de un paquete ip que el SO puede enviar
    ///    sin dividirlo.
    ifr.ifr_mtu = mtu;
    if (ioctl(ctl_sock, SIOCSIFMTU, &ifr) < 0)
    {
        log_message(LOG_DEBUG, "SIOCSIFMTU - Set mtu interface.");
        close(ctl_sock);
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    /// SIOCGIFFLAGS = Leer flags actuales de interaz( Down por defecto ).
    if (ioctl(ctl_sock, SIOCGIFFLAGS, &ifr) < 0)
    {
        log_message(LOG_DEBUG, "SIOCGIFFLAGS - Get flags interface.");
        close(ctl_sock);
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    /// SIOCSIFFLAGS = Set flags enviadas mediente ifreq( Interface Request ).
    ifr.ifr_flags |= (IFF_UP | IFF_RUNNING);
    if (ioctl(ctl_sock, SIOCSIFFLAGS, &ifr) < 0)
    {
        log_message(LOG_DEBUG, "SIOCSIFFLAGS - Set flgas interface");
        close(ctl_sock);
        close(tun_fd);
        exit(EXIT_FAILURE);
    }

    close(ctl_sock);
    return tun_fd;
}


