#!/bin/sh

DHCP_V6_FIFO=/tmp/dhcpv6_fifo

case "$1" in
    add)
        echo "status=bound">>${DHCP_V6_FIFO}
        ;;

    update)
        echo "status=renew">>${DHCP_V6_FIFO}
        ;;
esac
