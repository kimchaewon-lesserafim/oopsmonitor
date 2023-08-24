#!/bin/sh
[ -f /etc/environment ] && source /etc/environment
ulimit -c ${ULIMIT_CONFIGURATION:-0}
name="oopsmonitor"

case $1 in
    start|boot)
        [ ! -z "$(grep pstore /proc/mounts)" ] || mount -t pstore pstore /sys/fs/pstore
        ${name} -D
        ;;
    stop|shutdown)
        if [ -f /var/run/${name}.pid ]; then
            kill `cat /var/run/${name}.pid`
        else
            killall ${name}
        fi
        ;;
    debuginfo)
        ubus-cli "OopsMonitor.?"
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|debuginfo|restart]"
        ;;
esac
