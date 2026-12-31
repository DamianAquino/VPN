#ifndef NET_H
#define NET_H

/* Bibliteca contiene funciones para manipulacion de direcciones ip
   y conversiones de formato a red (htonl, ntohl). */
#include <arpa/inet.h>

/* Biblioteca contiene los flags necesarios para la manipulacion de fds. */
#include <fcntl.h>

/* Biblioteca contiene las estructuras, constante y tipos necesarios
    para trabajar con las direcciones ipv4 e ipv6
    (struct sockaddr_in, AF_INET, sin_port, INADDR_ANY). */
#include <netinet/in.h>

/* Biblioteca contiene intefaz central de api de sockets(BSD, POSIX), creacion, conexion y
    transferencia de datos por red. */
#include <sys/socket.h>

/* Bibliotecas contienen las estructuras necesarias para gestionar las interfaces de red en linux. */
#include <linux/if.h>
#include <linux/if_tun.h>

/* La funcion principal de <sys/ioctl.h> es ioctl la cual se usa para enviar comandos de configuracion
    especificos a un dispositivo o driver asiciado a un fd. */
#include <sys/ioctl.h>

/* Biblioteca contiene las funciones basicas de sys calls en sistemas posix(fds, procesos, carpetas). */
#include <unistd.h>

/* Biblioteca contiene funciones para la conversion entre endiantes de diferentes arquitecturas. Usada
    tambien para conversion entre formato de red y formato host. */
#include <endian.h>

#define VPN_MAGIC 0x56504E31

#define MAX_UDP_PACKET_SIZE 2048
#define TUN_MTU             1400

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int  port;
    int  fd;
} TcpListener;

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int  port;
    int  fd;
} UdpListener;

int listenTcp(TcpListener*);
int listenUdp(UdpListener*);

#endif // NET_H
