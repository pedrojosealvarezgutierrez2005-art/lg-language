src = open('lg.c').read()

# 1) Reemplazar el bind IPv4 por dual-stack IPv6
old_init = 'int sockfd = socket(AF_INET, SOCK_STREAM, 0); int opt = 1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); struct sockaddr_in addr; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons(puerto); bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)); listen(sockfd, 5); servidores[nserv] = sockfd; return val_num(nserv++);'
new_init = ('int sockfd = socket(AF_INET6, SOCK_STREAM, 0);'
            ' int opt = 1; setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));'
            ' int v6only = 0; setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only));'
            ' struct sockaddr_in6 addr6; memset(&addr6, 0, sizeof(addr6));'
            ' addr6.sin6_family = AF_INET6; addr6.sin6_addr = in6addr_any; addr6.sin6_port = htons(puerto);'
            ' if(bind(sockfd, (struct sockaddr*)&addr6, sizeof(addr6))<0){perror("bind"); close(sockfd); error_suave("bind fallo",linea_llamada);}'
            ' if(listen(sockfd, 5)<0){perror("listen"); close(sockfd); error_suave("listen fallo",linea_llamada);}'
            ' servidores[nserv] = sockfd; return val_num(nserv++);')

if old_init in src:
    src = src.replace(old_init, new_init, 1)
    print("✅ servidor_iniciar dual-stack")
else:
    print("⚠️ no encontré servidor_iniciar exacto — avísame")

# 2) accept con sockaddr_storage (compatible con IPv4 e IPv6)
old_acc = 'struct sockaddr_in client_addr; socklen_t len = sizeof(client_addr);'
new_acc = 'struct sockaddr_storage client_addr; socklen_t len = sizeof(client_addr);'
if old_acc in src:
    src = src.replace(old_acc, new_acc, 1)
    print("✅ accept con sockaddr_storage")
else:
    print("⚠️ no encontré el accept exacto")

open('lg.c','w').write(src)
