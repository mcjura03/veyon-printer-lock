#!/bin/bash
# Testersatz für systemctl in Containern ohne systemd (PID 1).
# mask/unmask arbeiten auf dem echten Unit-Verzeichnis, stop/start steuern cupsd direkt.
#
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Nutzung (nur in Wegwerf-Containern!): Original /usr/bin/systemctl sichern und dieses Skript
# dorthin kopieren, da das Plugin systemctl nur in /usr/bin, /bin, /usr/sbin, /sbin sucht.
LOG=/tmp/fake-systemctl.log
echo "systemctl $*" >> "$LOG"
cmd=$1; shift
quiet=0
units=()
for a in "$@"; do
	case "$a" in
		--quiet|-q) quiet=1 ;;
		*) units+=("$a") ;;
	esac
done

is_masked() { [ "$(readlink "/etc/systemd/system/$1")" = "/dev/null" ]; }

case "$cmd" in
	mask)
		for u in "${units[@]}"; do ln -sfn /dev/null "/etc/systemd/system/$u"; done ;;
	unmask)
		for u in "${units[@]}"; do is_masked "$u" && rm -f "/etc/systemd/system/$u"; done ;;
	stop)
		for u in "${units[@]}"; do [ "$u" = cups.service ] && { pkill -x cupsd; for i in $(seq 50); do pgrep -x cupsd >/dev/null || break; sleep 0.1; done; }; done ;;
	start)
		for u in "${units[@]}"; do
			if is_masked "$u"; then echo "Failed to start $u: Unit $u is masked." >&2; exit 1; fi
			[ "$u" = cups.service ] && ! pgrep -x cupsd >/dev/null && { setsid /usr/sbin/cupsd; for i in $(seq 50); do lpstat -r >/dev/null 2>&1 && break; sleep 0.1; done; }
		done ;;
	is-active)
		[ "${units[0]}" = cups.service ] && pgrep -x cupsd >/dev/null && { [ $quiet = 1 ] || echo active; exit 0; }
		[ $quiet = 1 ] || echo inactive; exit 3 ;;
	*)
		echo "unsupported: $cmd" >&2; exit 1 ;;
esac
exit 0
