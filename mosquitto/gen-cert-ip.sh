#!/bin/sh
# Regenere le certificat du broker pour qu'il soit valide aussi pour l'IP du PC
# (necessaire pour que l'ESP32 accepte la connexion TLS).
# Usage (Git Bash lance en administrateur) :  sh gen-cert-ip.sh 192.168.1.25
# Puis redemarrer Mosquitto.
set -e
IP="$1"
[ -n "$IP" ] || { echo "Usage : sh gen-cert-ip.sh <IP_du_PC>"; exit 1; }
cd "/c/Program Files/mosquitto/certs"
cp server.crt server.crt.old
echo "subjectAltName=DNS:localhost,IP:127.0.0.1,IP:$IP" > server.ext
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -out server.crt -days 825 -sha256 -extfile server.ext
openssl x509 -in server.crt -noout -ext subjectAltName
