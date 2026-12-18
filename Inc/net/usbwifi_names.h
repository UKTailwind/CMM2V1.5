/* usbwifi_names.h: the USB Wi-Fi adapter's stand-ins for lwIP's, mbedTLS's and the radio's calls, under their own names
   (Src/net/USBWiFi_cmm2.c includes it before every other header, so that their prototypes are renamed with them). The
   network code's calls reach them through the linker's --wrap (Src/net/uw_dispatch.c, CMakeLists.txt) when the Wi-Fi is
   the adapter, and lwIP's own otherwise. */
#ifndef USBWIFI_NAMES_H
#define USBWIFI_NAMES_H
#define tcp_new_ip_type uw_tcp_new_ip_type
#define tcp_new uw_tcp_new
#define tcp_arg uw_tcp_arg
#define tcp_recv uw_tcp_recv
#define tcp_sent uw_tcp_sent
#define tcp_err uw_tcp_err
#define tcp_poll uw_tcp_poll
#define tcp_accept uw_tcp_accept
#define tcp_setprio uw_tcp_setprio
#define tcp_bind uw_tcp_bind
#define tcp_listen_with_backlog_and_err uw_tcp_listen_with_backlog_and_err
#define tcp_listen_with_backlog uw_tcp_listen_with_backlog
#define tcp_connect uw_tcp_connect
#define tcp_write uw_tcp_write
#define tcp_output uw_tcp_output
#define tcp_recved uw_tcp_recved
#define tcp_close uw_tcp_close
#define tcp_shutdown uw_tcp_shutdown
#define tcp_abort uw_tcp_abort
#define tcp_tcp_get_tcp_addrinfo uw_tcp_tcp_get_tcp_addrinfo
#define udp_new_ip_type uw_udp_new_ip_type
#define udp_new uw_udp_new
#define udp_bind uw_udp_bind
#define udp_connect uw_udp_connect
#define udp_disconnect uw_udp_disconnect
#define udp_recv uw_udp_recv
#define udp_sendto uw_udp_sendto
#define udp_send uw_udp_send
#define udp_remove uw_udp_remove
#define raw_new uw_raw_new
#define raw_bind uw_raw_bind
#define raw_recv uw_raw_recv
#define raw_sendto uw_raw_sendto
#define raw_remove uw_raw_remove
#define dns_gethostbyname uw_dns_gethostbyname
#define dns_getserver uw_dns_getserver
#define dns_setserver uw_dns_setserver
#define netif_set_addr uw_netif_set_addr
#define dhcp_start uw_dhcp_start
#define dhcp_stop uw_dhcp_stop
#define altcp_tls_free_config uw_altcp_tls_free_config
#define altcp_tls_create_config_client uw_altcp_tls_create_config_client
#define altcp_tls_wrap uw_altcp_tls_wrap
#define altcp_tls_context uw_altcp_tls_context
#define mbedtls_ssl_set_hostname uw_mbedtls_ssl_set_hostname
#define mbedtls_ssl_conf_authmode uw_mbedtls_ssl_conf_authmode
#define cyw43_arch_poll uw_cyw43_arch_poll
#define cyw43_arch_init uw_cyw43_arch_init
#define cyw43_arch_init_with_country uw_cyw43_arch_init_with_country
#define cyw43_arch_deinit uw_cyw43_arch_deinit
#define cyw43_arch_enable_sta_mode uw_cyw43_arch_enable_sta_mode
#define cyw43_arch_disable_sta_mode uw_cyw43_arch_disable_sta_mode
#define cyw43_arch_wifi_connect_timeout_ms uw_cyw43_arch_wifi_connect_timeout_ms
#define cyw43_arch_gpio_put uw_cyw43_arch_gpio_put
#define cyw43_arch_gpio_get uw_cyw43_arch_gpio_get
#define cyw43_wifi_pm uw_cyw43_wifi_pm
#define cyw43_wifi_link_status uw_cyw43_wifi_link_status
#define cyw43_tcpip_link_status uw_cyw43_tcpip_link_status
#define cyw43_wifi_leave uw_cyw43_wifi_leave
#define cyw43_wifi_get_rssi uw_cyw43_wifi_get_rssi
#define cyw43_ioctl uw_cyw43_ioctl
#define cyw43_wifi_scan uw_cyw43_wifi_scan
#endif
