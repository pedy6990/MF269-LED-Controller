#!/bin/sh

attempt=0

while :; do
	if /usr/sbin/mf269-leds enable >/dev/null 2>&1; then
		logger -t mf269-uleds "AW9106B initialized successfully"
		exit 0
	fi

	attempt=$((attempt + 1))

	if [ $((attempt % 6)) -eq 1 ]; then
		logger -t mf269-uleds "AW9106B not ready; will retry"
	fi

	sleep 10
done
