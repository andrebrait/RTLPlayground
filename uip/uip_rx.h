#ifndef UIP_RX_H
#define UIP_RX_H
/* Driver input is a whole Ethernet frame. Preserve ARP-before-IP ordering;
 * uip_input() takes the length with the link header, as it takes it off itself. */
#define uip_rx_ip_input() do { \
	if (uip_len < UIP_LLH_LEN + UIP_IPH_LEN || uip_len > UIP_BUFSIZE) \
		uip_len = 0; \
	else { \
		uip_arp_ipin(); \
		uip_input(); \
	} \
} while (0)
#endif
