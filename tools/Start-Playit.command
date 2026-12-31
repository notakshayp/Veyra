#!/bin/zsh
# Run the standalone Playit agent only for this hosting session.
set -eu
unsetopt bgnice
umask 077
cd "${0:A:h}"
if [[ ! -x ./playit || ! -x ./playitd ]]; then
  print -u2 "Place this launcher beside playit and playitd from the official Playit Mac archive."
  exit 1
fi
state="$HOME/Library/Application Support/Veyra-Playit"
mkdir -p "$state"
chmod 700 "$state"
socket="$state/playit.sock"
agent_ready() {
  ./playit --socket-path "$socket" status 2>/dev/null | grep -q 'PID:'
}
if agent_ready; then
  print "Playit is already open. Keep the original window running while you host."
  exit 0
fi
print "Veyra co-op  •  Keep this window open while you host."
print "First time? Sign in on playit.gg and link this Mac."
print "Add one Custom UDP tunnel to 127.0.0.1 on local port 47832."
print "Use the public address and port in Veyra. Keep the sign-in link private."
./playitd --socket-path "$socket" --secret-path "$state/agent.toml" --log-path "$state/agent.log" >"$state/console.log" 2>&1 &
pid=$!
stop_agent() {
  kill "$pid" 2>/dev/null || true
  wait "$pid" 2>/dev/null || true
}
trap stop_agent EXIT
trap 'exit 0' HUP INT TERM
for i in {1..60}; do
  if ! kill -0 "$pid" 2>/dev/null; then
    print -u2 "Playit could not start. See $state/console.log"
    exit 1
  fi
  if agent_ready; then
    ./playit --socket-path "$socket"
    exit 0
  fi
  sleep 0.1
done
print -u2 "The Playit service did not respond. See $state/console.log"
exit 1
